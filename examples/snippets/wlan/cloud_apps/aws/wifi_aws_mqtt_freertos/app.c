/***************************************************************************/ /**
 * @file
 * @brief AWS MQTT Application
 *******************************************************************************
 * # License
 * <b>Copyright 2022 Silicon Laboratories Inc. www.silabs.com</b>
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

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "cmsis_os2.h"
#include "sl_status.h"
#include "sl_net.h"
#include "sl_wifi.h"
#include "sl_wifi_device.h"
#include "sl_net_wifi_types.h"
#include "sl_utility.h"
#include "sl_si91x_driver.h"

#include "sl_board_configuration.h"
#include "errno.h"
#include "socket.h"
#include "sl_net_si91x.h"
#include "sl_wifi_callback_framework.h"
#include "sl_si91x_socket.h"

#ifdef SLI_SI91X_MCU_INTERFACE
#include "sl_si91x_power_manager.h"
#include "sl_si91x_m4_ps.h"
#include "sl_si91x_driver_gpio.h"
#endif

//! Certificates to be loaded
#include "aws_client_certificate.pem.crt.h"
#include "aws_client_private_key.pem.key.h"
#include "aws_starfield_ca.pem.h"

//! AWS files
#include "aws_iot_error.h"
#include "aws_iot_config.h"
#include "aws_iot_shadow_interface.h"

/******************************************************
*                    Constants
******************************************************/

#define CERTIFICATE_INDEX 0

#define SUBSCRIBE_TO_TOPIC "aws_status"     //! Subscribe Topic to receive the message from cloud.
#define PUBLISH_ON_TOPIC   "siwx91x_status" //! Publish Topic to send the status from application to cloud.
#define MQTT_PUBLISH_PAYLOAD \
  "Hi from SiWx91x" //! Publish message. Increase the AWS_IOT_MQTT_TX_BUF_LEN value in aws_iot_config.h for larger payloads.
#define SUBSCRIBE_QOS         QOS1  //! Quality of Service for subscribed topic "SUBSCRIBE_TO_TOPIC".
#define PUBLISH_QOS           QOS1  //! Quality of Service for publish topic "PUBLISH_ON_TOPIC".
#define PUBLISH_PERIODICITY   30000 //! Publish periodicity in milliseconds.
#define MQTT_USERNAME         "username"
#define MQTT_PASSWORD         "password"
#define ENABLE_NWP_POWER_SAVE 1
#define LOW                   0
#define WRAP_PRIVATE_KEY      0 //! Enable this to wrap the private key.
//! Compile-time gate for SNTP-based RTC sync before AWS/TLS.
//! Default is 0 (manual RTC). The example .slcp already includes SNTP Client and
//! SLI_SI91X_INTERNAL_SNTP_CLIENT. For Standard Image SNTP: set ENABLE_SNTP to 1.
//! For Lite Image, keep ENABLE_SNTP at 0.
#define ENABLE_SNTP 0

#if ENABLE_SNTP
#include "sl_sntp.h"
#include "sl_net_dns.h"

#define NTP_SERVER_IP            "0.pool.ntp.org"
#define DNS_TIMEOUT              10
#define DNS_API_RETRY_COUNT      1
#define MAX_DNS_RETRY_COUNT      5
#define SNTP_RETRY_COUNT         5
#define SNTP_BLOCK_TIMEOUT_MS    30000
#define SNTP_CMD_TIMEOUT_MS      1000
#define NTP_DATA_BUFFER_LENGTH   64
#define SNTP_MONTH_COUNT         12
#define SNTP_MAX_PARSE_TOKENS    10
#define SNTP_MIN_PARSE_TOKENS    4
#define SNTP_TOKEN_MONTH         0
#define SNTP_TOKEN_DAY           1
#define SNTP_TOKEN_YEAR          2
#define SNTP_TOKEN_TIME          3
#define SNTP_TIME_FIELD_COUNT    4
#define SNTP_RTC_MAX_HOUR        23
#define SNTP_RTC_MAX_MINUTE      59
#define SNTP_RTC_MAX_SECOND      59
#define SNTP_RTC_MIN_DAY         1
#define SNTP_RTC_MIN_YEAR        1990
#define SNTP_RTC_MAX_YEAR        2099
#define SNTP_FEBRUARY_INDEX      1
#define SNTP_LEAP_FEB_DAYS       29
#define SNTP_RTC_DEFAULT_WEEKDAY 1
#define SNTP_LEAP_YEAR_DIV4      4
#define SNTP_LEAP_YEAR_DIV100    100
#define SNTP_LEAP_YEAR_DIV400    400
#else
//! Manual RTC values used when ENABLE_SNTP is 0 (Lite Image / no SNTP).
//! Set these to the current date/time before AWS/TLS. Incorrect values can cause
//! TLS certificate validation failures (for example status 0xD2). Time may come
//! from the host MCU, an external source, or application configuration.
#define MANUAL_RTC_SEC  0    //! Seconds [0-59]
#define MANUAL_RTC_MIN  0    //! Minutes [0-59]
#define MANUAL_RTC_HOUR 12   //! Hours [0-23]
#define MANUAL_RTC_MDAY 30   //! Day of month [1-31]
#define MANUAL_RTC_MON  10   //! Months since January [0-11] (10 = November)
#define MANUAL_RTC_YEAR 2026 //! Absolute calendar year (not years-since-1900/1990)
#define MANUAL_RTC_WDAY 1    //! Weekday [1-7]; unused for TLS validation

#define MANUAL_RTC_MONTH_COUNT      12
#define MANUAL_RTC_MAX_HOUR         23
#define MANUAL_RTC_MAX_MINUTE       59
#define MANUAL_RTC_MAX_SECOND       59
#define MANUAL_RTC_MIN_DAY          1
#define MANUAL_RTC_MIN_YEAR         1990
#define MANUAL_RTC_MAX_YEAR         2099
#define MANUAL_RTC_FEBRUARY_INDEX   1
#define MANUAL_RTC_LEAP_FEB_DAYS    29
#define MANUAL_RTC_MIN_WEEKDAY      1
#define MANUAL_RTC_MAX_WEEKDAY      7
#define MANUAL_RTC_LEAP_YEAR_DIV4   4
#define MANUAL_RTC_LEAP_YEAR_DIV100 100
#define MANUAL_RTC_LEAP_YEAR_DIV400 400
#endif

