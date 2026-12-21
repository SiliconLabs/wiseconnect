# Wi-Fi Commander

## Table of Contents

- [Wi-Fi Commander](#wi-fi-commander)
  - [Table of Contents](#table-of-contents)
  - [Purpose/Scope](#purposescope)
  - [Prerequisites/Setup Requirements](#prerequisitessetup-requirements)
    - [Hardware Requirements](#hardware-requirements)
    - [Software Requirements](#software-requirements)
    - [Setup Diagram](#setup-diagram)
  - [Getting Started](#getting-started)
  - [Setup from Empty Project](#setup-from-empty-project)
  - [Application Build Environment](#application-build-environment)
  - [Test the Application](#test-the-application)
  - [Exploring Supported Features and Commands](#exploring-supported-features-and-commands)
    - [Entering Commands in Wi-Fi Commander](#entering-commands-in-wi-fi-commander)

## Purpose/Scope

The Wi-Fi Commander application is a command-line interface application designed to showcase various functionalities and capabilities of SiWx91x in different scenarios and configuration modes. It serves as a quick reference guide and a hands-on demonstration of SiWx91x core features for developers and users.

## Prerequisites/Setup Requirements

Before running the application, the user will need to set up the following things:

### Hardware Requirements

- A Windows PC.

- **SoC Mode**:
  - Standalone
    - BRD4002B Wireless Pro Kit Mainboard [SI-MB4002B]
    - Radio Boards 
      - BRD4338A [SiWx917-RB4338A]
  - Kits
    - SiWG917 Dev Kit [BRD2605A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-dk2605a-wifi-6-bluetooth-le-soc-dev-kit?tab=overview)
    - SiWG917 Dev Kit [BRD2605B]
    - SiWx917 Pro Kit [Si917-PK6031A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-pro-kit?tab=overview)

### Software Requirements

- Simplicity Studio
- Wi-Fi Commander Tool
- Mobile Phone

>**Notes:**
>
>- The Wi-Fi Commander tool is used to send commands and receive corresponding responses and events from the SiWx91x device.
>- The mobile phone shown in the setup diagram is optional and can be used to verify network functionality, such as connecting to the Access Point and accessing services hosted on the SiWx91x device.

### Setup Diagram

![Figure: Setup Diagram for WiFi commander](resources/readme/wifi_commander_demo.png)

## Getting Started

The application operates on a PC, referred to as the Wi-Fi Commander tool, while the Wi-Fi stack runs on SiWx91x chipset in SoC Mode, known as the target.

The communication between the Wi-Fi Commander tool and target occurs via a serial interface (UART), which can be tunneled through USB if you are using a development kit. This communication is defined by Silicon Labs' proprietary protocol called xAPI.

Refer to the instructions here:

- Install Studio and the WiSeConnect extension.
- Connect your device to the computer.
- Upgrade your connectivity firmware.
- Create a Studio project.
- Open the Wi-Fi Commander tool.

## Setup from Empty Project

Use this section when building the application from a minimal/empty template so you can see which software components and configurations the feature needs. Creating the example from **Example Projects & Demos** installs these automatically.

The component and configuration list below is for the SoC project.

1. In Simplicity Studio, create a **SiWx91x Platform - Empty C FreeRTOS** project for your board (or another minimal Wi-Fi SoC empty template if available).
2. Open the project `.slcp` file, select the **Software Components** tab, and install the components below (search by label or component ID).
3. Apply the listed configurations and preprocessor defines.
4. Copy this example's application sources into the project (replace the empty-project sources):
   - `demo.c`
   - `xapi/xapi/xapi.c`
   - `xapi/autogen/app_wifi_commander.c`
   - `xapi/autogen/app_wifi_system_xapi_cmd_lut_handler.c`
   - `xapi/autogen/app_wifi_ap_xapi_cmd_lut_handler.c`
   - `xapi/autogen/app_wifi_net_intf_xapi_cmd_lut_handler.c`
   - `xapi/autogen/app_wifi_net_cred_xapi_cmd_lut_handler.c`
   - `xapi/autogen/app_wifi_net_profile_xapi_cmd_lut_handler.c`
   - `xapi/autogen/app_wifi_common_xapi_cmd_lut_handler.c`
   - `xapi/autogen/app_wifi_scan_xapi_cmd_lut_handler.c`
   - `xapi/autogen/app_wifi_ping_xapi_cmd_lut_handler.c`
   - `xapi/autogen/app_wifi_client_xapi_cmd_lut_handler.c`
   - `xapi/autogen/app_wifi_mqtt_client_xapi_cmd_lut_handler.c`
   - `xapi/xcommon/src/x_bit.c`
   - `xapi/xcommon/src/x_compat.c`
   - `xapi/ncp/app_ncp_freertos.c`
   - `xapi/ncp/app_ncp.c`
   - `xapi/ncp/app_simple_com_freertos.c`
   - `xapi/ncp/app_simple_com_si91x.c`
   - `xapi/app_xapi/app_xapi_system.c`
   - `xapi/app_xapi/app_xapi_ap.c`
   - `xapi/app_xapi/app_xapi_net_intf.c`
   - `xapi/app_xapi/app_xapi_net_cred.c`
   - `xapi/app_xapi/app_xapi_net_profile.c`
   - `xapi/app_xapi/app_xapi_cmd_event.c`
   - `xapi/app_xapi/app_xapi_global.c`
   - `xapi/app_xapi/app_xapi_common.c`
   - `xapi/app_xapi/app_xapi_scan.c`
   - `xapi/app_xapi/app_xapi_ping.c`
   - `xapi/app_xapi/app_xapi_client.c`
   - `xapi/app_xapi/app_xapi_mqtt_client.c`
   - `app.h`
   - `xapi/autogen/app_wifi_class.h`
   - `xapi/autogen/app_wifi_api.h`
   - `xapi/autogen/app_wifi_xapi_cmd_rx_handler.h`
   - `xapi/autogen/app_internal_wifi_api.h`
   - `xapi/xapi/xapi.h`
   - `xapi/xapi/app_xapi.h`
   - `xapi/xcommon/include/x_bit.h`
   - `xapi/xcommon/include/x_compat.h`
   - `xapi/xcommon/include/x_config.h`
   - `xapi/xcommon/include/x_types.h`
   - `xapi/ncp/app_ncp.h`
   - `xapi/ncp/app_simple_com.h`
   - `xapi/ncp/app_simple_com_config.h`
   - `xapi/ncp/app_simple_com_freertos_config.h`
   - `xapi/ncp/config/app_ncp_config.h`
   - `xapi/ncp/config/app_ncp_freertos_config.h`
   - `xapi/app_xapi/app_xapi_global.h`
   - `xapi/app_xapi/app_xapi_cmd_event.h`
   - `xapi/app_xapi/app_xapi_ap.h`
5. Configure credentials and application parameters as described in [Application Build Environment](#application-build-environment).
6. Build, flash, and run.

### Core / RTOS

- **sl_main (System Init)** (`sl_main`)
- **FreeRTOS** (`freertos`)
- **FreeRTOS Heap 3** (`freertos_heap_3`)
- **Memory Manager** (`memory_manager`)
- **System Calls** (`syscalls`)
- **Default RAM Memory Configuration** (`si91x_memory_default_config`)

### Wi-Fi / networking

- **WiSeConnect Common Library** (`wiseconnect_common`)
- **Wi-Fi** (`wifi`)
- **Offload Network Stack** (`sl_si91x_internal_stack`)
- **WiSeConnect Resources** (`wifi_resources`)
- **Network Manager** (`network_manager`)
- **Basic Network Configuration Manager** (`basic_network_config_manager`)
- **RAM Execution** (`device_needs_ram_execution`)
- **IoT Socket** (`iot_socket`)
- **USART** (`sl_usart`)
- **Application Timer** (`app_timer`)
- **Soft Reset** (`sl_si91x_soc_soft_reset`)
- **MQTT Client** (`mqtt`)

### Power / wakeup

- **ULP_UART** (`sl_ulp_uart`)

### Required configurations

In the `.slcp` **Configuration** view (and Board Control / wakeup components where applicable), set:

- `SL_LOG_CONFIG_LEVEL_COMPILE_TIME` = `SL_LOG_CONFIG_LEVEL_INFO`
- `SL_BOARD_ENABLE_VCOM` = `1`

### Preprocessor defines

In the `.slcp` **Defines**, add:

- `SLI_SI91X_DBG_MIDDLEWARE_EN`
- `SLI_SI91X_MCU_INTR_BASED_RX_ON_UART`
- `APP_WIFI_API_FULL`

### Feature-specific notes

- Demonstrates to run all commands individually

> **Tip**: Prefer creating the sample from Example Projects when you only need to run the demo. Use this empty-project path when integrating the feature into your own application.
## Application Build Environment

- The application uses the default Access Point (AP) configurations provided as below:

  - Default SSID of the WiSeConnect soft AP that will be "MY_AP_SSID".

  - Default secret key of the WiSeConnect soft AP that will be "MY_AP_PASSPHRASE".

> **Note:**
> If you want to modify the above settings, you can also do so by updating the configuration using the Wi-Fi Commander tool.

> **Recommended Settings:** For optimal configuration, see the [Recommendations Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/).

## Test the Application

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

1. Build the application.
2. Flash, run and debug the application.
3. After the application has been successfully flashed, Wi-Fi commander tool would receive `sl_wifi_evt_system_boot` event indicating module is ready and tool can now send commands and receive the corresponding responses and events.

### Evaluating with Wi-Fi Commander

 To evaluate your board using Wi-Fi Commander, follow these steps:

1. Launch Simplicity Studio on your PC.
   - Navigate to the Launcher.
   - Click on **Compatible Tools**.
   - Locate and launch **Wi-Fi Commander**.
   - Ensure your board is connected via USB before proceeding.

   ![step 1](resources/readme/wifi_commander_launcher.png)

2. Select the interface that you will use to establish a connection.

   ![step 2](resources/readme/wifi_commander_connection_interface.png)

3. Select the serial port from the list and click **Connect**.

   ![step 3](resources/readme/wifi_commander_serial_port.png)

4. Click on the **Access Point** tab to set the default configuration, test the functionality, and view the corresponding responses and events.

   ![step 4](resources/readme/wifi_commander_access_point.png)

   ![step 5](resources/readme/wifi_commander_ap_settings.png)

5. The expected outcome for the access point functionality by using the default configuration.

   ![step 5](resources/readme/wifi_commander_ap_outcome.png)

6. Click the **Smart Console** tab, where you can enter commands and receive the corresponding responses and events.

   ![step 7](resources/readme/wifi_commander_smart_console.png)

## Exploring Supported Features and Commands

The Wi-Fi Commander tool includes a built-in command set and documentation interface that allows users to explore all supported features and commands available for the SiWx91x device.

To access this information:

1. Open the Wi-Fi Commander tool from Simplicity Studio.
2. Navigate to the **API Reference** tab.

This tab displays a categorized list of supported commands, along with detailed descriptions, parameters, and expected responses.

![Figure: API Reference for WiFi commander](resources/readme/wifi_commander_api_ref_guide.png)

### Entering Commands in Wi-Fi Commander

The following example shows how to enter the commands in the Wi-Fi Commander and get the responses.

- **hello Command:-** 

 **![Hello_command_response](resources/readme/wifi_commander_hello_command.png)**
