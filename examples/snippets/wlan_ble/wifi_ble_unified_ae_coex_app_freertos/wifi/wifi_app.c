/*******************************************************************************
* @file  wifi_app.c
* @brief
*******************************************************************************
* # License
* <b>Copyright 2025 Silicon Laboratories Inc. www.silabs.com</b>
*******************************************************************************
*
* SPDX-License-Identifier: Zlib
*
* The licensor of this software is Silicon Laboratories Inc.
*
* This software is provided 'as-is', without any express or implied
* warranty. In no event will the authors be held liable for any damages
* arising from the use of this software.
*
* Permission is granted to anyone to use this software for any purpose,
* including commercial applications, and to alter it and redistribute it
* freely, subject to the following restrictions:
*
* 1. The origin of this software must not be misrepresented; you must not
*    claim that you wrote the original software. If you use this software
*    in a product, an acknowledgment in the product documentation would be
*    appreciated but is not required.
* 2. Altered source versions must be plainly marked as such, and must not be
*    misrepresented as being the original software.
* 3. This notice may not be removed or altered from any source distribution.
*
******************************************************************************/

/*=======================================================================*/
//  ! INCLUDES
/*=======================================================================*/
#include "rsi_common_app.h"
#if WLAN_TASK_ENABLE
#include "stdlib.h"
#include "wifi_app_config.h"

//! SL Wi-Fi SDK includes
#include "sl_constants.h"
#include "sl_wifi.h"
#include "sl_wifi_callback_framework.h"
#include "sl_net.h"
#include "sl_net_si91x.h"
#include "sl_utility.h"
#include "sl_si91x_driver.h"

#include "errno.h"
#include "socket.h"

#include "cmsis_os2.h"
#include <rsi_common_apis.h>
#include <inttypes.h>
#include <string.h>

#include <stdio.h>
#include "sl_si91x_socket_utility.h"
#include "sl_si91x_core_utilities.h"
#include "sl_si91x_socket.h"

/*=======================================================================*/
//   ! MACROS
/*=======================================================================*/
#define DHCP_HOST_NAME      NULL
#define TIMEOUT_MS          10000
#define WIFI_SCAN_TIMEOUT   10000
#define RSI_MAX_TCP_RETRIES 30

// Memory length for send buffer
#define TCP_BUFFER_SIZE 1460
#define UDP_BUFFER_SIZE 1470
#define TLS_BUFFER_SIZE 1370
#if ((THROUGHPUT_TYPE == UDP_RX) || (THROUGHPUT_TYPE == UDP_TX))
#define BUFFER_SIZE UDP_BUFFER_SIZE
#elif ((THROUGHPUT_TYPE == TCP_RX) || (THROUGHPUT_TYPE == TCP_TX))
#define BUFFER_SIZE TCP_BUFFER_SIZE
#elif ((THROUGHPUT_TYPE == TLS_RX) || (THROUGHPUT_TYPE == TLS_TX))
#include "cacert.pem.h"
#define BUFFER_SIZE TLS_BUFFER_SIZE
#endif

#define THROUGHPUT_MSG_SIZE 80

/*=======================================================================*/
//   ! GLOBAL VARIABLES
/*=======================================================================*/
wlan_app_cb_t wlan_app_cb; //! application control block

static volatile bool scan_complete          = false;
static volatile sl_status_t callback_status = SL_STATUS_OK;
uint8_t data_buffer[BUFFER_SIZE];
sl_wifi_client_configuration_t access_point = { 0 };
sl_net_ip_configuration_t ip_address        = { 0 };

volatile uint8_t has_data_received = 0;
volatile uint32_t bytes_read       = 0;
uint32_t start                     = 0;
uint32_t now                       = 0;
uint8_t first_data_frame           = 1;
/*=======================================================================*/
//   ! EXTERN VARIABLES
/*=======================================================================*/

#if ENABLE_NWP_POWER_SAVE
extern bool powersave_cmd_given;
extern osMutexId_t power_cmd_mutex;
#endif
extern osThreadId_t wifi_app_thread_id;
/*=======================================================================*/
//   ! EXTERN FUNCTIONS
/*=======================================================================*/

/*=======================================================================*/
//   ! PROCEDURES
/*=======================================================================*/

/******************************************************
 *               Function Declarations
 ******************************************************/
void receive_data_from_tcp_client();
void send_data_to_tcp_server();
void receive_data_from_udp_client();
void send_data_to_udp_server();
void receive_data_from_tls_server();
void send_data_to_tls_server();
void receive_data_from_tcp_server();
void wlan_throughput_task();
static void measure_and_print_throughput(uint32_t total_num_of_bytes, uint32_t test_timeout);
void remote_socket_termination(int socket, uint16_t port, uint32_t bytes_sent);
void wlan_app_thread(void *unused);
int32_t initiate_wifi_and_ble_power_save(void);
/*************************************************************************/
//!  CALLBACK FUNCTIONS
/*************************************************************************/