#if ENABLE_NWP_POWER_SAVE
volatile uint8_t powersave_given = 0;
#endif

#if WRAP_PRIVATE_KEY
#include "sl_si91x_wrap.h"

sl_si91x_wrap_config_t wrap_config = { 0 };
uint8_t *wrapped_private_key       = NULL;

// IV used for SL_NET_TLS_PRIVATE_KEY_CBC_WRAP mode.
uint8_t iv[SL_SI91X_IV_SIZE] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                                 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F };
#endif

/******************************************************
*               Function Declarations
******************************************************/
static void application_start(void *argument);
sl_status_t load_certificates_in_flash(void);
sl_status_t start_aws_mqtt(void);
#if ENABLE_SNTP
static sl_status_t sync_module_rtc_from_sntp(void);
#else
static sl_status_t configure_module_rtc_manually(void);
#endif
void subscribe_handler(struct _Client *pClient,
                       char *pTopicName,
                       short unsigned int topicNameLen,
                       IoT_Publish_Message_Params *pParams,
                       void *pClientData);
void disconnect_notify_handler(AWS_IoT_Client *pClient, void *data);
#if WRAP_PRIVATE_KEY
sl_status_t set_tls_wrapped_private_key(sl_net_credential_id_t id,
                                        sl_net_credential_type_t type,
                                        const uint8_t *key_ptr,
                                        uint32_t key_length,
                                        const uint8_t *iv);
#endif

//! Enumeration for states in application
typedef enum app_state {
  AWS_MQTT_INIT_STATE,
  AWS_MQTT_CONNECT_STATE,
  AWS_MQTT_SUBSCRIBE_STATE,
  AWS_MQTT_PUBLISH_STATE,
  AWS_MQTT_RECEIVE_STATE,
  AWS_MQTT_DISCONNECT,
  AWS_MQTT_SELECT_STATE,
  AWS_MQTT_SLEEP_STATE,
  IDLE_STATE
} app_state_t;

volatile app_state_t application_state;

/******************************************************
*               Variable Definitions
******************************************************/

#if ENABLE_SNTP
/* Days per month for non-leap years; February adjusted when validating. */
static const uint8_t sntp_days_in_month[SNTP_MONTH_COUNT]   = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
static const char *const sntp_month_names[SNTP_MONTH_COUNT] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                                "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
#endif

IoT_Publish_Message_Params publish_iot_msg = { 0 };

fd_set read_fds;

osSemaphoreId_t data_received_semaphore;

AWS_IoT_Client mqtt_client = { 0 };
#define RSI_FD_ISSET(x, y) rsi_fd_isset(x, y)
volatile uint8_t check_for_recv_data;
extern osSemaphoreId_t select_sem;
extern volatile uint8_t pub_state, qos1_publish_handle, select_given;
int32_t status = SL_STATUS_OK;

const osThreadAttr_t thread_attributes = {
  .name       = "app",
  .attr_bits  = 0,
  .cb_mem     = 0,
  .cb_size    = 0,
  .stack_mem  = 0,
  .stack_size = 3072,
  .priority   = osPriorityNormal,
  .tz_module  = 0,
};

//! No of ltcp socktes
#define RSI_NUMBER_OF_LTCP_SOCKETS 0

//! Default number of sockets supported,max 10 sockets are supported
#define RSI_NUMBER_OF_SOCKETS (6 + RSI_NUMBER_OF_LTCP_SOCKETS)

//! Default number of sockets supported,max 10 selects are supported
#define RSI_NUMBER_OF_SELECTS (RSI_NUMBER_OF_SOCKETS)

static const sl_wifi_device_configuration_t client_init_configuration = {
  .boot_option = LOAD_NWP_FW,
  .mac_address = NULL,
  .band        = SL_SI91X_WIFI_BAND_2_4GHZ,
  .region_code = US,
  .boot_config = { .oper_mode = SL_SI91X_CLIENT_MODE,
                   .coex_mode = SL_SI91X_WLAN_ONLY_MODE,
                   .feature_bit_map =
#ifdef SLI_SI91X_MCU_INTERFACE
                     (SL_WIFI_FEAT_SECURITY_OPEN | SL_WIFI_FEAT_WPS_DISABLE | SL_SI91X_FEAT_ULP_GPIO_BASED_HANDSHAKE),
#else
                     (SL_WIFI_FEAT_SECURITY_OPEN | SL_WIFI_FEAT_AGGREGATION
#if ENABLE_NWP_POWER_SAVE
                      | SL_SI91X_FEAT_ULP_GPIO_BASED_HANDSHAKE
#endif
                      ),
#endif

                   /* ENABLE_SNTP adds SL_SI91X_TCP_IP_FEAT_SNTP_CLIENT (Standard Image only). */
                   .tcp_ip_feature_bit_map =
                     (SL_SI91X_TCP_IP_FEAT_DHCPV4_CLIENT | SL_SI91X_TCP_IP_FEAT_DNS_CLIENT | SL_SI91X_TCP_IP_FEAT_SSL
#if ENABLE_SNTP
                      | SL_SI91X_TCP_IP_FEAT_SNTP_CLIENT
#endif
#ifdef SLI_SI91X_ENABLE_IPV6
                      | SL_SI91X_TCP_IP_FEAT_DHCPV6_CLIENT | SL_SI91X_TCP_IP_FEAT_IPV6
#endif
                      | SL_SI91X_TCP_IP_FEAT_ICMP | SL_SI91X_TCP_IP_FEAT_EXTENSION_VALID),
                   /* Required for sl_si91x_set_rtc_timer() (SNTP or manual) before TLS cert checks. */
                   .custom_feature_bit_map =
                     (SL_WIFI_SYSTEM_CUSTOM_FEAT_EXTENSION_VALID | SL_SI91X_CUSTOM_FEAT_RTC_FROM_HOST),
                   .ext_custom_feature_bit_map =
                     (SL_SI91X_EXT_FEAT_XTAL_CLK | SL_SI91X_EXT_FEAT_UART_SEL_FOR_DEBUG_PRINTS
                      | SL_SI91X_EXT_FEAT_FRONT_END_SWITCH_PINS_ULP_GPIO_4_5_0 | SL_WIFI_SYSTEM_EXT_FEAT_LOW_POWER_MODE
                      | MEMORY_CONFIG
#ifdef SLI_SI917
                      | SL_SI91X_EXT_FEAT_FRONT_END_SWITCH_PINS_ULP_GPIO_4_5_0
#endif
                      ),
                   .bt_feature_bit_map = 0,
                   .ext_tcp_ip_feature_bit_map =
                     (SL_SI91X_EXT_TCP_IP_WINDOW_SCALING | SL_SI91X_EXT_TCP_IP_TOTAL_SELECTS(1)
                      | SL_SI91X_CONFIG_FEAT_EXTENSION_VALID),
                   .ble_feature_bit_map     = 0,
                   .ble_ext_feature_bit_map = 0,
#ifdef SLI_SI91X_MCU_INTERFACE
                   .config_feature_bit_map = (SL_SI91X_FEAT_SLEEP_GPIO_SEL_BITMAP | SL_WIFI_ENABLE_ENHANCED_MAX_PSP
                                              | SL_SI91X_ENABLE_NWP_LOGGING)
#else
#if ENABLE_NWP_POWER_SAVE
                   .config_feature_bit_map = (SL_SI91X_FEAT_SLEEP_GPIO_SEL_BITMAP | SL_WIFI_ENABLE_ENHANCED_MAX_PSP
                                              | SL_SI91X_ENABLE_NWP_LOGGING)
#else
                   .config_feature_bit_map = SL_SI91X_ENABLE_NWP_LOGGING
#endif
#endif
  },
  .ta_pool         = { .tx_ratio_in_buffer_pool = 0, .rx_ratio_in_buffer_pool = 0, .global_ratio_in_buffer_pool = 0 },
  .efuse_data_type = SL_SI91X_EFUSE_MFG_SW_VERSION,
  .nwp_fw_image_number = SL_SI91X_NWP_FW_IMAGE_NUMBER_0
};
/******************************************************
*               Function Definitions
******************************************************/

