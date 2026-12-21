/***************************************************************************/ /**
 * @file
 * @brief Enterprise EAP-TLS client using on-device EC identity generation
 *******************************************************************************
 * # License
 * <b>Copyright 2026 Silicon Laboratories Inc. www.silabs.com</b>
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
 *******************************************************************************
 *
 * Phase 1 (INSTALL_SIGNED_CLIENT_CERT=0, 5-byte sample_csr_tbs):
 *   clear the legacy EAP private-key slot, delete any existing on-device key,
 *   generate a new P-256 identity, and print SPKI.
 * Sign Phase (INSTALL_SIGNED_CLIENT_CERT=0, real sample_csr_tbs):
 *   sign that CRI with the key already on the device. Do not clear or
 *   regenerate; either erase can replace the key this CRI was built for.
 * Join Phase (INSTALL_SIGNED_CLIENT_CERT=1):
 *   load only the CA and the CA-signed client certificate. Leave the legacy
 *   private-key slot empty so the NWP uses the on-device key. Do not erase
 *   that slot on this phase; on 9117 the erase can remove the EC identity.
 *
 * USE_OFF_DEVICE_EC_KEY:
 *   0 = the on-device flow above.
 *   1 = load the lab CA, wifi_client_cert, and wifi_client_key, then join.
 *       The PKCS#8 key occupies the EAP private-key slot. That is the path
 *       that completed EAP-TLS. Writing that slot can erase the on-device
 *       identity on 9117.
 ******************************************************************************/
#include "sl_net.h"
#include "sl_net_wifi_types.h"
#include "sl_si91x_ec_identity.h"
#include "sl_si91x_csr_sign.h"
#include "cmsis_os2.h"
#include "sl_ip_types.h"
#include "sl_wifi.h"
#include <string.h>
#include "sl_utility.h"

#ifndef INSTALL_SIGNED_CLIENT_CERT
#define INSTALL_SIGNED_CLIENT_CERT 0
#endif
/* Set this to 1 to join with the off-device P-256 key. Leave it 0 for the
 * on-device identity. No other line needs to change. */
#ifndef USE_OFF_DEVICE_EC_KEY
#define USE_OFF_DEVICE_EC_KEY 0
#endif
#if USE_OFF_DEVICE_EC_KEY || INSTALL_SIGNED_CLIENT_CERT
#include "wifi_enterprise_ca.pem.h"
#endif
#if USE_OFF_DEVICE_EC_KEY
#include "wifi_client_key.pem.h"
#include "wifi_client_cert.pem.h"
#endif
#if INSTALL_SIGNED_CLIENT_CERT && !USE_OFF_DEVICE_EC_KEY
#include "wifi_ec_client.pem.h"
#endif

/******************************************************
 *               Function Declarations
 ******************************************************/
static void application_start(void *argument);
#if !USE_OFF_DEVICE_EC_KEY && !INSTALL_SIGNED_CLIENT_CERT
static void log_hex_dump(const char *label, const uint8_t *data, uint16_t data_len);
#endif

/******************************************************
 *                    Constants
 ******************************************************/
#define WIFI_ACCESS_POINT_SSID "MY_AP_SSID"
#define EC_IDENTITY_KEY_ID     0
#define EC_EAP_CIPHER_FLAGS \
  (SL_WIFI_EAP_ECDHE_ECDSA_AES128_SHA | SL_WIFI_EAP_ECDHE_ECDSA_AES256_SHA | SL_WIFI_EAP_ECDHE_ECDSA_AES128_SHA256)

/******************************************************
 *               Variable Definitions
 ******************************************************/

const osThreadAttr_t thread_attributes = {
  .name       = "app",
  .attr_bits  = 0,
  .cb_mem     = 0,
  .cb_size    = 0,
  .stack_mem  = 0,
  .stack_size = 3072,
  .priority   = osPriorityLow,
  .tz_module  = 0,
};

#if USE_OFF_DEVICE_EC_KEY || INSTALL_SIGNED_CLIENT_CERT
sl_ip_address_t ip_address           = { 0 };
sl_net_wifi_client_profile_t profile = { 0 };
#endif