sl_status_t join_callback_handler(sl_wifi_event_t event,
                                  sl_status_t status_code,
                                  char *result,
                                  uint32_t result_length,
                                  void *arg)
{
  UNUSED_PARAMETER(result);
  UNUSED_PARAMETER(arg);

  if (SL_WIFI_CHECK_IF_EVENT_FAILED(event)) {
    SL_DEBUG_LOG_V2(INFO, "F: Join Event received with %u bytes payload\n", result_length);
    wlan_app_cb.state = WLAN_UNCONNECTED_STATE;
    if (osThreadGetState(wifi_app_thread_id) == osThreadBlocked) {
      osThreadResume(wifi_app_thread_id);
    }
    return status_code;
  }

  return SL_STATUS_OK;
}

/*====================================================*/
/**
 * @fn          void wlan_app_callbacks_init(void)
 * @brief       To initialize WLAN application callback
 * @param[in]   void
 * @return      void
 * @section description
 * This callback is used to initialize WLAN
 * ==================================================*/
void wlan_app_callbacks_init(void)
{
  sl_wifi_set_join_callback_v2(join_callback_handler, NULL);
}

#if SSL && LOAD_CERTIFICATE
sl_status_t clear_and_load_certificates_in_flash(void)
{
  sl_status_t status;

  // Load SSL CA certificate
  status =
    sl_net_set_credential(SL_NET_TLS_SERVER_CREDENTIAL_ID(0), SL_NET_SIGNING_CERTIFICATE, cacert, sizeof(cacert) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR,
                    "\r\nLoading TLS CA certificate in to FLASH Failed, Error Code : 0x%X\r\n",
                    (uint32_t)status);
    return status;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nLoad TLS CA certificate at index %d Success\r\n", 0);

  return status;
}
#endif

static sl_status_t show_scan_results(sl_wifi_scan_result_t *scan_result)
{
  SL_WIFI_ARGS_CHECK_NULL_POINTER(scan_result);
  uint8_t *bssid = NULL;
  SL_DEBUG_LOG_V2(INFO, "%u Scan results:\n", scan_result->scan_count);

  if (scan_result->scan_count) {
    SL_DEBUG_LOG_V2(INFO, "\n   %s %24s %s\r\n", (uintptr_t) "SSID", (uintptr_t) "SECURITY", (uintptr_t) "NETWORK");
    SL_DEBUG_LOG_V2(INFO, "%12s %12s %s\n", (uintptr_t) "BSSID", (uintptr_t) "CHANNEL", (uintptr_t) "RSSI");

    for (int a = 0; a < (int)scan_result->scan_count; ++a) {
      bssid = (uint8_t *)&scan_result->scan_info[a].bssid;
      SL_DEBUG_LOG_V2(INFO,
                      "%-24s %4u, %4u, ",
                      (uintptr_t)scan_result->scan_info[a].ssid,
                      scan_result->scan_info[a].security_mode,
                      scan_result->scan_info[a].network_type);
      char scan_bssid_log[48] = { 0 };
      snprintf(scan_bssid_log,
               sizeof(scan_bssid_log),
               "  %02x:%02x:%02x:%02x:%02x:%02x,",
               bssid[0],
               bssid[1],
               bssid[2],
               bssid[3],
               bssid[4],
               bssid[5]);
      SL_DEBUG_LOG_V2(INFO, "%s", (uintptr_t)scan_bssid_log);
      SL_DEBUG_LOG_V2(INFO, " %4u,  -%u\r\n", scan_result->scan_info[a].rf_channel, scan_result->scan_info[a].rssi_val);
    }
  }
  return SL_STATUS_OK;
}

sl_status_t wlan_app_scan_callback_handler(sl_wifi_event_t event,
                                           sl_status_t status_code,
                                           sl_wifi_scan_result_t *result,
                                           uint32_t result_length,
                                           void *arg)
{
  UNUSED_PARAMETER(arg);
  UNUSED_PARAMETER(result_length);

  scan_complete = true;

  if (SL_WIFI_CHECK_IF_EVENT_FAILED(event)) {
    callback_status = status_code;
    return status_code;
  }

  if (result_length != 0) {
    callback_status = show_scan_results(result);
  }

  return SL_STATUS_OK;
}

/*====================================================*/
/**
 * @fn         void  wlan_app_thread(void *unused)
 * @brief      Function to work with application task
 * @param[in]  void *
 * @return     void
 *=====================================================*/