#if defined(SLI_SI91X_MCU_INTERFACE) && (SL_SI91X_TICKLESS_MODE == ENABLE)
void gpio_uulp_pin_interrupt_callback(uint32_t pin_intr)
{
  while (sl_si91x_gpio_get_uulp_npss_pin(pin_intr) == LOW)
    ; // waiting for the button release
  osSemaphoreRelease(data_received_semaphore);
}
#endif

void async_socket_select(fd_set *fd_read, fd_set *fd_write, fd_set *fd_except, int32_t status)
{
  UNUSED_PARAMETER(fd_except);
  UNUSED_PARAMETER(fd_write);
  UNUSED_PARAMETER(status);

  //!Check the data pending on this particular socket descriptor
  if (FD_ISSET(mqtt_client.networkStack.socket_id, fd_read)) {
    if (pub_state != 1) { //This check is for handling PUBACK in QOS1
      check_for_recv_data = 1;
      osSemaphoreRelease(data_received_semaphore);
      application_state = AWS_MQTT_SELECT_STATE;
    } else if (pub_state == 1) { //This check is for handling PUBACK in QOS1
      osSemaphoreRelease(select_sem);
    }
  }
  application_state = AWS_MQTT_SELECT_STATE;
}

void disconnect_notify_handler(AWS_IoT_Client *pClient, void *data)
{
  UNUSED_PARAMETER(pClient);
  UNUSED_PARAMETER(data);
  SL_DEBUG_LOG_V2(WARN, "MQTT disconnected abruptly and pClient state is: %d\r\n", pClient->clientStatus.clientState);
}

void subscribe_handler(struct _Client *pClient,
                       char *pTopicName,
                       short unsigned int topicNameLen,
                       IoT_Publish_Message_Params *pParams,
                       void *data)
{
  UNUSED_PARAMETER(pClient);
  UNUSED_PARAMETER(pTopicName);
  UNUSED_PARAMETER(topicNameLen);
  UNUSED_PARAMETER(data);
  printf("Data received on the Subscribed Topic: %.*s \r\n", (int)pParams->payloadLen, (char *)pParams->payload);
}

#if WRAP_PRIVATE_KEY
sl_status_t set_tls_wrapped_private_key(sl_net_credential_id_t id,
                                        sl_net_credential_type_t type,
                                        const uint8_t *key_ptr,
                                        uint32_t key_length,
                                        const uint8_t *iv)
{
  if ((key_ptr == NULL) || (key_length == 0) || ((type == SL_NET_TLS_PRIVATE_KEY_CBC_WRAP) && (iv == NULL))) {
    return SL_STATUS_INVALID_PARAMETER;
  }

  // Append the key_length with the size of IV in case of CBC WRAP mode
  size_t wrapped_key_len = key_length + ((type == SL_NET_TLS_PRIVATE_KEY_CBC_WRAP) ? SL_SI91X_IV_SIZE : 0);

  unsigned char *wrapped_key = (unsigned char *)malloc(wrapped_key_len);
  if (wrapped_key == NULL) {
    return SL_STATUS_ALLOCATION_FAILED;
  }

  // Copy the original key_ptr into the new wrapped key
  memcpy(wrapped_key, key_ptr, key_length);

  // Append the IV to the wrapped key in case of CBC WRAP mode
  if (type == SL_NET_TLS_PRIVATE_KEY_CBC_WRAP) {
    memcpy(wrapped_key + key_length, iv, SL_SI91X_IV_SIZE);
  }

  sl_status_t status = sl_net_set_credential(id, type, wrapped_key, wrapped_key_len);

  free(wrapped_key);
  return status;
}
#endif

void app_init(void)
{
  osThreadNew((osThreadFunc_t)application_start, NULL, &thread_attributes);
}

