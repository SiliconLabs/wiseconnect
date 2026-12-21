# Wi-Fi Bluetooth LE - Power Save

## High-Level Overview

Demonstrates how to configure Wi-Fi standby and Bluetooth LE connected power save in coexistence using Wi-Fi and Bluetooth LE.

## Table of Contents

- [Wi-Fi Bluetooth LE - Power Save](#wi-fi-bluetooth-le-power-save)
  - [Table of Contents](#table-of-contents)
  - [High-Level Overview](#high-level-overview)
  - [Purpose / Scope](#purpose--scope)
  - [Prerequisites / Setup Requirements](#prerequisites--setup-requirements)
    - [Hardware Requirements](#hardware-requirements)
    - [Software Requirements](#software-requirements)
    - [Setup Diagram](#setup-diagram)
  - [Getting Started](#getting-started)
  - [Setup from Empty Project](#setup-from-empty-project)
  - [Application Build Environment](#application-build-environment)
    - [Optional NWP Logging](#optional-nwp-logging)
    - [Project Creation](#project-creation)
      - [SoC Mode](#soc-mode)
      - [NCP Mode](#ncp-mode)
    - [Tera Term Setup (for NCP and SoC Modes)](#tera-term-setup---for-ncp-and-soc-modes)
  - [Application Configuration Parameters](#application-configuration-parameters)
    - [Configuring the WLAN task](#configuring-the-wlan-task)
    - [Configuring the BLE task](#configuring-the-ble-task)
    - [Configuring the BLE Application](#configuring-the-ble-application)
  - [Build and Test the Application](#build-and-test-the-application)
      - [SoC Mode](#soc-mode-2)
    - [Tickless Mode](#tickless-mode)
      - [NCP Mode](#ncp-mode-1)
    - [Loading the Application Image](#loading-the-application-image)
    - [Steps to verify the WLAN Station BLE Power Save Example](#steps-to-verify-the-wlan-station-ble-power-save-example)
      - [Steps to be followed to verify WLAN Station BLE Provisioning with Android **Simplicity Connect App**](#steps-to-be-followed-to-verify-wlan-station-ble-provisioning-with-android-simplicity-connect-app)

  - [Troubleshooting](#troubleshooting)
  - [Resources](#resources)
  - [Report Bugs and Get Support](#report-bugs-and-get-support)

## Purpose / Scope

The coex application demonstrates the procedure for configuring a device in WiSeConnect coex mode with WLAN standby and BLE connected power save.

In this coex application, Silicon Labs BLE device connects with remote BLE device (for example, Smart phone with Simplicity Connect App) and issues a connected power save command to the module. 
In parallel, the Silicon Labs WiFi interface connects with an Access Point in station mode and issues a connected power save command.

## Prerequisites / Setup Requirements

Before running the application, the user will need the following things to setup.

### Hardware Requirements

- Windows PC.
- SiWx91x Wi-Fi Evaluation Kit. The SiWx91x supports multiple operating modes. See [Operating Modes]() for details.
- **SoC Mode**:
  - Standalone
    - BRD4002B Wireless Pro Kit Mainboard [SI-MB4002B](https://www.silabs.com/development-tools/wireless/wireless-pro-kit-mainboard?tab=overview)
    - Radio Boards 
      - BRD4338A [SiWx917-RB4338A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4338a-wifi-6-bluetooth-le-soc-radio-board?tab=overview)
      - BRD4342A [SiWx917-RB4342A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx91x-rb4342a-wifi-6-bluetooth-le-soc-radio-board?tab=overview)
      - BRD4339B [SiWx917-RB4339B](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-at)
      - BRD4340A [SiWx917-RB4340A](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-at)
      - BRD4343A [SiWx917-RB4343A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4343a-wi-fi-6-bluetooth-le-8mb-flash-radio-board-for-module?tab=overview)
      - BRD4343C [SiWx917-RB4343C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4343c-wi-fi-6-bluetooth-le-8mb-flash-radio-board-for-module?tab=overview)
  - Kits
  	- SiWG917 Dev Kit [BRD2605A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-dk2605a-wifi-6-bluetooth-le-soc-dev-kit?tab=overview)
  	- SiWG917 Dev Kit [BRD2605B]
  	- SiWx917 Pro Kit [Si917-PK6031A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-pro-kit?tab=overview)
  	- SiWx917 Pro Kit [Si917-PK6032A]
    - SiWx917 AC1 Module Explorer Kit [BRD2708A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-ek2708a-explorer-kit?tab=overview)
  	
- **NCP Mode** (select either the EFR32 or STM32 host MCU platform; a single platform is sufficient to run the application):
  - **Option 1: EFR32 host**
    - Standalone
      - BRD4002B Wireless Pro Kit Mainboard [SI-MB4002B](https://www.silabs.com/development-tools/wireless/wireless-pro-kit-mainboard?tab=overview)
      - EFR32xG24 Wireless 2.4 GHz +10 dBm Radio Board [xG24-RB4186C](https://www.silabs.com/development-tools/wireless/xg24-rb4186c-efr32xg24-wireless-gecko-radio-board?tab=overview)
      - NCP Expansion Kit with NCP Radio Boards
        - [BRD4346A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4346a-wifi-6-bluetooth-le-soc-4mb-flash-radio-board?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
        - [BRD4357A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357a-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
        - [BRD4357C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357c-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
    - Kits
    	- EFR32xG24 Pro Kit +10 dBm [xG24-PK6009A](https://www.silabs.com/development-tools/wireless/efr32xg24-pro-kit-10-dbm?tab=overview)

  - Wireless Access point
  - Android Phone or iPhone with **Simplicity Connect App(formerly EFR Connect App)**, which is available in Play Store and App Store.
  - Windows PC2 with SSL server application (openssl)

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


- [Keil IDE](https://www.keil.com/) (to be used with STM32F411RE MCU)
- Embedded Development Environment

  - For Silicon Labs EFx32, use the latest version of [Simplicity Studio](https://www.silabs.com/developers/simplicity-studio)
  - Download and install the Silicon Labs [Simplicity Connect App(formerly EFR Connect App)](https://www.silabs.com/developers/simplicity-connect-mobile-app ) in the Android/iOS smart phones for testing BLE applications. Users can also use their choice of BLE apps available in Android/iOS smart phones.
  - Other BLE mobile apps for testing:
    - [nRF Connect](https://play.google.com/store/apps/details?id=no.nordicsemi.android.mcp) (Android and iOS)
    - [Light Blue](https://apps.apple.com/us/app/lightblue/id557428110) (iOS)
  - Download Open SSL for windows from below link,  
     [http://ufpr.dl.sourceforge.net/project/gnuwin32/openssl/0.9.8h-1/openssl-0.9.8h-1-bin.zip](http://ufpr.dl.sourceforge.net/project/gnuwin32/openssl/0.9.8h-1/openssl-0.9.8h-1-bin.zip)


### Project Files

| Project | File |
|---|---|
| Wi-Fi Bluetooth LE - Host Power Save FreeRTOS (SPI) | `wifi_ble_host_power_save_freertos_spi.slcp` |
| Wi-Fi Bluetooth LE - SoC Power Save FreeRTOS (PSRAM) | `wifi_ble_soc_power_save_freertos_psram.slcp` |
| Wi-Fi Bluetooth LE - SoC Power Save FreeRTOS | `wifi_ble_soc_power_save_freertos.slcp` |

### Setup Diagram

- **SoC Mode :**

   ![](resources/readme/setup_soc.png)

- **NCP Mode :**

   ![](resources/readme/setup_ncp.png)

Follow the [Getting Started with WiSeConnect SDK](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) guide to set up the hardware connections and Simplicity Studio IDE.

## Getting Started

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- [Install Simplicity Studio](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-simplicity-studio)
- [Install WiSeConnect extension](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-the-wi-se-connect-extension)
- [Connect your device to the computer](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#connect-si-wx91x-to-computer)
- [Upgrade your connectivity firmware](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#update-si-wx91x-connectivity-firmware)
- [Create a Studio project](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#create-a-project)

For details on the project folder structure, see the [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/#example-folder-structure) page.

## Setup from Empty Project

Use this section when building the application from a minimal/empty template so you can see which software components and configurations the feature needs. Creating the example from **Example Projects & Demos** installs these automatically.

The component and configuration list below is for the SoC project.

1. In Simplicity Studio, create a **SiWx91x Platform - Empty C FreeRTOS** project for your board (or another minimal Wi-Fi SoC empty template if available).
2. Open the project `.slcp` file, select the **Software Components** tab, and install the components below (search by label or component ID).
3. Apply the listed configurations.
4. Copy this example's application sources into the project (replace the empty-project sources):
   - `app.c`
   - `ble_app.c`
   - `wifi_app.c`
   - `app.h`
   - `app_config.h`
   - `ble_config.h`
   - `wifi_app.h`
5. Configure credentials and application parameters as described in [Application Build Environment](#application-build-environment).
6. Build, flash, and run.

### Core / RTOS

- **Default RAM Memory Configuration** (`si91x_memory_default_config`)
- **System Calls** (`syscalls`)
- **sl_main (System Init)** (`sl_main`)
- **FreeRTOS** (`freertos`)
- **FreeRTOS Heap 3** (`freertos_heap_3`)
- **Memory Manager** (`memory_manager`)
- **Singly-Linked List** (`slist`)

### Wi-Fi / networking

- **RSI User Configuration** (`rsilib_userconfig`)
- **Core** (`rsilib_chip`)
- **MCU Subsystem** (`sl_si91x_mcu`)
- **BSD Socket** (`bsd_socket`)
- **Network Manager** (`network_manager`)
- **Basic Network Configuration Manager** (`basic_network_config_manager`)
- **WiSeConnect Common Library** (`wiseconnect_common`)
- **Wi-Fi** (`wifi`)
- **SiWx91x Wireless** (`sl_si91x_wireless`)
- **SiWx91x Asynchronous Socket** (`sl_si91x_asynchronous_socket`)
- **Offload Network Stack** (`sl_si91x_internal_stack`)
- **WiSeConnect Resources** (`wifi_resources`)
- **BLE** (`ble`)

### Power / wakeup

- **PM UULP Wireless Wakeup** (`wireless_wakeup_ulp_component`)
- **Power Manager** (`sl_power_manager`)
- **PM UULP GPIO** (`gpio_npss_component`)

### Console / logging

- **Debug Unit** (`si91x_debug`)
- **Log - None** (`log_none`)
- **SL Log Core** (`si91x_log`)
- **Log Backend I/O Stream - Formatted Output** (`si91x_log_iostream_formatted`)
- **IO Stream** (`iostream_si91x`)
- **IO Stream Retarget STDIO** (`iostream_retarget_stdio`)
- **IO Stream UART (SiWx91x)** (`iostream_uart_si91x`), instance: `vcom`

### Required configurations

In the `.slcp` **Configuration** view (and Board Control / wakeup components where applicable), set:

- `SL_LOG_CONFIG_LEVEL_COMPILE_TIME` = `SL_LOG_CONFIG_LEVEL_INFO`
- `SL_BOARD_ENABLE_VCOM` = `1`
- `SL_ENABLE_GPIO_WAKEUP_SOURCE` = `1`
- `ENABLE_NPSS_GPIO_2` = `1`

### Feature-specific notes

- The coex application demonstrates the procedure about how to configure the device in WisConnect coex mode with wlan standby and ble connected power save.

> **Tip**: Prefer creating the sample from Example Projects when you only need to run the demo. Use this empty-project path when integrating the feature into your own application.
## Application Build Environment

### Optional NWP Logging

NWP logging is disabled by default in this example to preserve accurate power-save measurements.

To enable NWP logging for debugging, set `ENABLE_NWP_LOGGING` to `1` in `app.c`. Enabling NWP logging may impact power-save current.


### Project Creation

#### SoC Mode

1. Ensure the SiWx91x setup is connected to your PC.

   - In the Simplicity Studio IDE, the SiWx91x SoC board will be detected under **Debug Adapters** pane as shown below.

     ![Soc Board detection](resources/readme/socboarddetection111.png)

   - Ensure the latest Simplicity SDK (formerly Gecko SDK) along with the WiSeConnect extension is added to Simplicity Studio.

   - Go to the 'EXAMPLE PROJECT & DEMOS' tab and select *Wi-Fi Bluetooth LE - SoC Power Save FreeRTOS* application.

   - Click 'Create'. The "New Project Wizard" window appears. Click 'Finish'.

     ![](resources/readme/create_project2.png)

#### NCP Mode

1. Ensure the EFx32 and SiWx91x setup is connected to your PC.

   - In the Simplicity Studio IDE, the EFR32 board will be detected under **Debug Adapters** pane as shown below.

     ![](resources/readme/efr32.png)

   - Ensure the latest Simplicity SDK (formerly Gecko SDK) along with the WiSeConnect extension is added to Simplicity Studio.

   - Go to the 'EXAMPLE PROJECT & DEMOS' tab and select *Wi-Fi Bluetooth LE - Host Power Save FreeRTOS (SPI)* application.

   - Click 'Create'. The "New Project Wizard" window appears. Click 'Finish'.

    ![creation_final](resources/readme/create_project2.png)

## Tera Term Setup (for NCP and SoC Modes)

1. Open the Tera Term tool.

   - For SoC mode, choose the serial port to which USB to UART converter is connected and click on **OK**.

      ![UART - SoC](resources/readme/port_selection_soc.png)

   - For NCP mode, choose the J-Link port and click on **OK**.

      ![J-link - NCP](resources/readme/port_selection.png)

2. Navigate to the Setup → Serial port and update the baud rate to **115200** and click on **OK**.

   ![Serial port](resources/readme/serial_port_setup.png)

   ![Baud rate](resources/readme/serial_port.png)

## Application Configuration Parameters

The application can be configured to suit your requirements and development environment. Read through the following sections and make any changes needed.

### Configuring the WLAN task

1. Open `wifi_app.c` and update/modify the following macros:

   - SSID refers to the name of the Access point.

     ```c
     #define SSID          "ACCESSPOINT SSID"
     ```

   - PSK refers to the secret key if the Access point configured in WPA-PSK/WPA2-PSK security modes.

     ```c
     #define PSK           "<psk>"
     ```

   - To run as SSL client, set `SSL_CLIENT` in `app_config.h`:

     ```c
     #define SSL_CLIENT     1
     ```

     If SSL_CLIENT set to 1, the application will load the necessary SSL certificates from default global resources/ folder.
     By default, application loading "cacert.pem" certificate if it is enabled.

     If SSL_CLIENT set to 0, will use the normal TCP sockets for communication.

     When SSL is enabled, the CA certificate is loaded into NWP flash at credential index `CERTIFICATE_INDEX` in `app_config.h` (default `0`). This example uses a single CA (`cacert.pem`); keep `CERTIFICATE_INDEX` at `0` unless you align socket/TLS configuration with another slot.

     ```c
     #define CERTIFICATE_INDEX  0
     ```

   - SERVER_PORT port refers remote SSL server port number

     ```c
     #define SERVER_PORT         5001
     ```

   - SERVER_IP_ADDRESS refers remote peer IP address to connect with SSL server socket.

     ```c
     #define SERVER_IP_ADDRESS      "192.168.43.99"
     ```

### Configuring the BLE task

ble_config.h files are already set with the above desired configuration for this example.

### Configuring the BLE Application

1. Open `ble_app.c` file and update/modify following macros: 

   - Default power save mode configuration is set to low power mode 2 (ASSOCIATED_POWER_SAVE) with maximum power save (RSI_MAX_PSP) with message based hand shake.

     ```c
     #define   PSP_TYPE                RSI_MAX_PSP
     ```

   - RSI_BLE_NEW_SERVICE_UUID refers to the attribute value of the newly created service.

     ```c
     #define RSI_BLE_NEW_SERVICE_UUID                     0xAABB
     ```

   - RSI_BLE_ATTRIBUTE_1_UUID refers to the attribute type of the first attribute under this service (RSI_BLE_NEW_SERVICE_UUID).

     ```c
     #define RSI_BLE_ATTRIBUTE_1_UUID                      0x1AA1
     ```

   - RSI_BLE_ATTRIBUTE_2_UUID refers to the attribute type of the second attribute under this service (RSI_BLE_NEW_SERVICE_UUID).

     ```c
     #define RSI_BLE_ATTRIBUTE_2_UUID                      0x1BB1
     ```

   - RSI_BLE_MAX_DATA_LEN refers to the maximum length of the attribute data.

     ```c
     #define RSI_BLE_MAX_ DATA_LEN                         20
     ```

   - RSI_BLE_APP_DEVICE_NAME refers name of the Silicon Labs device to appear during scanning by remote devices.

     ```c
     #define RSI_BLE_APP_DEVICE_NAME                       "WLAN_BLE_SIMPLE_CHAT"
     ```

   - Following are the non-configurable macros in the application.
   
      - RSI_BLE_CHAR_SERV_UUID refers to the attribute type of the characteristics to be added in a service.

        ```c
        #define RSI_BLE_CHAR_SERV_UUID                         0x2803
        ```

      - RSI_BLE_CLIENT_CHAR_UUID refers to the attribute type of the client characteristics descriptor to be added in a service.

        ```c
        #define RSI_BLE_CLIENT_CHAR _UUID                     0x2902
        ```

      - RSI_BLE_ATT_PROPERTY_READ is used to set the READ property to an attribute value.

        ```c
        #define RSI_BLE_ATT_PROPERTY_READ                     0x02
        ```

      - RSI_BLE_ATT_PROPERTY_WRITE is used to set the WRITE property to an attribute value.

        ```c
        #define RSI_BLE_ATT_PROPERTY_WRITE                    0x08
        ```
     - RSI_BLE_ATT_PROPERTY_NOTIFY is used to set the NOTIFY property to an attribute value.

       ```c
       #define RSI_BLE_ATT_PROPERTY_NOTIFY                   0x10
       ```

2. Open the ble_config.h file and update/modify following macros:

   ```c
   #define RSI_BLE_PWR_INX                               30
   ```

   ```c
   #define RSI_BLE_PWR_SAVE_OPTIONS                      0
   ```

   ```c
   #define BLE_ADVERTISE_ONLY                            0
   ```

> **Note**: For recommended settings, please refer the [recommendations guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/).

## Build and Test the Application

Follow the below steps for the successful execution of the application.

#### SoC Mode
### Tickless Mode

In Tickless Mode, the device enters sleep based on the idle time set by the scheduler. The device can be awakened by these methods: SysRTC, a wireless signal, Button press-based (GPIO), and Alarm-based wakeup.

- **SysRTC (System Real-Time Clock)**: By default, the device uses SysRTC as the wakeup source. The device will enter sleep mode and then wake up when the SysRTC matches the idle time set by the scheduler.

- **Wireless Wakeup**: The device can also be awakened by a wireless signal. If this signal is triggered before the idle time set by the scheduler, the device will wake up in response to it.

- **Button Based Wakeup**:The device can also be awakened by a button signal.

- **Alarm Based Wakeup**:The device can also be awakened by setting the timeout to the appropriate duration in the osSemaphoreAcquire function.

- Once the project is created, click on the build icon (hammer) to build the project (or) right click on project and click on Build Project.

   ![build_project](resources/readme/build_example.png)

- After the build completes successfully, you will see a message in the console indicating the build was successful.

#### NCP Mode

   ![build_project](resources/readme/build_example.png)

- After the build completes successfully, you will see a message in the console indicating the build was successful.

### Loading the Application Image

1. Click on Tools and Simplicity Commander as shown below.

   ![](resources/readme/load_image1.png)

2. Load the firmware image

   - Select the board.
   - Browse the application image (.hex) and click on Flash button.

     ![](resources/readme/load_image2.png)
   
### Steps to verify the WLAN Station BLE Power Save Example

#### Steps to be followed to verify WLAN Station BLE Provisioning with Android **Simplicity Connect App**

1. Configure the Access point in OPEN/WPA-PSK/WPA2-PSK mode to connect the SiWx91x in STA mode.

2. In Windows PC2 (Remote PC) which is connected to AP, run the Openssl server by entering the following command:

   ```sh
      > Openssl.exe s_server -accept<SERVER_PORT> –cert <server_certificate_file_path> -key <server_key_file_path> -tls<tls_version>

      Example:
      > openssl.exe s_server –accept 5001 –cert server-cert.pem -key server-key.pem –tls1_2
   ```
  > **Note:** The client must set the SNI extension when connecting to an AWS server using TLS 1.3 version.

   ![](resources/readme/openssl_command.png)

3. Once the program runs, BLE starts advertising, and WLAN connects to the AP, establishing an SSL connection with the server running on Windows PC1.

   ![](resources/readme/wlan_connection1.png)

4. After WLAN obtains an IP address, the power save command is sent to the module.

   ![](resources/readme/power_save_log.png)

5. Open a Simplicity Connect App in the Smartphone and perform the scan.

6. The Siwx917 device advertises as the "WLAN_BLE_SIMPLE_CHAT" and can be configured using the "RSI_BLE_APP_DEVICE_NAME" macro and Initiate connection from the Simplicity Connect App.

   ![](resources/readme/ble_scan.png)

7. After a successful connection, the Simplicity Connect App displays the supported services of the Silicon Labs SiWx91x module.

8. Select the attribute service RSI_BLE_NEW_SERVICE_UUID (for example, 0xAABB) and enable notifications for the attribute UUID RSI_BLE_ATTRIBUTE_2_UUID (for example, 0x1BB1) to receive Wi-Fi STA data.

   ![](resources/readme/SI_Connect_notify1.png)

9. Send a message from the SSL server on Windows PC1 (for example, 'Hello from WLAN'). The SiWx91x module forwards this to the BLE device.

   ![](resources/readme/send_hello_from_ssl_log.png)

10. The user can observe the message notification on the attribute UUID RSI_BLE_ATTRIBUTE_2_UUID (for example, 0x1BB1) in the Simplicity Connect App.

    ![](resources/readme/SI_Connect_notify2.png)

    ![](resources/readme/SI_Connect_activity_log.png)

11. From the Simplicity Connect App, send a message (for example, 'Hello from BLE') using attribute UUID RSI_BLE_ATTRIBUTE_1_UUID (for example, 0x1AA1). The user can observe the message in the Openssl server.

    ![](resources/readme/SI_Connect_ble_message.png)

    ![](resources/readme/SSL_server_log.png)

12. Note the down power measurement by connecting the Module to the Energy Profiler.

    ![](resources/readme/output12.png)

13. The following are the serial prints:

    ![](resources/readme/serial_prints.png)

## Troubleshooting

If you encounter issues while running this example, check the following:

- Verify Wi-Fi credentials in `sl_net_default_values.h` and BLE task configuration in your application configuration files.
- If either protocol fails to start, review WLAN and BLE task priorities and stack sizes.
- In tickless mode, confirm wakeup sources are configured as described in [Tickless Mode](#tickless-mode).
- Use Energy Profiler to validate current consumption during associated power save.

## Resources

- [WiSeConnect Getting Started Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/)
- [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/#example-folder-structure)
- [WiSeConnect Recommended Settings Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/)

## Report Bugs and Get Support

You are always encouraged and welcome to report any issues you found to us via [Silicon Labs Community](https://www.silabs.com/community).