void wlan_app_thread(void *unused)
{
  sl_status_t status = SL_STATUS_FAIL;
  UNUSED_PARAMETER(unused);

  while (1) {
    switch (wlan_app_cb.state) {
      case WLAN_INITIAL_STATE: {
        wlan_app_callbacks_init();                  //! register callback to initialize WLAN
        wlan_app_cb.state = WLAN_UNCONNECTED_STATE; //! update Wi-Fi application state to unconnected state
      } break;
      case WLAN_UNCONNECTED_STATE: {
        sl_wifi_scan_configuration_t wifi_scan_configuration = { 0 };
        wifi_scan_configuration                              = default_wifi_scan_configuration;

        SL_DEBUG_LOG_V2(INFO, "WLAN scan started \r\n");
        sl_wifi_set_scan_callback_v2(wlan_app_scan_callback_handler, NULL);
        scan_complete   = false;
        callback_status = SL_STATUS_FAIL;
        status          = sl_wifi_start_scan(SL_WIFI_CLIENT_2_4GHZ_INTERFACE, NULL, &wifi_scan_configuration);
        if (SL_STATUS_IN_PROGRESS == status) {
          SL_DEBUG_LOG_V2(INFO, "Scanning...\r\n");
          const uint32_t start = osKernelGetTickCount();

          while (!scan_complete && (osKernelGetTickCount() - start) <= WIFI_SCAN_TIMEOUT) {
            osThreadYield();
          }
          status = scan_complete ? callback_status : SL_STATUS_TIMEOUT;
        }
        if (status != SL_STATUS_OK) {
          SL_DEBUG_LOG_V2(ERROR, "WLAN Scan failed %X\r\n", (uint32_t)status);
          break;
        } else {
#if !WIFI_CONTINUOUS_SCAN_MODE_ONLY
          wlan_app_cb.state = WLAN_SCAN_DONE_STATE; //! update WLAN application state to connected state
#endif
          SL_DEBUG_LOG_V2(INFO, "Scan done state \r\n");
        }

      } break;
      case WLAN_SCAN_DONE_STATE: {
        sl_wifi_credential_t cred  = { 0 };
        sl_wifi_credential_id_t id = SL_NET_DEFAULT_WIFI_CLIENT_CREDENTIAL_ID;

        cred.type = SL_WIFI_PSK_CREDENTIAL;
        memcpy(cred.psk.value, PSK, strlen((char *)PSK));

        status = sl_net_set_credential(id, SL_NET_WIFI_PSK, PSK, strlen((char *)PSK));
        if (SL_STATUS_OK == status) {
          SL_DEBUG_LOG_V2(INFO, "Credentials set, id : %u\n", (uint32_t)id);

          access_point.ssid.length = strlen((char *)SSID);
          memcpy(access_point.ssid.value, SSID, access_point.ssid.length);
          access_point.security      = SECURITY_TYPE;
          access_point.encryption    = SL_WIFI_DEFAULT_ENCRYPTION;
          access_point.credential_id = id;

          SL_DEBUG_LOG_V2(INFO, "SSID %s\n", (uintptr_t)access_point.ssid.value);
          status = sl_wifi_connect(SL_WIFI_CLIENT_2_4GHZ_INTERFACE, &access_point, TIMEOUT_MS);
        }
        if (status != SL_STATUS_OK) {
          SL_DEBUG_LOG_V2(ERROR, "WLAN connection failed %X\r\n", (uint32_t)status);
          break;
        } else {
          wlan_app_cb.state = WLAN_CONNECTED_STATE; //! update WLAN application state to connected state
          SL_DEBUG_LOG_V2(INFO, "WLAN connected state \r\n");
        }
      } break;
      case WLAN_CONNECTED_STATE: {
        //! Configure IP
        ip_address.type      = SL_IPV4;
        ip_address.mode      = SL_IP_MANAGEMENT_DHCP;
        ip_address.host_name = DHCP_HOST_NAME;

        // Configure IP
        status = sl_si91x_configure_ip_address(&ip_address, SL_SI91X_WIFI_CLIENT_VAP_ID);
        if (status != SL_STATUS_OK) {
          SL_DEBUG_LOG_V2(ERROR, "IP Config failed %X\r\n", (uint32_t)status);
          break;
        } else {
          wlan_app_cb.state = WLAN_IPCONFIG_DONE_STATE;
          SL_DEBUG_LOG_V2(INFO, "WLAN ipconfig done state \r\n");
          sl_ip_address_t ip = { 0 };
          ip.type            = ip_address.type;
          ip.ip.v4.value     = ip_address.ip.v4.ip_address.value;
          print_sl_ip_address(&ip);
          SL_DEBUG_LOG_V2(INFO, "\r\n");
        }
#if ENABLE_NWP_POWER_SAVE
        osMutexAcquire(power_cmd_mutex, 0xFFFFFFFFUL);
        if (!powersave_cmd_given) {
          //! initiating power save in wlan mode
          sl_wifi_performance_profile_v2_t wifi_profile = { .profile = ASSOCIATED_POWER_SAVE };
          status                                        = sl_wifi_set_performance_profile_v2(&wifi_profile);
          if (status != SL_STATUS_OK) {
            SL_DEBUG_LOG_V2(ERROR, "\r\n Failed to initiate power save in Wi-Fi mode :%X\r\n", (uint32_t)status);
          }

          powersave_cmd_given = true;
        }
        osMutexRelease(power_cmd_mutex);
        SL_DEBUG_LOG_V2(INFO, "Module is in standby \r\n");
#endif
#if WIFI_CONNECTION_ONLY
        osThreadSuspend(osThreadGetId());
#endif
      } break;
      case WLAN_IPCONFIG_DONE_STATE: {
        wlan_throughput_task();
        wlan_app_cb.state = WLAN_IDLE_STATE;
      } break;
      case WLAN_IDLE_STATE: {
        //! Thread has no work to do in this state, so adding a delay of 5sec
        osDelay(1000);
        break;
      }
      default:
        break;
    }
  }
}