static void application_start(void *argument)
{
  UNUSED_PARAMETER(argument);
  sl_net_wifi_client_profile_t profile = { 0 };
  sl_ip_address_t ip_address           = { 0 };

  select_sem              = osSemaphoreNew(1, 0, NULL);
  data_received_semaphore = osSemaphoreNew(1, 0, NULL);

  sl_status_t status = sl_net_init(SL_NET_WIFI_CLIENT_INTERFACE, &client_init_configuration, NULL, NULL);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Unexpected error while initializing Wi-Fi: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Wi-Fi is Initialized\r\n");

#ifdef SLI_SI91X_MCU_INTERFACE
  uint8_t xtal_enable = 1;
  status              = sl_si91x_m4_ta_secure_handshake(SL_SI91X_ENABLE_XTAL, 1, &xtal_enable, 0, NULL);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to bring m4_ta_secure_handshake: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "M4-NWP secure handshake is successful\r\n");
#endif

  status = sl_net_up(SL_NET_WIFI_CLIENT_INTERFACE, SL_NET_DEFAULT_WIFI_CLIENT_PROFILE_ID);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Error while connecting to Access point: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Connected to Access point\r\n");

  status = sl_net_get_profile(SL_NET_WIFI_CLIENT_INTERFACE, SL_NET_DEFAULT_WIFI_CLIENT_PROFILE_ID, &profile);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to get client profile: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Getting client profile is successful\r\n");

#ifdef SLI_SI91X_ENABLE_IPV6
  ip_address.type = SL_IPV6;
  memcpy(&ip_address.ip.v6.bytes, &profile.ip.ip.v6.link_local_address, sizeof(sl_ipv6_address_t));
  SL_DEBUG_LOG_V2(INFO, "Link Local Address: ");
  print_sl_ip_address(&ip_address);

  memcpy(&ip_address.ip.v6.bytes, &profile.ip.ip.v6.global_address, sizeof(sl_ipv6_address_t));
  SL_DEBUG_LOG_V2(INFO, "Global Address: ");
  print_sl_ip_address(&ip_address);

  memcpy(&ip_address.ip.v6.bytes, &profile.ip.ip.v6.gateway, sizeof(sl_ipv6_address_t));
  SL_DEBUG_LOG_V2(INFO, "Gateway Address: ");
  print_sl_ip_address(&ip_address);
  SL_DEBUG_LOG_V2(INFO, "\r\n");
#else
  ip_address.type = SL_IPV4;
  memcpy(&ip_address.ip.v4.bytes, &profile.ip.ip.v4.ip_address.bytes, sizeof(sl_ipv4_address_t));
  SL_DEBUG_LOG_V2(INFO, "IP address is ");
  print_sl_ip_address(&ip_address);
  SL_DEBUG_LOG_V2(INFO, "\r\n");
#endif

#if ENABLE_SNTP
  // Standard Image flow:
  // SNTP synchronizes RTC automatically before TLS operations.
  /* Incorrect RTC year causes TLS handshake failure 0xD2 (expired server certificate). */
  status = sync_module_rtc_from_sntp();
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to sync RTC from SNTP: 0x%lx\r\n", status);
    return;
  }
#else
  // Lite Image flow:
  // SNTP is not supported.
  // Configure RTC manually with valid current date/time
  // before initiating AWS/TLS connections.
  status = configure_module_rtc_manually();
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to configure RTC manually: 0x%lx\r\n", status);
    return;
  }
#endif

  status = load_certificates_in_flash();
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Error while loading certificates: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Loaded certificates\r\n");

  status = start_aws_mqtt();
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Unexpected error occurred in AWS connection: 0x%lx\r\n", status);
    return;
  }
}

sl_status_t load_certificates_in_flash(void)
{
  sl_status_t status;

  // Load SSL CA certificate
  status = sl_net_set_credential(SL_NET_TLS_SERVER_CREDENTIAL_ID(CERTIFICATE_INDEX),
                                 SL_NET_SIGNING_CERTIFICATE,
                                 aws_starfield_ca,
                                 sizeof(aws_starfield_ca) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Loading TLS CA certificate in to FLASH Failed, Error Code : 0x%lX\r\n", status);
    return status;
  }
  SL_DEBUG_LOG_V2(INFO, "Loading TLS CA certificate at index %d Successful\r\n", CERTIFICATE_INDEX);

  // Load SSL Client certificate
  status = sl_net_set_credential(SL_NET_TLS_CLIENT_CREDENTIAL_ID(CERTIFICATE_INDEX),
                                 SL_NET_CERTIFICATE,
                                 aws_client_certificate,
                                 sizeof(aws_client_certificate) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Loading TLS certificate in to FLASH failed, Error Code : 0x%lX\r\n", status);
    return status;
  }
  SL_DEBUG_LOG_V2(INFO, "Loading TLS Client certificate at index %d Successful\r\n", CERTIFICATE_INDEX);

#if WRAP_PRIVATE_KEY
  wrap_config.key_type     = SL_SI91X_TRANSPARENT_KEY;
  wrap_config.key_size     = (sizeof(aws_client_private_key) - 1);
  wrap_config.wrap_iv_mode = SL_SI91X_WRAP_IV_ECB_MODE;
  memcpy(wrap_config.key_buffer, aws_client_private_key, wrap_config.key_size);

  if (wrap_config.wrap_iv_mode == SL_SI91X_WRAP_IV_CBC_MODE) {
    memcpy(wrap_config.wrap_iv, iv, SL_SI91X_IV_SIZE);
  }

  // Since the output of wrap API is a 16 byte aligned, update the value of wrapped_private_key_length to the next multiple of 16 bytes.
  uint32_t wrapped_private_key_length =
    ((wrap_config.key_size + SL_SI91X_DEFAULT_16BYTE_ALIGN) & (~SL_SI91X_DEFAULT_16BYTE_ALIGN));

  wrapped_private_key = (uint8_t *)malloc(wrapped_private_key_length);
  SL_VERIFY_POINTER_OR_RETURN(wrapped_private_key, SL_STATUS_NULL_POINTER);

  status = sl_si91x_wrap(&wrap_config, wrapped_private_key);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Wrapping private key failed, Error Code : 0x%lX\r\n", status);
    free(wrapped_private_key);
    return status;
  }
  SL_DEBUG_LOG_V2(INFO, "Wrapping private key is successful\r\n");

  sl_net_credential_type_t credential_type = ((wrap_config.wrap_iv_mode == SL_SI91X_WRAP_IV_ECB_MODE)
                                                ? SL_NET_TLS_PRIVATE_KEY_ECB_WRAP
                                                : SL_NET_TLS_PRIVATE_KEY_CBC_WRAP);

  status = set_tls_wrapped_private_key(SL_NET_TLS_CLIENT_CREDENTIAL_ID(CERTIFICATE_INDEX),
                                       credential_type,
                                       wrapped_private_key,
                                       wrapped_private_key_length,
                                       ((wrap_config.wrap_iv_mode == SL_SI91X_WRAP_IV_ECB_MODE) ? NULL : iv));
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Loading TLS Client wrapped private key in to FLASH Failed, Error Code : 0x%lX\r\n", status);
    free(wrapped_private_key);
    return status;
  }
  SL_DEBUG_LOG_V2(INFO, "Loading TLS Client wrapped private key at index %d Successful\r\n", CERTIFICATE_INDEX);

  free(wrapped_private_key);