static const sl_net_wifi_client_profile_t wifi_client_enterprise_eap_tls_profile = {
     .config = {
         .ssid.value = WIFI_ACCESS_POINT_SSID,
         .ssid.length = sizeof(WIFI_ACCESS_POINT_SSID)-1,
         .channel.channel = SL_WIFI_AUTO_CHANNEL,
         .channel.band = SL_WIFI_AUTO_BAND,
         .channel.bandwidth = SL_WIFI_AUTO_BANDWIDTH,
         .bssid = {{0}},
         .bss_type = SL_WIFI_BSS_TYPE_INFRASTRUCTURE,
         .security = SL_WIFI_WPA2_ENTERPRISE,
         .encryption = SL_WIFI_EAP_TLS_ENCRYPTION,
         .client_options = 0,
         .credential_id = SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID,
     },
     .ip = {
         .mode = SL_IP_MANAGEMENT_DHCP,
         .type = SL_IPV4,
         .host_name = NULL,
         .dhcp_config = {
             .min_discover_retry_interval = 5,
             .max_discover_retry_interval = 10,
             .min_request_retry_interval = 5,
             .max_request_retry_interval = 10,
             .max_discover_retries = 5,
             .max_request_retries = 10,
         }
     }
 };

static const sl_net_wifi_eap_credential_entry_t wifi_client_enterprise_eap_credential = {
  .type                 = SL_NET_EAP_CLIENT_CREDENTIAL,
  .data_length          = sizeof(sl_wifi_eap_credential_t),
  .data.username        = "user",
  .data.password        = "12345678",
  .data.certificate_key = {},
  .data.certificate_id  = EC_IDENTITY_KEY_ID,
  .data.eap_flags       = EC_EAP_CIPHER_FLAGS
};

#if !USE_OFF_DEVICE_EC_KEY && !INSTALL_SIGNED_CLIENT_CERT
/*
 * Phase 1: keep this 5-byte sample so sizeof == 5 selects the generate path.
 * Phase 2: replace with the real CRI from resources/scripts/build_cri.py (length > 5) to sign only.
 */
static const uint8_t sample_csr_tbs[] = { 0x30, 0x03, 0x02, 0x01, 0x00 };
#endif

/******************************************************
 *               Function Definitions
 ******************************************************/

void app_init(void)
{
  osThreadNew((osThreadFunc_t)application_start, NULL, &thread_attributes);
}

#if !USE_OFF_DEVICE_EC_KEY && !INSTALL_SIGNED_CLIENT_CERT
static void log_hex_dump(const char *label, const uint8_t *data, uint16_t data_len)
{
  static const char hex_digits[] = "0123456789ABCDEF";
  char line[(3 * 16) + 1];

  if ((label == NULL) || (data == NULL) || (data_len == 0)) {
    return;
  }

  for (uint16_t offset = 0; offset < data_len; offset = (uint16_t)(offset + 16)) {
    uint16_t chunk = (uint16_t)(((data_len - offset) > 16) ? 16 : (data_len - offset));
    uint16_t pos   = 0;
    for (uint16_t i = 0; i < chunk; i++) {
      uint8_t byte = data[offset + i];
      line[pos++]  = hex_digits[byte >> 4];
      line[pos++]  = hex_digits[byte & 0x0F];
      if ((i + 1) < chunk) {
        line[pos++] = ' ';
      }
    }
    line[pos] = '\0';
    SL_DEBUG_LOG_V2(INFO, "%s: %s\r\n", label, line);
  }
}
#endif

static void application_start(void *argument)
{
  UNUSED_PARAMETER(argument);
  sl_status_t status                                         = SL_STATUS_OK;
  sl_wifi_device_configuration_t wifi_enterprise_init_config = sl_wifi_default_enterprise_client_configuration;

  wifi_enterprise_init_config.boot_config.config_feature_bit_map |=
    (SL_WIFI_FEAT_EAP_TLS_V1P0 | SL_WIFI_FEAT_EAP_TLS_V1P2);

  status = sl_net_init(SL_NET_WIFI_CLIENT_INTERFACE, &wifi_enterprise_init_config, NULL, NULL);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to start Wi-Fi client interface: 0x%lx\r\n", status);
    return;
  }
#if USE_OFF_DEVICE_EC_KEY
  SL_DEBUG_LOG_V2(INFO, "Wi-Fi client interface up Success (off-device P-256)\r\n");