void wlan_throughput_task()
{

#if ((THROUGHPUT_TYPE == TLS_RX) || (THROUGHPUT_TYPE == TLS_TX))
  // Load SSL CA certificate
  sl_status_t status =
    sl_net_set_credential(SL_NET_TLS_SERVER_CREDENTIAL_ID(0), SL_NET_SIGNING_CERTIFICATE, cacert, sizeof(cacert) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR,
                    "\r\nLoading TLS CA certificate in to FLASH Failed, Error Code : 0x%X\r\n",
                    (uint32_t)status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nLoad SSL CA certificate at index %d Success\r\n", 0);
#endif

  for (size_t i = 0; i < sizeof(data_buffer); i++)
    data_buffer[i] = 'A' + (i % 26);

  switch (THROUGHPUT_TYPE) {
    case TCP_RX:
      receive_data_from_tcp_client();
      break;
    case TCP_TX:
      send_data_to_tcp_server();
      break;
    case UDP_RX:
      receive_data_from_udp_client();
      break;
    case UDP_TX:
      send_data_to_udp_server();
      break;
    case TLS_RX:
      receive_data_from_tls_server();
      break;
    case TLS_TX:
      send_data_to_tls_server();
      break;
    default:
      SL_DEBUG_LOG_V2(ERROR, "Invalid Throughput test\r\n");
  }
}

static void measure_and_print_throughput(uint32_t total_num_of_bytes, uint32_t test_timeout)
{
  float duration = ((test_timeout) / 1000);                    // ms to sec
  float result   = ((float)total_num_of_bytes * 8) / duration; // bytes to bps
  result         = (result / 1000000);                         // bps to Mbps
  // SL_DEBUG_LOG_V2 packs args as uint32_t; format floats via snprintf, then log as %s.
  char throughput_msg[THROUGHPUT_MSG_SIZE];
  snprintf(throughput_msg,
           sizeof(throughput_msg),
           "\r\nThroughput achieved @ %0.02f Mbps in %0.03f sec successfully\r\n",
           result,
           duration);
  SL_DEBUG_LOG_V2(INFO, "%s", (uintptr_t)throughput_msg);
}

void data_callback(uint32_t sock_no,
                   uint8_t *buffer,
                   uint32_t length,
                   const sl_si91x_socket_metadata_t *firmware_socket_response)
{
  UNUSED_PARAMETER(buffer);
  UNUSED_PARAMETER(firmware_socket_response);

  if (first_data_frame) {
    start = osKernelGetTickCount();
    SL_DEBUG_LOG_V2(INFO, "\r\nClient Socket ID : %u\r\n", sock_no);
#if ((THROUGHPUT_TYPE == UDP_RX) || (THROUGHPUT_TYPE == TCP_RX) || (THROUGHPUT_TYPE == TLS_RX))
    switch (THROUGHPUT_TYPE) {
      case UDP_RX:
        SL_DEBUG_LOG_V2(INFO, "\r\nUDP_RX Throughput test start\r\n");
        break;
      case TCP_RX:
        SL_DEBUG_LOG_V2(INFO, "\r\nTCP_RX Throughput test start\r\n");
        break;
      case TLS_RX:
        SL_DEBUG_LOG_V2(INFO, "\r\nTLS_RX Throughput test start\r\n");
        break;
    }
#endif
    first_data_frame = 0;
  }

  bytes_read += length;
  now = osKernelGetTickCount();
  if ((bytes_read > BYTES_TO_RECEIVE) || ((now - start) > TEST_TIMEOUT)) {
    has_data_received = 1;
  }
}

void send_data_to_tcp_server(void)
{
  int client_socket                 = -1;
  uint32_t total_bytes_sent         = 0;
  int socket_return_value           = 0;
  int sent_bytes                    = 1;
  struct sockaddr_in server_address = { 0 };
  socklen_t socket_length           = sizeof(struct sockaddr_in);
  server_address.sin_family         = AF_INET;
  server_address.sin_port           = SERVER_PORT;
  sl_status_t status                = 0;
  uint8_t max_retry_timeout         = 16;
  uint8_t max_tcp_retry             = RSI_MAX_TCP_RETRIES;
  sl_net_inet_addr(SERVER_IP, &server_address.sin_addr.s_addr);

  client_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (client_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket Create failed with bsd error: %d\r\n", errno);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket ID : %d\r\n", client_socket);

  status = sl_si91x_setsockopt(client_socket,
                               SOL_TCP,
                               SL_SI91X_SO_MAX_RETRANSMISSION_TIMEOUT_VALUE,
                               &max_retry_timeout,
                               sizeof(max_retry_timeout));
  if (status != 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nsocket option for max_retry_timeout failed\r\n");
    return;
  }

  SL_DEBUG_LOG_V2(INFO, "\r\nsocket option for max_retry_timeout successful\r\n");

  status = sl_si91x_setsockopt(client_socket, SOL_TCP, SL_SI91X_SO_MAXRETRY, &max_tcp_retry, sizeof(max_tcp_retry));
  if (status != 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nsocket option for max_tcp_retry failed\r\n");
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nsocket option for max_tcp_retry successful\r\n");

  socket_return_value = connect(client_socket, (struct sockaddr *)&server_address, socket_length);
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket Connect failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket connected to TCP server\r\n");

  SL_DEBUG_LOG_V2(INFO, "\r\nTCP_TX Throughput test start\r\n");
  start = osKernelGetTickCount();
  while (total_bytes_sent < BYTES_TO_SEND) {
    sent_bytes = send(client_socket, data_buffer, TCP_BUFFER_SIZE, 0);
    now        = osKernelGetTickCount();
    if (sent_bytes < 0) {
      if (errno == ENOBUFS) {
        SL_DEBUG_LOG_V2(ERROR, "\r\nSocket send failed with no buffer available: %d\r\n", errno);
        continue;
      }
      SL_DEBUG_LOG_V2(ERROR, "\r\nSocket send failed with bsd error: %d\r\n", errno);
      close(client_socket);
      break;
    }
    total_bytes_sent = total_bytes_sent + sent_bytes;

    if ((now - start) > TEST_TIMEOUT) {
      SL_DEBUG_LOG_V2(INFO, "\r\nTime Out: %u\r\n", (uint32_t)(now - start));
      break;
    }
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nTCP_TX Throughput test finished\r\n");
  SL_DEBUG_LOG_V2(INFO, "\r\nTotal bytes sent : %u\r\n", total_bytes_sent);

  measure_and_print_throughput(total_bytes_sent, (now - start));

  close(client_socket);
}

void receive_data_from_tcp_client(void)
{
  int server_socket                 = -1;
  int client_socket                 = -1;
  int socket_return_value           = 0;
  struct sockaddr_in server_address = { 0 };
  socklen_t socket_length           = sizeof(struct sockaddr_in);
  uint32_t high_performance_socket  = SL_HIGH_PERFORMANCE_SOCKET;

  sl_status_t status = sl_si91x_config_socket(socket_config);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Socket config failed: %X\r\n", (uint32_t)status);
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket config Done\r\n");

#if SOCKET_ASYNC_FEATURE
  server_socket = sl_si91x_socket_async(AF_INET, SOCK_STREAM, IPPROTO_TCP, &data_callback);
  if (server_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket creation failed with bsd error: %d\r\n", errno);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nServer Socket ID : %d\r\n", server_socket);

  socket_return_value = sl_si91x_setsockopt(server_socket,
                                            SOL_SOCKET,
                                            SL_SI91X_SO_HIGH_PERFORMANCE_SOCKET,
                                            &high_performance_socket,
                                            sizeof(high_performance_socket));
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSet Socket option failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }
  server_address.sin_family = AF_INET;
  server_address.sin_port   = LISTENING_PORT;

  socket_return_value = sl_si91x_bind(server_socket, (struct sockaddr *)&server_address, socket_length);
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket bind failed with bsd error: %d\r\n", errno);
    close(server_socket);
    return;
  }

  socket_return_value = sl_si91x_listen(server_socket, BACK_LOG);
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket listen failed with bsd error: %d\r\n", errno);
    close(server_socket);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nListening on Local Port : %d\r\n", LISTENING_PORT);

  client_socket = sl_si91x_accept(server_socket, NULL, 0);
  if (client_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket accept failed with bsd error: %d\r\n", errno);
    close(server_socket);
    return;
  }

  while (!has_data_received) {
    osThreadYield();
  }

  now = osKernelGetTickCount();

  SL_DEBUG_LOG_V2(INFO, "\r\nTCP_RX Throughput test finished\r\n");
  SL_DEBUG_LOG_V2(INFO, "\r\nTotal bytes received : %u\r\n", (uint32_t)bytes_read);

  sl_si91x_shutdown(server_socket, 0);
  sl_si91x_shutdown(client_socket, 0);

  measure_and_print_throughput(bytes_read, (now - start));
#else
  int read_bytes                = 1;
  uint32_t total_bytes_received = 0;
  server_socket                 = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (server_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket creation failed with bsd error: %d\r\n", errno);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nServer Socket ID : %d\r\n", server_socket);

  socket_return_value = setsockopt(server_socket,
                                   SOL_SOCKET,
                                   SL_SO_HIGH_PERFORMANCE_SOCKET,
                                   &high_performance_socket,
                                   sizeof(high_performance_socket));
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSet Socket option failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }
  server_address.sin_family = AF_INET;
  server_address.sin_port   = LISTENING_PORT;

  socket_return_value = bind(server_socket, (struct sockaddr *)&server_address, socket_length);
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket bind failed with bsd error: %d\r\n", errno);
    close(server_socket);
    return;
  }

  socket_return_value = listen(server_socket, BACK_LOG);
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket listen failed with bsd error: %d\r\n", errno);
    close(server_socket);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nListening on Local Port : %d\r\n", LISTENING_PORT);

  client_socket = accept(server_socket, NULL, NULL);
  if (client_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket accept failed with bsd error: %d\r\n", errno);
    close(server_socket);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nClient Socket ID : %d\r\n", client_socket);

  SL_DEBUG_LOG_V2(INFO, "\r\nTCP_RX Throughput test start\r\n");
  start = osKernelGetTickCount();
  while (1) {
    read_bytes = recv(client_socket, data_buffer, sizeof(data_buffer), 0);
    if (read_bytes < 0) {
      if (errno == 0) {
        // get the error code returned by the firmware
        status = sl_wifi_get_saved_firmware_status();
        if (status == SL_STATUS_SI91X_MEMORY_FAILED_FROM_MODULE) {
          continue;
        } else {
          SL_DEBUG_LOG_V2(ERROR, "\r\nrecv failed with BSD error = %d and status = 0x%X\r\n", errno, (uint32_t)status);
        }
      } else {
        SL_DEBUG_LOG_V2(ERROR, "\r\nrecv failed with BSD error = %d\r\n", errno);
      }
      break;
    }
    total_bytes_received = total_bytes_received + read_bytes;
    now                  = osKernelGetTickCount();

    if ((now - start) > TEST_TIMEOUT) {
      SL_DEBUG_LOG_V2(INFO, "\r\nTest Time Out: %u ms\r\n", (uint32_t)(now - start));
      break;
    }
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nTCP_RX Throughput test finished\r\n");
  SL_DEBUG_LOG_V2(INFO, "\r\nTotal bytes received : %u\r\n", total_bytes_received);

  measure_and_print_throughput(total_bytes_received, (now - start));

  close(client_socket);
  close(server_socket);

#endif
}

void send_data_to_udp_server(void)
{
  int client_socket                 = -1;
  uint32_t total_bytes_sent         = 0;
  struct sockaddr_in server_address = { 0 };
  socklen_t socket_length           = sizeof(struct sockaddr_in);
  int sent_bytes                    = 1;
  server_address.sin_family         = AF_INET;
  server_address.sin_port           = SERVER_PORT;
  sl_net_inet_addr(SERVER_IP, &server_address.sin_addr.s_addr);

  client_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (client_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket creation failed with bsd error: %d\r\n", errno);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket ID : %d\r\n", client_socket);

  SL_DEBUG_LOG_V2(INFO, "\r\nUDP_TX Throughput test start\r\n");
  start = osKernelGetTickCount();
  while (total_bytes_sent < BYTES_TO_SEND) {
    sent_bytes =
      sendto(client_socket, data_buffer, UDP_BUFFER_SIZE, 0, (struct sockaddr *)&server_address, socket_length);
    now = osKernelGetTickCount();
    if ((now - start) > TEST_TIMEOUT) {
      SL_DEBUG_LOG_V2(INFO, "\r\nTime Out: %u\r\n", (uint32_t)(now - start));
      break;
    }
    if (sent_bytes < 0) {
      if (errno == ENOBUFS)
        continue;
      SL_DEBUG_LOG_V2(ERROR, "\r\nSocket send failed with bsd error: %d\r\n", errno);
      close(client_socket);
      break;
    }
    total_bytes_sent = total_bytes_sent + sent_bytes;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nUDP_TX Throughput test finished\r\n");
  SL_DEBUG_LOG_V2(INFO, "\r\nTotal bytes sent : %u\r\n", total_bytes_sent);

  measure_and_print_throughput(total_bytes_sent, (now - start));

  close(client_socket);
}

void receive_data_from_udp_client(void)
{

  int client_socket                 = -1;
  int socket_return_value           = 0;
  struct sockaddr_in server_address = { 0 };
  socklen_t socket_length           = sizeof(struct sockaddr_in);

#if SOCKET_ASYNC_FEATURE
  client_socket = sl_si91x_socket_async(AF_INET, SOCK_DGRAM, IPPROTO_UDP, &data_callback);
  if (client_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket creation failed with bsd error: %d\r\n", errno);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket ID : %d\r\n", client_socket);

  server_address.sin_family = AF_INET;
  server_address.sin_port   = LISTENING_PORT;

  socket_return_value = sl_si91x_bind(client_socket, (struct sockaddr *)&server_address, socket_length);

  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket bind failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nListening on Local Port %d\r\n", LISTENING_PORT);

  while (!has_data_received) {
    osThreadYield();
  }
  now = osKernelGetTickCount();
  SL_DEBUG_LOG_V2(INFO, "\r\nUDP_RX Async Throughput test finished\r\n");
  SL_DEBUG_LOG_V2(INFO, "\r\nTotal bytes received : %u\r\n", (uint32_t)bytes_read);

  measure_and_print_throughput(bytes_read, (now - start));

  sl_si91x_shutdown(client_socket, 0);
#else
  sl_status_t status            = SL_STATUS_OK;
  int read_bytes                = 1;
  uint32_t total_bytes_received = 0;
  client_socket                 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (client_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket creation failed with bsd error: %d\r\n", errno);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket ID : %d\r\n", client_socket);

  server_address.sin_family = AF_INET;
  server_address.sin_port   = LISTENING_PORT;

  socket_return_value = bind(client_socket, (struct sockaddr *)&server_address, socket_length);
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket bind failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nListening on Local Port %d\r\n", LISTENING_PORT);

  SL_DEBUG_LOG_V2(INFO, "\r\nUDP_RX Throughput test start\r\n");
  start = osKernelGetTickCount();
  while (total_bytes_received < BYTES_TO_RECEIVE) {
    read_bytes = recvfrom(client_socket, data_buffer, sizeof(data_buffer), 0, NULL, NULL);
    if (read_bytes < 0) {
      if (errno == 0) {
        // get the error code returned by the firmware
        status = sl_wifi_get_saved_firmware_status();
        if (status == SL_STATUS_SI91X_MEMORY_FAILED_FROM_MODULE) {
          continue;
        } else {
          SL_DEBUG_LOG_V2(ERROR, "\r\nrecv failed with BSD error = %d and status = 0x%X\r\n", errno, (uint32_t)status);
        }
      } else {
        SL_DEBUG_LOG_V2(ERROR, "\r\nrecv failed with BSD error = %d\r\n", errno);
      }
      break;
    }
    total_bytes_received = total_bytes_received + read_bytes;
    now                  = osKernelGetTickCount();
    if ((now - start) > TEST_TIMEOUT) {
      SL_DEBUG_LOG_V2(INFO, "\r\nTest Time Out: %u ms\r\n", (uint32_t)(now - start));
      break;
    }
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nUDP_RX Throughput test finished\r\n");
  SL_DEBUG_LOG_V2(INFO, "\r\nTotal bytes received : %u\r\n", total_bytes_received);

  measure_and_print_throughput(total_bytes_received, (now - start));

  close(client_socket);
#endif
}

void receive_data_from_tls_server(void)
{
  int client_socket       = -1;
  int socket_return_value = 0;

  struct sockaddr_in server_address = { 0 };
  socklen_t socket_length           = sizeof(struct sockaddr_in);
  uint32_t high_performance_socket  = SL_HIGH_PERFORMANCE_SOCKET;

  sl_status_t status = sl_si91x_config_socket(socket_config);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Socket config failed: %X\r\n", (uint32_t)status);
  }
  SL_DEBUG_LOG_V2(INFO, "Socket config Done\r\n");

#if SOCKET_ASYNC_FEATURE
  uint32_t enable_tls = SL_SI91X_ENABLE_TLS;

  client_socket = sl_si91x_socket_async(AF_INET, SOCK_STREAM, IPPROTO_TCP, &data_callback);
  if (client_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket creation failed with bsd error: %d\r\n", errno);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket ID : %d\r\n", client_socket);

  socket_return_value =
    sl_si91x_setsockopt(client_socket, SOL_SOCKET, SL_SI91X_SO_SSL_ENABLE, &enable_tls, sizeof(enable_tls));
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSet Socket option failed with bsd error: %d\r\n", errno);
    sl_si91x_shutdown(client_socket, 0);
    return;
  }

  socket_return_value = sl_si91x_setsockopt(client_socket,
                                            SOL_SOCKET,
                                            SL_SI91X_SO_HIGH_PERFORMANCE_SOCKET,
                                            &high_performance_socket,
                                            sizeof(high_performance_socket));
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSet Socket option failed with bsd error: %d\r\n", errno);
    sl_si91x_shutdown(client_socket, 0);
    return;
  }

  server_address.sin_family = AF_INET;
  server_address.sin_port   = SERVER_PORT;
  sl_net_inet_addr(SERVER_IP, &server_address.sin_addr.s_addr);

  socket_return_value = sl_si91x_connect(client_socket, (struct sockaddr *)&server_address, socket_length);
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket Connect failed with bsd error: %d\r\n", errno);
    sl_si91x_shutdown(client_socket, 0);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket connected to TLS server\r\n");

  while (!has_data_received) {
    osThreadYield();
  }

  now = osKernelGetTickCount();

  SL_DEBUG_LOG_V2(INFO, "\r\nTCP_RX Throughput test finished\r\n");
  SL_DEBUG_LOG_V2(INFO, "\r\nTotal bytes received : %u\r\n", (uint32_t)bytes_read);

  sl_si91x_shutdown(client_socket, 0);
  measure_and_print_throughput(bytes_read, (now - start));
#else
  uint32_t total_bytes_received = 0;
  client_socket                 = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (client_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket creation failed with bsd error: %d\r\n", errno);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket ID : %d\r\n", client_socket);

  socket_return_value = setsockopt(client_socket, SOL_TCP, TCP_ULP, TLS, sizeof(TLS));
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSet Socket option failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }

  socket_return_value = setsockopt(client_socket,
                                   SOL_SOCKET,
                                   SL_SO_HIGH_PERFORMANCE_SOCKET,
                                   &high_performance_socket,
                                   sizeof(high_performance_socket));
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSet Socket option failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }

  server_address.sin_family = AF_INET;
  server_address.sin_port   = SERVER_PORT;
  sl_net_inet_addr(SERVER_IP, &server_address.sin_addr.s_addr);

  socket_return_value = connect(client_socket, (struct sockaddr *)&server_address, socket_length);
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket Connect failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket connected to TLS server\r\n");

  SL_DEBUG_LOG_V2(INFO, "\r\nTLS_RX Throughput test start\r\n");
  start          = osKernelGetTickCount();
  now            = start;
  int read_bytes = 1;
  while (1) {
    read_bytes = recv(client_socket, data_buffer, sizeof(data_buffer), 0);
    if (read_bytes < 0) {
      if (errno == 0) {
        // get the error code returned by the firmware
        status = sl_wifi_get_saved_firmware_status();
        if (status == SL_STATUS_SI91X_MEMORY_FAILED_FROM_MODULE) {
          continue;
        } else {
          SL_DEBUG_LOG_V2(ERROR, "\r\nrecv failed with BSD error = %d and status = 0x%X\r\n", errno, (uint32_t)status);
        }
      } else {
        SL_DEBUG_LOG_V2(ERROR, "\r\nrecv failed with BSD error = %d\r\n", errno);
      }
      break;

      total_bytes_received = total_bytes_received + read_bytes;
      now                  = osKernelGetTickCount();

      if ((now - start) > TEST_TIMEOUT) {
        SL_DEBUG_LOG_V2(INFO, "\r\nTest Time Out: %u ms\r\n", (uint32_t)(now - start));
        break;
      }
    }
    SL_DEBUG_LOG_V2(INFO, "\r\nTLS_RX Throughput test finished\r\n");
    SL_DEBUG_LOG_V2(INFO, "\r\nTotal bytes received : %u\r\n", total_bytes_received);

    measure_and_print_throughput(total_bytes_received, (now - start));

    close(client_socket);
  }