#else
  // Load SSL Client private key
  status = sl_net_set_credential(SL_NET_TLS_CLIENT_CREDENTIAL_ID(CERTIFICATE_INDEX),
                                 SL_NET_PRIVATE_KEY,
                                 aws_client_private_key,
                                 sizeof(aws_client_private_key) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Loading TLS Client private key in to FLASH Failed, Error Code : 0x%lX\r\n", status);
    return status;
  }
  SL_DEBUG_LOG_V2(INFO, "Loading TLS Client private key at index %d Successful\r\n", CERTIFICATE_INDEX);
#endif

  return SL_STATUS_OK;
}

#if ENABLE_SNTP
static sl_status_t sync_module_rtc_from_sntp(void)
{
  sl_status_t status                   = SL_STATUS_FAIL;
  sl_status_t stop_status              = SL_STATUS_OK;
  sl_ip_address_t address              = { 0 };
  sl_sntp_client_config_t config       = { 0 };
  uint8_t data[NTP_DATA_BUFFER_LENGTH] = { 0 };
  sl_si91x_module_rtc_time_t rtc_time  = { 0 };
  int32_t dns_retry_count              = MAX_DNS_RETRY_COUNT;
  uint8_t sntp_retry_count             = SNTP_RETRY_COUNT;
  char time_string_copy[NTP_DATA_BUFFER_LENGTH];
  char *arr[SNTP_MAX_PARSE_TOKENS] = { 0 };
  char *token                      = NULL;
  int token_count                  = 0;
  int month_index                  = -1;
  int hour = 0, minute = 0, second = 0, millisecond = 0;
  int day = 0, year = 0;
  uint8_t max_day = 0;

  do {
    status =
      sl_net_dns_resolve_hostname_v2(NTP_SERVER_IP, DNS_TIMEOUT, DNS_API_RETRY_COUNT, SL_NET_DNS_TYPE_IPV4, &address);
    dns_retry_count--;
  } while ((dns_retry_count != 0) && (status != SL_STATUS_OK));

  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to resolve NTP server: 0x%lx\r\n", status);
    return status;
  }

  config.server_host_name = address.ip.v4.bytes;
  config.sntp_method      = SL_SNTP_UNICAST_MODE;
  config.sntp_timeout     = SNTP_CMD_TIMEOUT_MS;
  config.event_handler    = NULL;
  config.flags            = 0;

  status = sl_sntp_client_start(&config, SNTP_BLOCK_TIMEOUT_MS);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to start SNTP client: 0x%lx\r\n", status);
    return status;
  }
  SL_DEBUG_LOG_V2(INFO, "SNTP Client started successfully\r\n");

  do {
    status = sl_sntp_client_get_time_date(data, sizeof(data) - 1, SNTP_BLOCK_TIMEOUT_MS);
    if (status == SL_STATUS_OK) {
      break;
    }
    sntp_retry_count--;
  } while (sntp_retry_count != 0);

  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to get date and time from NTP server: 0x%lx\r\n", status);
    sl_sntp_client_stop(SNTP_BLOCK_TIMEOUT_MS);
    return status;
  }

  SL_DEBUG_LOG_V2(INFO, "SNTP time/date: %s\r\n", (uintptr_t)data);

  /* Parse "MMM DD, YYYY HH:MM:SS.ms" (month abbreviation) into module RTC fields. */
  strncpy(time_string_copy, (const char *)data, sizeof(time_string_copy) - 1);
  time_string_copy[sizeof(time_string_copy) - 1] = '\0';

  token = strtok(time_string_copy, " ,");
  while ((token != NULL) && (token_count < SNTP_MAX_PARSE_TOKENS)) {
    arr[token_count++] = token;
    token              = strtok(NULL, " ,");
  }

  if (token_count < SNTP_MIN_PARSE_TOKENS) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to parse SNTP time/date string\r\n");
    sl_sntp_client_stop(SNTP_BLOCK_TIMEOUT_MS);
    return SL_STATUS_FAIL;
  }

  for (int i = 0; i < SNTP_MONTH_COUNT; i++) {
    if (strstr(arr[SNTP_TOKEN_MONTH], sntp_month_names[i]) != NULL) {
      month_index = i;
      break;
    }
  }
  if (month_index < 0) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to parse month from SNTP time/date string\r\n");
    sl_sntp_client_stop(SNTP_BLOCK_TIMEOUT_MS);
    return SL_STATUS_FAIL;
  }

  if (sscanf(arr[SNTP_TOKEN_TIME], "%d:%d:%d.%d", &hour, &minute, &second, &millisecond) != SNTP_TIME_FIELD_COUNT) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to parse time from SNTP time/date string\r\n");
    sl_sntp_client_stop(SNTP_BLOCK_TIMEOUT_MS);
    return SL_STATUS_FAIL;
  }
  (void)millisecond;

  day  = atoi(arr[SNTP_TOKEN_DAY]);
  year = atoi(arr[SNTP_TOKEN_YEAR]); /* Absolute calendar year */

  max_day = sntp_days_in_month[month_index];
  if ((month_index == SNTP_FEBRUARY_INDEX) && ((year % SNTP_LEAP_YEAR_DIV4) == 0)
      && (((year % SNTP_LEAP_YEAR_DIV100) != 0) || ((year % SNTP_LEAP_YEAR_DIV400) == 0))) {
    max_day = SNTP_LEAP_FEB_DAYS;
  }

  if ((hour < 0) || (hour > SNTP_RTC_MAX_HOUR) || (minute < 0) || (minute > SNTP_RTC_MAX_MINUTE) || (second < 0)
      || (second > SNTP_RTC_MAX_SECOND) || (day < SNTP_RTC_MIN_DAY) || (day > max_day) || (year < SNTP_RTC_MIN_YEAR)
      || (year > SNTP_RTC_MAX_YEAR)) {
    SL_DEBUG_LOG_V2(ERROR, "Parsed SNTP date/time is out of range\r\n");
    sl_sntp_client_stop(SNTP_BLOCK_TIMEOUT_MS);
    return SL_STATUS_INVALID_PARAMETER;
  }

  rtc_time.tm_sec  = (uint32_t)second;
  rtc_time.tm_min  = (uint32_t)minute;
  rtc_time.tm_hour = (uint32_t)hour;
  rtc_time.tm_mday = (uint32_t)day;
  rtc_time.tm_mon  = (uint32_t)month_index;
  rtc_time.tm_year = (uint32_t)year;
  /* Weekday is unused for TLS validation; set a value in the valid [1-7] range. */
  rtc_time.tm_wday = SNTP_RTC_DEFAULT_WEEKDAY;

  stop_status = sl_sntp_client_stop(SNTP_BLOCK_TIMEOUT_MS);
  if (stop_status != SL_STATUS_OK) {
    /* Retry once; RTC sync can still succeed for TLS even if cleanup fails. */
    stop_status = sl_sntp_client_stop(SNTP_BLOCK_TIMEOUT_MS);
    if (stop_status != SL_STATUS_OK) {
      SL_DEBUG_LOG_V2(ERROR, "Failed to stop SNTP client: 0x%lx\r\n", stop_status);
    }
  }

  status = sl_si91x_set_rtc_timer(&rtc_time);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to set RTC time: 0x%lx\r\n", status);
    return status;
  }
  SL_DEBUG_LOG_V2(INFO, "RTC time set successfully (year=%lu)\r\n", (unsigned long)rtc_time.tm_year);

  /* RTC is set for TLS; do not fail the example if SNTP stop still reported an error. */
  return SL_STATUS_OK;
}
#else
static sl_status_t configure_module_rtc_manually(void)
{
  sl_status_t status                                         = SL_STATUS_FAIL;
  sl_si91x_module_rtc_time_t rtc_time                        = { 0 };
  static const uint8_t days_in_month[MANUAL_RTC_MONTH_COUNT] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  uint8_t max_day                                            = 0;

  if ((MANUAL_RTC_MON >= MANUAL_RTC_MONTH_COUNT) || (MANUAL_RTC_HOUR > MANUAL_RTC_MAX_HOUR)
      || (MANUAL_RTC_MIN > MANUAL_RTC_MAX_MINUTE) || (MANUAL_RTC_SEC > MANUAL_RTC_MAX_SECOND)
      || (MANUAL_RTC_YEAR < MANUAL_RTC_MIN_YEAR) || (MANUAL_RTC_YEAR > MANUAL_RTC_MAX_YEAR)
      || (MANUAL_RTC_WDAY < MANUAL_RTC_MIN_WEEKDAY) || (MANUAL_RTC_WDAY > MANUAL_RTC_MAX_WEEKDAY)) {
    SL_DEBUG_LOG_V2(ERROR, "MANUAL_RTC_* values are out of range\r\n");
    return SL_STATUS_INVALID_PARAMETER;
  }

  max_day = days_in_month[MANUAL_RTC_MON];
  if ((MANUAL_RTC_MON == MANUAL_RTC_FEBRUARY_INDEX) && ((MANUAL_RTC_YEAR % MANUAL_RTC_LEAP_YEAR_DIV4) == 0)
      && (((MANUAL_RTC_YEAR % MANUAL_RTC_LEAP_YEAR_DIV100) != 0)
          || ((MANUAL_RTC_YEAR % MANUAL_RTC_LEAP_YEAR_DIV400) == 0))) {
    max_day = MANUAL_RTC_LEAP_FEB_DAYS;
  }

  if ((MANUAL_RTC_MDAY < MANUAL_RTC_MIN_DAY) || (MANUAL_RTC_MDAY > max_day)) {
    SL_DEBUG_LOG_V2(ERROR, "MANUAL_RTC_MDAY is out of range for the configured month/year\r\n");
    return SL_STATUS_INVALID_PARAMETER;
  }

  rtc_time.tm_sec  = MANUAL_RTC_SEC;
  rtc_time.tm_min  = MANUAL_RTC_MIN;
  rtc_time.tm_hour = MANUAL_RTC_HOUR;
  rtc_time.tm_mday = MANUAL_RTC_MDAY;
  rtc_time.tm_mon  = MANUAL_RTC_MON;
  rtc_time.tm_year = MANUAL_RTC_YEAR;
  rtc_time.tm_wday = MANUAL_RTC_WDAY;

  status = sl_si91x_set_rtc_timer(&rtc_time);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to set RTC time: 0x%lx\r\n", status);
    return status;
  }

  SL_DEBUG_LOG_V2(INFO,
                  "RTC time set manually (year=%lu mon=%lu day=%lu %02lu:%02lu:%02lu)\r\n",
                  (unsigned long)rtc_time.tm_year,
                  (unsigned long)rtc_time.tm_mon,
                  (unsigned long)rtc_time.tm_mday,
                  (unsigned long)rtc_time.tm_hour,
                  (unsigned long)rtc_time.tm_min,
                  (unsigned long)rtc_time.tm_sec);
  return SL_STATUS_OK;
}
#endif