#else
  SL_DEBUG_LOG_V2(INFO, "Wi-Fi client interface up Success (on-device P-256)\r\n");
#endif

  status = sl_net_set_profile(SL_NET_WIFI_CLIENT_INTERFACE,
                              SL_NET_DEFAULT_WIFI_CLIENT_PROFILE_ID,
                              &wifi_client_enterprise_eap_tls_profile);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to set client profile: 0x%lx\r\n", status);
    return;
  }

  status = sl_net_set_credential(SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID,
                                 SL_NET_EAP_CLIENT_CREDENTIAL,
                                 &(wifi_client_enterprise_eap_credential.data),
                                 sizeof(sl_wifi_eap_credential_t));
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to set EAP credentials: 0x%lx\r\n", status);
    return;
  }

#if USE_OFF_DEVICE_EC_KEY
  /* PKCS#8 private key plus its certificate. The NWP uses this slot instead
     of the on-device identity. Do not use SL_NET_CERTIFICATE. */
  status = sl_net_set_credential(SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID,
                                 SL_NET_SIGNING_CERTIFICATE,
                                 wifi_enterprise_ca,
                                 sizeof(wifi_enterprise_ca) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Loading enterprise CA certificate failed: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Loaded enterprise CA certificate\r\n");

  status = sl_net_set_credential(SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID,
                                 SL_NET_PUBLIC_KEY,
                                 wifi_client_cert,
                                 sizeof(wifi_client_cert) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Loading off-device client certificate failed: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Loaded off-device client certificate into public-key slot\r\n");

  status = sl_net_set_credential(SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID,
                                 SL_NET_PRIVATE_KEY,
                                 wifi_client_key,
                                 sizeof(wifi_client_key) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Loading off-device private key failed: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Loaded off-device P-256 private key\r\n");

  status = sl_net_up(SL_NET_WIFI_CLIENT_INTERFACE, SL_NET_DEFAULT_WIFI_CLIENT_PROFILE_ID);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to bring Wi-Fi client interface up: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Wi-Fi client connected\r\n");

  status = sl_net_get_profile(SL_NET_WIFI_CLIENT_INTERFACE, SL_NET_DEFAULT_WIFI_CLIENT_PROFILE_ID, &profile);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to get client profile: 0x%lx\r\n", status);
    return;
  }
  ip_address.type = SL_IPV4;
  memcpy(&ip_address.ip.v4.bytes, &profile.ip.ip.v4.ip_address.bytes, sizeof(sl_ipv4_address_t));
  SL_DEBUG_LOG_V2(INFO, "IP address of the client: ");
  print_sl_ip_address(&ip_address);
  SL_DEBUG_LOG_V2(INFO, "\r\n");
#elif !INSTALL_SIGNED_CLIENT_CERT
  /* A real CRI means the key from the previous Phase must stay. Clearing the
   * legacy private-key slot or deleting the EC identity on 9117 can destroy it. */
  if (sizeof(sample_csr_tbs) > 5) {
    sl_si91x_csr_signing_params_t signing_params = { 0 };
    uint8_t signature_der[SL_SI91X_EC_MAX_SIGNATURE_DER_LEN];
    uint16_t signature_der_len = sizeof(signature_der);
    SL_DEBUG_LOG_V2(INFO, "Signing existing key, CRI length=%u\r\n", (unsigned)sizeof(sample_csr_tbs));
    log_hex_dump("CRI", sample_csr_tbs, (uint16_t)sizeof(sample_csr_tbs));
    signing_params.cri_der     = sample_csr_tbs;
    signing_params.cri_der_len = sizeof(sample_csr_tbs);
    signing_params.sig_alg     = SL_SI91X_EC_SIG_ALG_ECDSA_SHA256;
    status = sl_si91x_csr_sign(EC_IDENTITY_KEY_ID, &signing_params, signature_der, &signature_der_len);
    if (status != SL_STATUS_OK) {
      SL_DEBUG_LOG_V2(ERROR, "CSR sign failed: 0x%lx\r\n", status);
      return;
    }
    SL_DEBUG_LOG_V2(INFO, "CSR signed, signature length=%u\r\n", signature_der_len);
    log_hex_dump("SIG", signature_der, signature_der_len);
    SL_DEBUG_LOG_V2(INFO, "Run resources/scripts/validate_ondevice.py on this log before issuing a certificate.\r\n");
  } else {
    sl_si91x_ec_generate_params_t generate_params = { 0 };
    const sl_net_credential_id_t ec_cred_id       = SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID_KEY(EC_IDENTITY_KEY_ID);

    /* Off-device material is stored as SLI_SI91X_EAP_PRIVATE_KEY on the legacy
     * EAP client id. A PEM left there makes the NWP ignore the on-device EC
     * identity. Clear it before generating: on 9117 this erase can also remove
     * an existing EC identity, so it must not run after the new key exists. */
    status = sl_net_delete_credential(SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID, SL_NET_PRIVATE_KEY);
    if (status == SL_STATUS_OK) {
      SL_DEBUG_LOG_V2(INFO, "Cleared legacy EAP private-key slot\r\n");
    } else {
      SL_DEBUG_LOG_V2(INFO, "Legacy EAP private-key slot clear returned 0x%lx\r\n", status);
    }
    /* Delete previous on-device EC identity
    status = sl_net_delete_credential(ec_cred_id, SL_NET_DELETE_EC_PRIVATE_KEY);
    if (status == SL_STATUS_OK) {
      SL_DEBUG_LOG_V2(INFO, "Deleted previous on-device EC identity\r\n");
    } else {
      SL_DEBUG_LOG_V2(INFO, "No previous EC identity to delete (0x%lx); generating a new key\r\n", status);
    }
  */
    generate_params.curve = SL_SI91X_EC_CURVE_SECP256R1;
    status                = sl_net_generate_and_set_credential(ec_cred_id,
                                                SL_NET_GENERATE_EC_PRIVATE_KEY,
                                                &generate_params,
                                                sizeof(generate_params));
    if (status != SL_STATUS_OK) {
      SL_DEBUG_LOG_V2(ERROR, "EC key generation failed: 0x%lx\r\n", status);
      return;
    }
    SL_DEBUG_LOG_V2(INFO, "Generated new P-256 identity, SPKI length=%u\r\n", generate_params.spki_len);
    log_hex_dump("SPKI", generate_params.spki, generate_params.spki_len);
    SL_DEBUG_LOG_V2(
      INFO,
      "New key only. Build a CRI from the SPKI above, replace sample_csr_tbs[], and flash again to sign.\r\n");
  }
#else
  /*
   * The generate Phase already cleared SL_NET_PRIVATE_KEY. Leave that slot
   * empty here. Writing a PEM makes the NWP ignore the on-device identity,
   * and deleting the slot again on 9117 can erase that identity.
   */
  status = sl_net_set_credential(SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID,
                                 SL_NET_SIGNING_CERTIFICATE,
                                 wifi_enterprise_ca,
                                 sizeof(wifi_enterprise_ca) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Loading enterprise CA certificate failed: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Loaded enterprise CA certificate\r\n");

  status = sl_net_set_credential(SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID,
                                 SL_NET_PUBLIC_KEY,
                                 wifi_ec_client,
                                 sizeof(wifi_ec_client) - 1);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Loading on-device client certificate failed: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Loaded on-device client certificate into public-key slot\r\n");

  status = sl_net_up(SL_NET_WIFI_CLIENT_INTERFACE, SL_NET_DEFAULT_WIFI_CLIENT_PROFILE_ID);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to bring Wi-Fi client interface up: 0x%lx\r\n", status);
    return;
  }
  SL_DEBUG_LOG_V2(INFO, "Wi-Fi client connected\r\n");

  status = sl_net_get_profile(SL_NET_WIFI_CLIENT_INTERFACE, SL_NET_DEFAULT_WIFI_CLIENT_PROFILE_ID, &profile);
  if (status != SL_STATUS_OK) {
    SL_DEBUG_LOG_V2(ERROR, "Failed to get client profile: 0x%lx\r\n", status);
    return;
  }
  ip_address.type = SL_IPV4;
  memcpy(&ip_address.ip.v4.bytes, &profile.ip.ip.v4.ip_address.bytes, sizeof(sl_ipv4_address_t));
  SL_DEBUG_LOG_V2(INFO, "IP address of the client: ");
  print_sl_ip_address(&ip_address);
  SL_DEBUG_LOG_V2(INFO, "\r\n");
#endif
}