#endif
}

void send_data_to_tls_server(void)
{
  int client_socket                 = -1;
  int socket_return_value           = 0;
  uint32_t total_bytes_sent         = 0;
  struct sockaddr_in server_address = { 0 };
  socklen_t socket_length           = sizeof(struct sockaddr_in);

  client_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (client_socket < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket creation failed with bsd error: %d\r\n", errno);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket ID : %d\r\n", client_socket);

  socket_return_value = setsockopt(client_socket, SOL_TCP, TCP_ULP, TLS, sizeof(TLS));
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSet Socket option failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }

  server_address.sin_family = AF_INET;
  server_address.sin_port   = SERVER_PORT;
  sl_net_inet_addr(SERVER_IP, &server_address.sin_addr.s_addr);

  socket_return_value = connect(client_socket, (struct sockaddr *)&server_address, socket_length);
  if (socket_return_value < 0) {
    SL_DEBUG_LOG_V2(ERROR, "\r\nSocket Connect failed with bsd error: %d\r\n", errno);
    close(client_socket);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nSocket connected to TLS server\r\n");

  SL_DEBUG_LOG_V2(INFO, "\r\nTLS_TX Throughput test start\r\n");
  start          = osKernelGetTickCount();
  now            = start;
  int sent_bytes = 0;
  while (total_bytes_sent < BYTES_TO_SEND) {
    sent_bytes = send(client_socket, data_buffer, TLS_BUFFER_SIZE, 0);
    now        = osKernelGetTickCount();
    if (sent_bytes < 0) {
      if (errno == ENOBUFS)
        continue;
      SL_DEBUG_LOG_V2(ERROR, "\r\nSocket send failed with bsd error: %d\r\n", errno);
      close(client_socket);
      break;
    }
    total_bytes_sent = total_bytes_sent + sent_bytes;

    if ((now - start) > TEST_TIMEOUT) {
      SL_DEBUG_LOG_V2(INFO, "\r\nTime Out: %u\r\n", (uint32_t)(now - start));
      break;
    }
  }
  SL_DEBUG_LOG_V2(INFO, "\r\nTLS_TX Throughput test finished\r\n");
  SL_DEBUG_LOG_V2(INFO, "\r\nTotal bytes sent : %u\r\n", total_bytes_sent);

  measure_and_print_throughput(total_bytes_sent, (now - start));

  close(client_socket);
}

#endif