sl_status_t start_aws_mqtt(void)
{
#if !(defined(SLI_SI91X_MCU_INTERFACE) && ENABLE_NWP_POWER_SAVE)
  uint32_t start_time         = 0;
  uint8_t publish_timer_start = 0;
  uint8_t publish_msg         = 0;
#endif
  IoT_Error_t rc = FAILURE;

  IoT_Client_Init_Params mqtt_init_params       = iotClientInitParamsDefault;
  IoT_Client_Connect_Params mqtt_connect_params = iotClientConnectParamsDefault;

  sl_mac_address_t mac_addr = { 0 };
  char mac_id[18];
  char client_id[25];
  sl_wifi_get_mac_address(SL_WIFI_CLIENT_INTERFACE, &mac_addr);
  sprintf(mac_id,
          "%x:%x:%x:%x:%x:%x",
          mac_addr.octet[0],
          mac_addr.octet[1],
          mac_addr.octet[2],
          mac_addr.octet[3],
          mac_addr.octet[4],
          mac_addr.octet[5]);
  SL_DEBUG_LOG_V2(INFO, "MAC ID: %s \r\n", (uintptr_t)mac_id);
  sprintf(client_id, "silabs_%s", mac_id);
  SL_DEBUG_LOG_V2(INFO, "Client ID: %s\r\n", (uintptr_t)client_id);

  sl_si91x_firmware_version_t fw_version = { 0 };
  status                                 = sl_si91x_get_firmware_version(&fw_version);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Firmware version Failed, Error Code : 0x%lX\r\n", status);
  } else {
    printf("\r\nFirmware version is: %x%x.%d.%d.%d.%d.%d.%d\r\n",
           fw_version.chip_id,
           fw_version.rom_id,
           fw_version.major,
           fw_version.minor,
           fw_version.security_version,
           fw_version.patch_num,
           fw_version.customer_id,
           fw_version.build_num);
  }

  mqtt_init_params.enableAutoReconnect       = true;
  mqtt_init_params.pHostURL                  = AWS_IOT_MQTT_HOST;
  mqtt_init_params.port                      = AWS_IOT_MQTT_PORT;
  mqtt_init_params.pRootCALocation           = (char *)aws_starfield_ca;
  mqtt_init_params.pDeviceCertLocation       = (char *)aws_client_certificate;
  mqtt_init_params.pDevicePrivateKeyLocation = (char *)aws_client_private_key;
  mqtt_init_params.mqttCommandTimeout_ms     = 20000;
  mqtt_init_params.tlsHandshakeTimeout_ms    = 5000;
  mqtt_init_params.isSSLHostnameVerify       = true;
  mqtt_init_params.disconnectHandler         = disconnect_notify_handler;
  mqtt_init_params.disconnectHandlerData     = NULL;

  mqtt_connect_params.keepAliveIntervalInSec = 1200;
  mqtt_connect_params.isCleanSession         = true;
  mqtt_connect_params.MQTTVersion            = MQTT_3_1_1;
  mqtt_connect_params.pClientID              = client_id;
  mqtt_connect_params.clientIDLen            = (uint16_t)strlen(AWS_IOT_MQTT_CLIENT_ID);
  mqtt_connect_params.isWillMsgPresent       = false;
  mqtt_connect_params.pUsername              = MQTT_USERNAME;
  mqtt_connect_params.usernameLen            = strlen(MQTT_USERNAME);
  mqtt_connect_params.pPassword              = MQTT_PASSWORD;
  mqtt_connect_params.passwordLen            = strlen(MQTT_PASSWORD);

  application_state = AWS_MQTT_INIT_STATE;

  while (1) {

    switch (application_state) {

      case AWS_MQTT_INIT_STATE: {
        rc = aws_iot_mqtt_init(&mqtt_client, &mqtt_init_params);
        if (SUCCESS != rc) {
          application_state = AWS_MQTT_INIT_STATE;
          SL_DEBUG_LOG_V2(ERROR, "MQTT Initialization failed with error: %d\r\n", rc);
        } else {
          application_state = AWS_MQTT_CONNECT_STATE;
        }

      } break;
      case AWS_MQTT_CONNECT_STATE: {
        rc = aws_iot_mqtt_connect(&mqtt_client, &mqtt_connect_params);
        if (SUCCESS != rc) {
          if (rc == NETWORK_ALREADY_CONNECTED_ERROR) {
            SL_DEBUG_LOG_V2(INFO, "Network is already connected\r\n");
            application_state = AWS_MQTT_SUBSCRIBE_STATE;
          } else {
            SL_DEBUG_LOG_V2(ERROR, "MQTT connect failed with error: %d\r\n", rc);
            application_state = AWS_MQTT_INIT_STATE;
          }
        } else {
          SL_DEBUG_LOG_V2(INFO, "Connected to AWS IoT Cloud\r\n");
          application_state = AWS_MQTT_SUBSCRIBE_STATE;
        }

      } break;
      case AWS_MQTT_SUBSCRIBE_STATE: {
        rc = aws_iot_mqtt_subscribe(&mqtt_client,
                                    SUBSCRIBE_TO_TOPIC,
                                    strlen(SUBSCRIBE_TO_TOPIC),
                                    SUBSCRIBE_QOS,
                                    subscribe_handler,
                                    NULL);

        if (SUCCESS != rc) {
          if (NETWORK_DISCONNECTED_ERROR == rc) {
            SL_DEBUG_LOG_V2(ERROR, "Subscription failed with error: %d\r\n", rc);
            application_state = AWS_MQTT_CONNECT_STATE;
          } else if (NETWORK_ATTEMPTING_RECONNECT == rc) {
            // If the client is attempting to reconnect skip the rest of the loop
            continue;
          } else {
            application_state = AWS_MQTT_SUBSCRIBE_STATE;
          }
        } else {
          SL_DEBUG_LOG_V2(INFO, "Subscribed to the specified topic with QoS%d\r\n", SUBSCRIBE_QOS);
          application_state = AWS_MQTT_SELECT_STATE;
        }

      } break;

      case AWS_MQTT_SELECT_STATE: {
        {
          if (!select_given) {
            select_given = 1;
            memset(&read_fds, 0, sizeof(fd_set));

            FD_SET(mqtt_client.networkStack.socket_id, &read_fds);
            SL_DEBUG_LOG_V2(DEBUG, "Socket ID: %d\r\n", mqtt_client.networkStack.socket_id);

            status =
              sl_si91x_select(mqtt_client.networkStack.socket_id + 1, &read_fds, NULL, NULL, NULL, async_socket_select);

            SL_DEBUG_LOG_V2(DEBUG, "Select status: 0x%lX\r\n", status);
          }

          if (check_for_recv_data) {
            check_for_recv_data = 0;
            select_given        = 0;
            application_state   = AWS_MQTT_RECEIVE_STATE;
          } else if (SUBSCRIBE_QOS == QOS1 || PUBLISH_QOS == QOS1) {
            if (qos1_publish_handle == 0) {
              application_state = AWS_MQTT_PUBLISH_STATE;
            } else {
#if ENABLE_NWP_POWER_SAVE
              qos1_publish_handle = 0;
              application_state   = AWS_MQTT_SLEEP_STATE;
#else
              application_state = AWS_MQTT_PUBLISH_STATE;
#endif
            }
          } else if (SUBSCRIBE_QOS == QOS0 || PUBLISH_QOS == QOS0) {
            application_state = AWS_MQTT_PUBLISH_STATE;
          }
        }

      } break;

      case AWS_MQTT_RECEIVE_STATE: {
        rc = aws_iot_shadow_yield(&mqtt_client, 1);
        if (SUCCESS == rc) {
          SL_DEBUG_LOG_V2(DEBUG, "Yield is successful\r\n");
#if !(defined(SLI_SI91X_MCU_INTERFACE) && ENABLE_NWP_POWER_SAVE)
          publish_msg = 1;
#endif
        } else if (rc == MQTT_RX_BUFFER_TOO_SHORT_ERROR) {
          SL_DEBUG_LOG_V2(ERROR, "MQTT Yield (receive) with QoS%d failed with error: %d", SUBSCRIBE_QOS, rc);
          SL_DEBUG_LOG_V2(ERROR,
                          "(rx_buf_len=%u tx_buf_len=%u)",
                          (unsigned)AWS_IOT_MQTT_RX_BUF_LEN,
                          (unsigned)AWS_IOT_MQTT_TX_BUF_LEN);
        }
        application_state = AWS_MQTT_SELECT_STATE;

      } break;

      case AWS_MQTT_PUBLISH_STATE: {
#if !(defined(SLI_SI91X_MCU_INTERFACE) && ENABLE_NWP_POWER_SAVE)
        if ((!publish_timer_start) || publish_msg) {
#endif
          publish_iot_msg.qos        = PUBLISH_QOS;
          publish_iot_msg.payload    = MQTT_PUBLISH_PAYLOAD;
          publish_iot_msg.isRetained = 0;
          publish_iot_msg.payloadLen = strlen(MQTT_PUBLISH_PAYLOAD);

          if (SUBSCRIBE_QOS == QOS1 || PUBLISH_QOS == QOS1) {
            pub_state = 1;
          }
          printf("Data to be published: %s\r\n", MQTT_PUBLISH_PAYLOAD);
          rc = aws_iot_mqtt_publish(&mqtt_client, PUBLISH_ON_TOPIC, strlen(PUBLISH_ON_TOPIC), &publish_iot_msg);

          if (rc != SUCCESS) {
            if (rc == MQTT_REQUEST_TIMEOUT_ERROR) {
              SL_DEBUG_LOG_V2(WARN, "ACK not received for QoS%d publish\r\n", PUBLISH_QOS);
            } else {
              SL_DEBUG_LOG_V2(ERROR, "MQTT Publish with QoS%d failed with error: %d\r\n", PUBLISH_QOS, rc);
            }
            osSemaphoreRelease(select_sem);
            application_state = AWS_MQTT_DISCONNECT;
            break;
          } else {
            SL_DEBUG_LOG_V2(INFO, "QoS%d publish is successful\r\n", PUBLISH_QOS);
          }

#if !(defined(SLI_SI91X_MCU_INTERFACE) && ENABLE_NWP_POWER_SAVE)
          publish_msg = 0;
          if (!publish_timer_start) {
            publish_timer_start = 1;
            start_time          = sl_si91x_host_get_timestamp();
          }

        } else {

          if (sl_si91x_host_elapsed_time(start_time) >= PUBLISH_PERIODICITY) {
            start_time          = 0;
            publish_timer_start = 0;
            publish_msg         = 1;
            continue;
          }
        }
#endif

#if ENABLE_NWP_POWER_SAVE
        sl_wifi_performance_profile_v2_t performance_profile = { .profile         = ASSOCIATED_POWER_SAVE_LOW_LATENCY,
                                                                 .listen_interval = 1000 };
        if (!powersave_given) {
          rc = sl_wifi_set_performance_profile_v2(&performance_profile);
          if (rc != SL_STATUS_OK) {
            SL_DEBUG_LOG_V2(ERROR, "Power save configuration Failed, Error Code : %d\r\n", rc);
          }
          SL_DEBUG_LOG_V2(INFO, "Associated Power Save is enabled\r\n");
          powersave_given = 1;
        }
        if (SUBSCRIBE_QOS == QOS1 || PUBLISH_QOS == QOS1) {
          application_state = AWS_MQTT_SELECT_STATE;
        } else if (SUBSCRIBE_QOS == QOS0 || PUBLISH_QOS == QOS0) {
          application_state = AWS_MQTT_SLEEP_STATE;
        }
#else
        application_state = IDLE_STATE;
#endif
      } break;

#if ENABLE_NWP_POWER_SAVE
      case AWS_MQTT_SLEEP_STATE: {
        if (select_given == 1 && (check_for_recv_data != 1)) {

#ifdef SLI_SI91X_MCU_INTERFACE
          SL_DEBUG_LOG_V2(INFO, "M4 going to power save state..\r\n");
          SL_DEBUG_LOG_V2(INFO, "select_given before sleep: %d\r\n", select_given);
          if (osSemaphoreAcquire(data_received_semaphore, PUBLISH_PERIODICITY) == osOK) {
            SL_DEBUG_LOG_V2(INFO, "M4 woke up from power save state..\r\n");
          }
#endif
        }
        application_state = AWS_MQTT_SELECT_STATE;

      } break;
#endif
      case AWS_MQTT_DISCONNECT: {
        rc = aws_iot_mqtt_disconnect(&mqtt_client);
        if (SUCCESS != rc) {
          SL_DEBUG_LOG_V2(ERROR, "MQTT disconnection error\r\n");
        }
        application_state = AWS_MQTT_INIT_STATE;

      } break;
      case IDLE_STATE: {

        application_state = AWS_MQTT_SELECT_STATE;

      } break;

      default:
        break;
    }
  }

  return rc;
}
