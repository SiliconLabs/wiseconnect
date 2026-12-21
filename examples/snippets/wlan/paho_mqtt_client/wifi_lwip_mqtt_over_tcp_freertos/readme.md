# Wi-Fi - Paho MQTT Client Over TCP (LwIP)

## High-Level Overview

Demonstrates how to configure an MQTT client over TCP with the LwIP stack using Wi-Fi. The example connects to a broker, subscribes, and publishes.

## Table of Contents

- [Wi-Fi - Paho MQTT Client Over TCP (LwIP)](#wi-fi---paho-mqtt-client-over-tcp-lwip)
  - [Table of Contents](#table-of-contents)
  - [High-Level Overview](#high-level-overview)
  - [Purpose/Scope](#purposescope)
  - [Prerequisites/Setup Requirements](#prerequisitessetup-requirements)
    - [Hardware Requirements](#hardware-requirements)
    - [Software Requirements](#software-requirements)
    - [Setup Diagram](#setup-diagram)
  - [Getting Started](#getting-started)
  - [Setup from Empty Project](#setup-from-empty-project)
  - [Application Build Environment](#application-build-environment)
    - [Neutral-less Matter Switch Application Profile (Optional)](#neutral-less-matter-switch-application-profile-optional)
  - [Test the Application](#test-the-application)
    - [Procedure for executing the application when enabled with SSL](#procedure-for-executing-the-application-when-enabled-with-ssl)
    - [Procedure for MQTT over TLS on port 443 with ALPN (Mosquitto)](#procedure-for-mqtt-over-tls-on-port-443-with-alpn-mosquitto)
  - [Network Connect Error Codes](#network-connect-error-codes)
  - [MQTT Client Return Codes](#mqtt-client-return-codes)
  - [Additional Information](#additional-information)
    - [Steps to set up MQTT server](#steps-to-set-up-mqtt-server)
  - [Troubleshooting](#troubleshooting)
  - [Resources](#resources)
  - [Report Bugs and Get Support](#report-bugs-and-get-support)

## Purpose/Scope

This application illustrates how to configure the SiWx91x device as an Message Queuing Telemetry Transport (MQTT) client using the Paho MQTT library, with all Transmission Control Protocol/Internet Protocol (TCP/IP) networking managed by the Lightweight IP (LwIP) stack running on the host MCU. 

Operating in Wi-Fi station mode, the SiWx91x connects to a local access point and uses LwIP for socket-level communication. The application walks through the essential steps to establish a secure connection with an MQTT broker, subscribe to specific topics, and publish messages over TCP using Secure Sockets Layer/Transport Layer Security (SSL/TLS) encryption, integrated via mbedTLS.

## Prerequisites/Setup Requirements

### Hardware Requirements  

- Windows PC
- Wireless Access Point
- Windows PC1 (for running the MQTT broker)
- Windows PC2 (for running the MQTT client utility - MQTT Explorer)
- System-on-Chip (SOC) Mode:
  - BRD4338A [SiWx917-RB4338A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4338a-wifi-6-bluetooth-le-soc-radio-board?tab=overview)
  - BRD4342A [SiWx917-RB4342A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx91x-rb4342a-wifi-6-bluetooth-le-soc-radio-board?tab=overview)
  - BRD4339B [SiWx917-RB4339B](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-at)
  - BRD4340A [SiWx917-RB4340A](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-at)
  - BRD4343A [SiWx917-RB4343A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4343a-wi-fi-6-bluetooth-le-8mb-flash-radio-board-for-module?tab=overview)
  - BRD4343C [SiWx917-RB4343C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4343c-wi-fi-6-bluetooth-le-8mb-flash-radio-board-for-module?tab=overview)
  - Kits
    - SiWG917 Dev Kit [BRD2605A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-dk2605a-wifi-6-bluetooth-le-soc-dev-kit?tab=overview)
    - SiWG917 Dev Kit [BRD2605B]
  - For Soc Mode, Simplicity Studio Energy Profiler can be used to measure current consumption - [Simplicity Studio Energy Profiler](#using-simplicity-studio-energy-profiler-for-current-measurement).
- **NCP Mode** (select either the EFR32 or STM32 host MCU platform; a single platform is sufficient to run the application):
  - **Option 1: EFR32 host**
    - Silicon Labs [BRD4180B](https://www.silabs.com/development-tools/wireless/slwrb4180b-efr32xg21-wireless-gecko-radio-board?tab=overview)
    - Host MCU Eval Kit. This example has been tested with:
      - Silicon Labs [WSTK + EFR32MG21](https://www.silabs.com/development-tools/wireless/efr32xg21-bluetooth-starter-kit)
    - NCP Expansion Kit with NCP Radio Boards
      - [BRD4346A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4346a-wifi-6-bluetooth-le-soc-4mb-flash-radio-board?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
      - [BRD4357A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357a-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
      - [BRD4357C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357c-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)

  - **Option 2: STM32F411RE host**
    - [STM32F411RE](https://www.st.com/en/microcontrollers-microprocessors/stm32f411re.html) MCU
    - NCP Expansion Kit with NCP Radio Boards
      - [BRD4346A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4346a-wifi-6-bluetooth-le-soc-4mb-flash-radio-board?tab=overview) + [BRD8045C](https://www.silabs.com/development-tools/wireless/wi-fi/shield-adapter-board-for-co-processor-radio-boards?tab=overview)
      - [BRD4357A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357a-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045C](https://www.silabs.com/development-tools/wireless/wi-fi/shield-adapter-board-for-co-processor-radio-boards?tab=overview)
      - [BRD4357C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357c-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045C](https://www.silabs.com/development-tools/wireless/wi-fi/shield-adapter-board-for-co-processor-radio-boards?tab=overview)

  - Interface and host MCU supported
    - SPI : EFR32 and STM32
    - UART : EFR32

### Software Requirements

- Simplicity Studio
- [Keil IDE](https://www.keil.com/) (to be used with STM32F411RE MCU)

### Project Files

| Project | File |
|---|---|
| Wi-Fi - Host LwIP MQTT Over TCP FreeRTOS (SPI) | `wifi_host_lwip_mqtt_over_tcp_freertos_spi.slcp` |
| Wi-Fi - SoC LwIP MQTT Over TCP FreeRTOS (PSRAM) | `wifi_soc_lwip_mqtt_over_tcp_freertos_psram.slcp` |
| Wi-Fi - SoC LwIP MQTT Over TCP FreeRTOS | `wifi_soc_lwip_mqtt_over_tcp_freertos.slcp` |

### Setup Diagram

  ![Figure: Setup Diagram for SoC mode Power Save Standby Example](resources/readme/setup_soc_ncp.png)

>**Note:** The Host MCU platform (EFR32MG21) and the SiWx91x interact with each other through the SPI interface.

## Getting Started

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- [Install Simplicity Studio](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-simplicity-studio)
- [Install the WiSeConnect extension](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-the-wi-se-connect-3-extension)
- [Connect your device to the computer](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#connect-si-wx91x-to-computer)
- [Upgrade your connectivity firmware ](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#update-si-wx91x-connectivity-firmware)
- [Create a Studio project](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#create-a-project)

For details on the project folder structure, see the [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/#example-folder-structure) page.

## Setup from Empty Project

Use this section when building the application from a minimal/empty template so you can see which software components and configurations the feature needs. Creating the example from **Example Projects & Demos** installs these automatically.

The component and configuration list below is for the SoC project.

1. In Simplicity Studio, create a **SiWx91x Platform - Empty C FreeRTOS** project for your board (or another minimal Wi-Fi SoC empty template if available).
2. Open the project `.slcp` file, select the **Software Components** tab, and install the components below (search by label or component ID).
3. Apply the listed configurations and preprocessor defines.
4. Copy this example's `app.c` and `app.h` into the project (replace the empty-project sources).
5. Configure credentials and application parameters as described in [Application Build Environment](#application-build-environment).
6. Build, flash, and run.

### Core / RTOS

- **sl_main (System Init)** (`sl_main`)
- **FreeRTOS** (`freertos`)
- **FreeRTOS Heap 3** (`freertos_heap_3`)
- **Memory Manager** (`memory_manager`)
- **System Calls** (`syscalls`)

### Wi-Fi / Networking

- **MEMORY_MCU_ADVANCED_WIRELESS_BASIC** (`si91x_mem_config_3`)
- **WiSeConnect Common Library** (`wiseconnect_common`)
- **Wi-Fi** (`wifi`)
- **TLS Client** (`mbedtls_tls`)
- **X.509** (`mbedtls_x509`)
- **CTR-DRBG** (`mbedtls_random`)
- **Ciphers** (`mbedtls_cipher`)
- **Hashing and HMACs** (`mbedtls_hash`)
- **ECDH** (`mbedtls_ecdh`)
- **ECC** (`mbedtls_ecc`)
- **ASN.1 Parsing** (`mbedtls_asn1`)
- **ECDHE-Based Key Exchange** (`mbedtls_ecdhe_key_exchange`)
- **SHA-256** (`mbedtls_sha256`)
- **SHA-512** (`mbedtls_sha512`)
- **Source Code** (`mbedtls_source`)
- **RSA** (`mbedtls_rsa`)
- **CBC Mode** (`mbedtls_cipher_cbc`)
- **ECDSA** (`mbedtls_ecdsa`)
- **CCM** (`mbedtls_ccm`)
- **GCM** (`mbedtls_gcm`)
- **AES Block Cipher** (`mbedtls_aes`)
- **MD5** (`mbedtls_md5`)
- **CMAC** (`mbedtls_cmac`)
- **Configuration** (`mbedtls_config`)
- **LwIP Network Stack (Hosted)** (`sl_si91x_lwip_stack`)
- **WiSeConnect Resources** (`wifi_resources`)
- **Network Manager** (`network_manager`)
- **Basic Network Configuration Manager** (`basic_network_config_manager`)
- **Paho MQTT Embedded** (`paho_mqtt_embedded`)

### Console / Logging

- **Log - None** (`log_none`)
- **SL Log Core** (`si91x_log`)
- **Log Backend I/O Stream - Formatted Output** (`si91x_log_iostream_formatted`)
- **IO Stream** (`iostream_si91x`)
- **IO Stream Retarget STDIO** (`iostream_retarget_stdio`)
- **IO Stream UART (SiWx91x)** (`iostream_uart_si91x`), instance: `vcom`

### Required Configurations

In the `.slcp` **Configuration** view (and Board Control / wakeup components where applicable), set:

- `SL_LOG_CONFIG_LEVEL_COMPILE_TIME` = `SL_LOG_CONFIG_LEVEL_INFO`
- `SL_BOARD_ENABLE_VCOM` = `1`
- `SL_MBEDTLS_SSL_IN_CONTENT_LEN` = `6384`
- `SL_MBEDTLS_SSL_OUT_CONTENT_LEN` = `6384`
- `SL_MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED` = `1`
- `SL_MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED` = `1`
- `SL_MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED` = `1`
- `MBEDTLS_SSL_CIPHERSUITES` = `MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256`
- `SL_SI91X_WRAP_KEY_BUFFER_SIZE` = `1696`

### Preprocessor Defines

In the `.slcp` **Defines**, add:

- `SLI_MBEDTLS_CONFIG_AUTOGEN_OVERRIDE_FILE` = `"sli_lwip_mqtt_mbedtls_config.h"`

### Feature-Specific Notes

- Demonstrates how the SiWx91x device is configured as an MQTT client over TCP, connects to an MQTT broker, subscribes to a topic, and publishes messages on a particular MQTT topic using the Paho MQTT library with LwIP support

> **Tip**: Prefer creating the sample from Example Projects when you only need to run the demo. Use this empty-project path when integrating the feature into your own application.
## Application Build Environment

The application can be configured to suit your requirements and development environment. Review the following sections and make any changes needed.

In the Project Explorer pane, expand the **config** folder and open the ``sl_net_default_values.h`` file. Configure the following parameters to enable your Silicon Labs Wi-Fi device to connect to your Wi-Fi network.

- STA instance related parameters

  - DEFAULT_WIFI_CLIENT_PROFILE_SSID refers to the name with which the Wi-Fi network shall be advertised. The SiWx91x module is connected to it.

    ```c
    #define DEFAULT_WIFI_CLIENT_PROFILE_SSID "YOUR_AP_SSID"      
     ```
  - DEFAULT_WIFI_CLIENT_CREDENTIAL refers to the secret key if the access point is configured in WPA-PSK/WPA2-PSK security modes.

    ```c
    #define DEFAULT_WIFI_CLIENT_CREDENTIAL "YOUR_AP_PASSPHRASE" 
     ```
  
   - DEFAULT_WIFI_CLIENT_SECURITY_TYPE refers to the security type if the access point is configured in WPA/WPA2 or mixed security modes.

     ```c
     #define DEFAULT_WIFI_CLIENT_SECURITY_TYPE SL_WIFI_WPA2
      ```

- Other STA instance configurations can be modified if required in `default_wifi_client_profile` configuration structure.

  - MQTT_BROKER_PORT port refers to the port number on which the remote MQTT broker/server is running.

    ```c
     #define MQTT_BROKER_PORT  1883 // Standard MQTT port
     #define MQTTS_BROKER_PORT 8883 // Standard MQTTS (TLS) port
    ```

  - MQTT_BROKER_IP refers remote peer IP address (Windows PC1) on which MQTT server is running.

     ```c
     #define MQTT_BROKER_IP "192.168.10.1"
     ```

  - CLIENT_PORT port refers to the device MQTT client port number.

    ```c
    #define CLIENT_PORT 5001
     ```

  - client.ipstack->transport_type = MQTT_TRANSPORT_TCP;

     ```c
    This sets the transport type for the MQTT client to use TCP, enabling MQTT communication over a TCP connection.
     ```

  - CLIENT_ID refers to the unique ID with which the MQTT client connects to MQTT broker/server.

     ```c
     int8_t clientID[] = "WISECONNECT_SDK_TOPIC";
     ```

  - PUBLISH_MESSAGE refers to message that would be published by MQTT client.

     ```c
     uint8_t publish_message[] = "THIS IS MQTT CLIENT DEMO FROM APPLICATION";
     ```

  - QOS indicates quality of service which MQTT client uses to publish a message.

     ```c
     #define QOS 0
     ```

  - KEEP_ALIVE_PERIOD client keep alive period in seconds.

     ```c
    #define KEEP_ALIVE_PERIOD 100
     ```

  - For reliable operation, the MQTTYield's timeout_ms should be less than or equal to `keepAliveInterval * 1000`. If it exceeds timeout_ms value, the keepalive mechanism may not have enough opportunity to send a PINGREQ before MQTTYield returns. Alternatively, MQTTYield should be called frequently enough to ensure that the keepalive check is performed within the interval.

  - MQTT_CONNECT_TIMEOUT Timeout for broker connection in milliseconds.

     ```c
     #define TCP_MQTT_CONNECT_TIME_OUT 20000
     ```

  - SEND_CREDENTIALS Whether to send username and password in connect request.

     ```c
     #define SEND_CREDENTIALS 0
     ```

  - USERNAME for login credentials.

      ```c
      #define USERNAME "username"
      ```

  - PASSWORD for login credentials.

      ```c
      #define PASSWORD "password"
      ```

  - In your project configuration (refer to `app.c`, `wifi_mqtt_client_configuration.boot_config.tcp_ip_feature_bit_map`), make sure bypass mode is enabled as shown below:

    ```c
      .tcp_ip_feature_bit_map = (SL_SI91X_TCP_IP_FEAT_BYPASS | ..)
     ```

**MQTT client application level memory configuration**

The MQTT client, network layer, and TX/RX buffers are declared as separate static objects in `app.c`:

```c
static mqtt_client_t tcp_mqtt_client_instance;
static Network tcp_mqtt_network_instance;
static int8_t tcp_mqtt_tx_buffer[TCP_MQTT_CLIENT_TX_BUFFER_SIZE];
static int8_t tcp_mqtt_rx_buffer[TCP_MQTT_CLIENT_RX_BUFFER_SIZE];
```

TX and RX buffer sizes can be configured in `app.c`:

```c
#define TCP_MQTT_CLIENT_TX_BUFFER_SIZE 1500
#define TCP_MQTT_CLIENT_RX_BUFFER_SIZE 1500
```

### Neutral-less Matter Switch Application Profile (Optional)

This example can apply the Neutral-less Matter switch **POWER_SAVE** (in-use) config group on a real LwIP + MQTT workload. Profile selection is **compile-time**; runtime only chooses which config group to apply.

#### Enable Neutral-less at Compile Time

**Studio (Software Components):** Install/open **Network Manager** → **Configure** → **Application profile** → **Neutral-less Matter switch** → Save.  
That writes `#define SL_NET_APP_PROFILE SL_NET_APP_PROFILE_NEUTRAL_LESS_SWITCH` in `config/sl_net_application_profile_config.h`. Default is `SL_NET_APP_PROFILE_NONE`.

Do not also set `SL_NET_APP_PROFILE` in the project `.slcp` `configuration:` section (that conflicts with the wizard).

If Save still fails, close any VS Code/Cursor window attached to the Simplicity Studio `v6_workspace`, Refresh the project, and try Configure again.

**Non-Studio:** Edit `config/sl_net_application_profile_config.h`, or pass `-DSL_NET_APP_PROFILE=SL_NET_APP_PROFILE_NEUTRAL_LESS_SWITCH`. The config header defines `SL_NET_APP_PROFILE` only inside `#ifndef SL_NET_APP_PROFILE`, so a `-D` override is not overwritten by the default `NONE` value.

Parameter knobs (current limit, scan timeouts, etc.) are `#ifndef` macros in `sl_net_application_profile_neutral_less_config.h` and are not Studio UC fields.

#### Runtime Behavior When Neutral-less Is Selected

When `SL_NET_APP_PROFILE_NEUTRAL_LESS_SWITCH` is selected, the example adds Neutral-less-only boot opermode flags (compiled out otherwise):

| Bitmap | Flags |
| --- | --- |
| `feature_bit_map` | `SL_WIFI_FEAT_DISABLE_11AX_SUPPORT`, `SL_SI91X_FEAT_ULP_GPIO_BASED_HANDSHAKE` |
| `ext_custom_feature_bit_map` | `SL_SI91X_EXT_FEAT_LOW_POWER_MODE` (with existing `SL_SI91X_EXT_FEAT_XTAL_CLK`) |
| `ext_tcp_ip_feature_bit_map` | `SL_SI91X_CONFIG_FEAT_EXTENSION_VALID` (already set for all builds) |
| `config_feature_bit_map` | `SL_SI91X_FEAT_SLEEP_GPIO_SEL_BITMAP`, `SL_SI91X_ENABLE_ENHANCED_MAX_PSP` |

`SL_WIFI_FEAT_DISABLE_11AX_SUPPORT` keeps 802.11n-only mode active (required for POWER_SAVE / in-use).

After `sl_net_init()` and before `sl_net_up()`, the example calls `apply_neutral_less_with_power_save()`, which applies the Neutral-less **POWER_SAVE** (in-use) config group and then enables associated power save:

```c
sl_net_set_application_profile_config(SL_NET_APP_PROFILE_NEUTRAL_LESS_POWER_SAVE);

sl_wifi_performance_profile_v2_t performance_profile = { .profile = ASSOCIATED_POWER_SAVE_LOW_LATENCY };
sl_wifi_set_performance_profile_v2(&performance_profile);
```

Associated power save is enabled only after the Neutral-less API succeeds. The performance profile uses `ASSOCIATED_POWER_SAVE_LOW_LATENCY` (enhanced MAX PSP with the config bitmap above); remaining fields are left at defaults.

Because associated power save requires an active association, the example calls `enable_associated_power_save()` again after a successful `sl_net_up()`.

On success, the console logs include:

- `Neutral-less POWER_SAVE application profile config applied`
- `Associated Power Save Low latency enabled`

To temporarily leave the power-constrained set (for example when mains are present), a product application can call:

```c
sl_net_set_application_profile_config(SL_NET_APP_PROFILE_NEUTRAL_LESS_HIGH_PERFORMANCE);
```

Those aliases map to `IN_USE_SET` and `NOT_IN_USE_SET`.

#### Scan Timeout Ownership

After a successful `sl_net_set_application_profile_config()`, active and passive channel scan timeouts are owned by the applied config group. `sl_wifi_configure_timeout()` / `sl_si91x_configure_timeout()` return `SL_STATUS_OK` for those timeout types without changing profile-managed values until Wi-Fi is deinitialized. Change them by calling `sl_net_set_application_profile_config()` again with the desired group.

#### FW Retention (No Disconnect Reapply)

After a successful apply, NWP retains advanced-config and scan-timeout settings across Wi-Fi disconnect and join/rejoin failure. The application does **not** need to re-call `sl_net_set_application_profile_config()` on those events unless switching between POWER_SAVE and HIGH_PERFORMANCE, or completing a failed mid-sequence apply.

#### A/B Comparison

Build once with `SL_NET_APP_PROFILE_NONE` and once with `SL_NET_APP_PROFILE_NEUTRAL_LESS_SWITCH` to compare MQTT behavior and current on Energy Profiler–capable hardware (for example BRD4338A / BRD4343A). Target: average current over any 250 ms interval below 30 mA with associated power save enabled (requires FW support).

> **Note**: For recommended settings, see the [Recommendations Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/).

## Test the Application

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- Build the application.
- Flash, run, and debug the application.

- SoC mode

   ![Application prints](resources/readme/mqtt_application_prints_soc.png)

- SoC mode with SSL enabled

   ![Application prints](resources/readme/mqtt_application_prints_ssl_soc.png)
  
- NCP mode

   ![Application prints](resources/readme/mqtt_application_prints_ncp.png)

- NCP mode with SSL enabled

   ![Application prints](resources/readme/mqtt_application_prints_ssl_ncp.png)

Follow the steps below for successful execution of the application:

- Once the SiWx91x gets connected to the MQTT broker, it will subscribe to the topic **TOPIC_TO_BE_SUBSCRIBED (Ex: "THERMOSTAT-DATA")**. You can see the client connected and subscription success information in the MQTT broker.

   **![Client connected and subscription success information](resources/readme/mqtt_connect_subscribe.png)**

- SiWx91x publishes a message which is given in **publish_message[]**. 
  (Ex: "THIS IS MQTT CLIENT DEMO FROM APPLICATION") on **PUBLISH_TOPIC** (Ex:THERMOSTAT-DATA ).

- MQTT Explorer which is running on Windows PC2 will receive the message published by the SiWx91x EVK as it subscribed to the same topic.

   **![MQTT Explorer receives the message published by the SiWx91x EVK](resources/readme/mqtt_explorer_msg.png)**

- To publish a message using MQTT Explorer, enter the topic name under **Publish** tab, type the data that you wish to send, and then click on **Publish**. This message will be received by the SiWx91x.

    **![To publish a message using MQTT Explorer](resources/readme/mqtt_explorer_msg.png)**

- In the MQTT broker and on the terminal, you can observe the published message as the MQTT client is subscribed to that topic.

   **![In MQTT broker, user can observe the published message](resources/readme/mqtt_publish_msg_from_explorer.png)**

- SiWx91x unsubscribes to the topic that it has subscribed to after receiving the message that was published by MQTT Explorer running on Windows PC2.

- Once unsubscription is successful, SiWx91x disconnects from the broker.

   **![Unsubscribes and disconnects from the broker](resources/readme/mqtt_disconnect_from_explorer.png)**

### Procedure for Executing the Application When Enabled With SSL (LwIP)

> **Note**: For LwIP stack with mbedTLS TLS support, see [LwIP TLS Procedure](LWIP_TLS_PROCEDURE.md) for detailed instructions specific to the LwIP implementation.

1. Install MQTT broker in Windows PC1 which is connected to the access point through LAN.

2. Update the `mosquitto.conf` file with the proper file paths, in which the certificates are available in the mosquitto.conf file.

3. Also, add `certs` folder to the mosquitto broker folder.

4. Execute the following command in MQTT server installed folder. (Ex:  `C:\Program Files\mosquitto>mosquitto.exe -c mosquitto.conf -v`)

   `mosquitto.exe -c mosquitto.conf -v`  
  
   **![Run MQTTS server](resources/readme/mqtt_server.png)**

5. If you see any error - Unsupported tls_version **tlsv1**, just comment the **tls_version tlsv1** in `mosquitto.conf` file.

>**Note:**
> Multiple concurrent Paho MQTT client instances are supported over TCP when using the LwIP hosted stack (with or without TLS via mbedTLS). Each `Client` uses its own `Network`/socket.

- If mosquitto is not allowing external connections to the broker, add the following lines in the `mosquitto.conf` file:

   ```conf
   listener 1883
   allow_anonymous true
   ```

- For SSL support, add the following configuration in the `mosquitto.conf` file.

  ```conf
   listener 8883
   allow_anonymous true
   # Paths to SSL / TLS certificates
   certfile \resources\certificates\server.crt
   keyfile \resources\certificates\server.key
   cafile \resources\certificates\ca.crt
   require_certificate false
  ```

- To use a different configuration file for the mosquitto broker, use the following command:
  `mosquitto -v -p 1883 -c config/mosquitto.conf`
  where **config** is the sub-folder and **mosquitto.conf** is a different config file than the default.

### Procedure for MQTT over TLS on port 443 with ALPN (Mosquitto)

Use this when the MQTT broker listens on port 443 and requires ALPN negotiation with protocol name `mqtt` (common for Mosquitto behind TLS-terminating proxies or direct MQTT-over-TLS on 443).

1. Configure Mosquitto to listen on port 443 with ALPN support. Example `mosquitto.conf` snippet:

   ```conf
   listener 443
   protocol mqtt
   allow_anonymous true
   certfile \resources\certificates\server.crt
   keyfile \resources\certificates\server.key
   cafile \resources\certificates\ca.crt
   ```

   > Mosquitto 2.x supports `protocol mqtt` on TLS listeners to advertise the `mqtt` ALPN identifier. Verify your Mosquitto version supports this option.

2. In the Simplicity Studio project (`.slcp`), add these defines under the `paho_mqtt_embedded` component:

   ```yaml
   define:
     - name: MQTT_TLS_ALPN_ENABLED
       value: '1'
     - name: MQTT_TLS_ALPN_PROTOCOL
       value: '"mqtt"'
   ```

3. In `app.c` of this example:

   - Enable SSL/TLS for the MQTT connection (same as the standard LwIP TLS procedure)
   - Set `MQTT_BROKER_PORT` to `443`

4. Build, flash, and run. The Paho LwIP port configures ALPN through mbedTLS (`mbedtls_ssl_conf_alpn_protocols`) during TLS setup when `MQTT_TLS_ALPN_ENABLED` is `1`. ALPN support is enabled in `sli_lwip_mqtt_mbedtls_config.h` via `MBEDTLS_SSL_ALPN`.

> **Note:** ALPN support in this SDK applies to **MQTT over TCP/TLS** only. The WebSocket transport example does not configure TLS ALPN. Secure WebSocket (WSS) on port 443 would typically negotiate `http/1.1` at the TLS layer rather than `mqtt`; that use case is not covered by this integration.

## Additional Information

### Steps to set up MQTT server

1. To run MQTT broker on port 1883 in Windows PC1, open the command prompt and go to the MQTT installed folder (Ex: `C:\Program Files\mosquitto`) and run the following command:

   ```c
   mosquitto.exe -c mosquitto.conf -v
   ```

   **![Run MQTT broker in Windows PC1](resources/readme/mqtt_server.png)**

2. Open MQTT Explorer in Windows PC2 and delete the existing connections, if any, and click **Advanced** as shown in the following image.

   **![Delete the existing connections](resources/readme/mqtt_delete_connections.png)**

3. Delete the existing topic names if any. Enter the desired **TOPIC_NAME** in the topic field and click **ADD**. The desired topic name then can be observed in the topic list. Click **BACK** as shown in the image below.

   **![Add TOPIC NAME in topic field](resources/readme/mqtt_add_topic_name.png)**

4. Connect to MQTT broker by entering the IP address and port number of Windows PC1 in HOST and PORT fields in MQTT Explorer respectively, and click **CONNECT**. If you are running your MQTT broker on the same PC, configure the settings as shown in the following image.

   **![MQTT broker Configuration](resources/readme/mqtt_connect.png)**

5. If SSL is enabled, enable **Encryption (TLS)** in MQTT Explorer. Then, go to **Advanced** > **Certificates**, click on **Server certificate (CA)**, and add the CA certificate (`ca.crt`) from the `resources\certificates` directory. Refer to the following images for step-by-step guidance.

   **![Adding CA certificate in MQTT Explorer](resources/readme/mqtt_explorer_add_cacert1.png)**

   **![Adding CA certificate in MQTT Explorer](resources/readme/mqtt_explorer_add_cacert2.png)**

   **![Adding CA certificate in MQTT Explorer](resources/readme/mqtt_explorer_add_cacert3.png)**

## Procedure to configure for IPv6

- Define the following macros in the application to enable IPv6 support:

   - `SLI_SI91X_ENABLE_IPV6`
   - `LWIP_IPV6`

   **![IPv6 configuration macros](resources/readme/mqtt_over_lwip_IPv6_config.png)**

- Use the Mosquitto command line to test the example because the MQTT Explorer application does not support IPv6.

- The following commands can be used to test the MQTT client with IPv6 addresses using the Mosquitto command line:

1. `mosquitto_sub -h 2409:40f2:2044:d93c:f088:79d:19aa:c1c3 -p 1883 -t THERMOSTAT-DATA`

     This command runs the Mosquitto client in subscriber mode.  It will connect to the MQTT broker and listen for messages published to a specific topic.

     - `-h 2409:40f2:2044:d93c:f088:79d:19aa:c1c3`: Specifies the hostname or IP address of the MQTT broker to connect to. In this example, it's an IPv6 address.
     - `-p 1883`: Specifies the network port that the MQTT broker is listening on. The default MQTT port is 1883.
     - `-t THERMOSTAT-DATA`: Specifies the topic that the client should subscribe to. The client will receive any messages published to this topic.

2. `mosquitto_pub -h 2409:40f2:2044:d93c:f088:79d:19aa:c1c3 -p 1883 -t THERMOSTAT-DATA -m "hello"`

     This command runs the Mosquitto client in publisher mode. It connects to the MQTT broker, publishes a message to a specific topic, and then automatically disconnects and closes the client.

     - `-h 2409:40f2:2044:d93c:f088:79d:19aa:c1c3`: Like the `-h` option for `mosquitto_sub`, this specifies the hostname or IP address of the MQTT broker to connect to.
     - `-p 1883`: This is the same as the `-p` option for `mosquitto_sub`, specifying the network port of the MQTT broker.
     - `-t THERMOSTAT-DATA`: Specifies the topic that the client should publish the message to.
     - `-m "hello"`: Specifies the message to publish. In this example, the message is the string "hello".

>**Notes:**
>
> To generate the certificates locally, run the following commands:
>
> 1. Generate CA private key `openssl genrsa -out ca.key 2048`
> 2. Create CA certificate `openssl req -new -x509 -days 365 -key ca.key -out ca.crt`
> 3. Generate server private key `openssl genrsa -out server.key 2048`
> 4. Create server certificate signing request `openssl req -new -key server.key -out server.csr`
> 5. Sign server certificate with CA `openssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial -out server.crt`

## Network Connect Error Codes

This example uses `sl_paho_network_connect()`. Prefer it for new applications. `NetworkConnect()` remains available for legacy code.

### NetworkConnect() (legacy)

| Value | Meaning |
|-------|---------|
| 0 | Success |
| -1 | Null `Network` structure |
| -2 | Null address |
| -3 | Invalid transport type |
| -4 | TLS hostname required (`NETWORK_ERROR_TLS_HOSTNAME_REQUIRED`) |
| Other negatives | Transport / TLS failure (values can overlap) |

### sl_paho_network_connect() (recommended)

| Range | Domain |
|-------|--------|
| 0 | Success |
| -1 … -99 | Network (e.g. -1 null structure, -2 null address, -3 invalid type, -5 invalid flags) |
| -101 … -199 | WebSocket |
| -201 … -299 | TCP |
| -301 … -399 | TLS (e.g. -301 hostname required) |

Named constants are in `sl_paho_error_codes.h` (`SL_NETWORK_ERR_*`, `SL_NETWORK_TCP_ERR_*`, `SL_NETWORK_TLS_ERR_*`).

## MQTT Client Return Codes

Paho MQTT APIs used in this example return Eclipse Paho Embedded C codes.

- Client API return codes (`SUCCESS`, `FAILURE`, `BUFFER_OVERFLOW`): [MQTTClient.h](https://github.com/eclipse-paho/paho.mqtt.embedded-c/blob/master/MQTTClient-C/src/MQTTClient.h)
- CONNACK return codes from `MQTTConnect()`: [MQTTConnect.h](https://github.com/eclipse-paho/paho.mqtt.embedded-c/blob/master/MQTTPacket/src/MQTTConnect.h)

### Client API Return Codes (enum returnCode)

| Value | Name | Meaning |
|-------|------|---------|
| 0 | SUCCESS | Operation succeeded |
| -1 | FAILURE | Generic failure |
| -2 | BUFFER_OVERFLOW | Packet buffer too small |

### MQTTConnect() CONNACK Codes (enum connack_return_codes)

| Value | Name | Meaning |
|-------|------|---------|
| 0 | MQTT_CONNECTION_ACCEPTED | Connection accepted |
| 1 | MQTT_UNNACCEPTABLE_PROTOCOL | Unacceptable protocol version |
| 2 | MQTT_CLIENTID_REJECTED | Client identifier rejected |
| 3 | MQTT_SERVER_UNAVAILABLE | Server unavailable |
| 4 | MQTT_BAD_USERNAME_OR_PASSWORD | Bad username or password |
| 5 | MQTT_NOT_AUTHORIZED | Not authorized |

### MQTT-Related Functions in This Example

| Function | Purpose |
|----------|---------|
| `MQTTClient()` | Initialize the Paho client |
| `sl_paho_network_connect()` | Establish TCP/TLS transport over LwIP |
| `MQTTConnect()` | Send CONNECT and wait for CONNACK |
| `MQTTSubscribe()` | Subscribe to a topic |
| `MQTTPublish()` | Publish a message |
| `MQTTYield()` | Process inbound packets / keep-alive |
| `MQTTUnsubscribe()` | Unsubscribe from a topic |
| `MQTTDisconnect()` | Disconnect from the broker |

## Troubleshooting

If you encounter issues while running this example, check the following:

- Verify Wi-Fi credentials and MQTT broker settings in project configuration files.
- Ensure that the MQTT broker is running on the configured IP and port.
- Confirm LwIP network interface is up and has a valid IP before MQTT connect.

## Resources

- [WiSeConnect Getting Started Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/)
- [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/#example-folder-structure)
- [WiSeConnect Recommended Settings Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/)
- [Paho Embedded C — MQTTClient.h return codes](https://github.com/eclipse-paho/paho.mqtt.embedded-c/blob/master/MQTTClient-C/src/MQTTClient.h)
- [Paho Embedded C — MQTTConnect.h CONNACK codes](https://github.com/eclipse-paho/paho.mqtt.embedded-c/blob/master/MQTTPacket/src/MQTTConnect.h)

## Report Bugs and Get Support

Report any issues you find through the [Silicon Labs Community](https://www.silabs.com/community).
