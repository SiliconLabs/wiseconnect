# Wi-Fi - Concurrent HTTP Server Provisioning

## High-Level Overview

Demonstrates how to run Wi-Fi client and Access Point together with HTTP server provisioning using Wi-Fi.

## Table of Contents

- [Wi-Fi - Concurrent HTTP Server Provisioning](#wi-fi---concurrent-http-server-provisioning)
  - [High-Level Overview](#high-level-overview)
  - [Table of Contents](#table-of-contents)
  - [Purpose/Scope](#purposescope)
  - [Prerequisites/Setup Requirements](#prerequisitessetup-requirements)
    - [Hardware Requirements](#hardware-requirements)
    - [Software Requirements](#software-requirements)
    - [Setup Diagram](#setup-diagram)
  - [Getting Started](#getting-started)
  - [Setup from Empty Project](#setup-from-empty-project)
  - [Application Build Environment](#application-build-environment)
  - [Socket Configuration Macros](#socket-configuration-macros)
  - [Socket Type Macros](#socket-type-macros)
  - [Test the Application](#test-the-application)
  - [Application Output](#application-output)
  - [Troubleshooting](#troubleshooting)
  - [Resources](#resources)
  - [Report Bugs and Get Support](#report-bugs-and-get-support)

## Purpose/Scope

*This application demonstrates how to configure the SiWx91x in concurrent mode, i.e., in both Wi-Fi Station mode (STA instance) and Access Point mode (SoftAP instance) with HTTP Provisioning.*

In this example application, the SiWx91x is configured as Provisioning Access Point (SiWx91x Provisioning AP instance) which acts as an HTTP server (Provisioning HTTP server) to obtain the SSID, PSK, and SECURITY_TYPE of a third-party AP (where SiWx91x STA should be connected). A third-party station connects to the SiWx91x Provisioning AP and, using the webpage served by the Provisioning HTTP server, provides the third-party AP credentials (to which SiWx91x STA should be connected). After obtaining the third-party AP credentials, the Provisioning HTTP server and the SiWx91x Provisioning AP will shutdown.

Now, the SiWx91x will bring-up as Wi-Fi Station mode (SiWx91x STA instance) with the obtained third-party AP credentials and Access Point mode (SoftAP instance). The HTTP server is initialized again on SoftAP instance (SoftAP HTTP server).

The example uses **IPv4 and IPv6** for interface bring-up (DHCP/static as configured in `app.c`). For **throughput after concurrent mode is established**, the checked-in `start_wifi_throughput()` in **`wifi_app.c`** spawns **five** CMSIS-RTOS threads. Each thread runs **`send_data_to_udp_server`** as an **IPv4 UDP client** on the **STA** interface toward a remote host (default IPv4 **`192.168.0.156`**) on **UDP ports 5002–5006** (one port per thread). Socket pool settings in **`app.h`** (`TOTAL_SOCKETS`, `UDP_TX_ONLY_SOCKETS`, and related macros) are sized for that default pattern. Other variants (UDP server on SoftAP, TCP/TLS, fewer sockets) are left as **commented** code in `wifi_app.c` for you to enable and then retune `app.h` accordingly.

**Threading overview:** `app_init()` in **`app.c`** starts the Wi-Fi / HTTP state machine on a dedicated RTOS thread (`application_start`, attributes in `app.c`). Per-socket work uses **`create_newsocket_with_new_osthread()`** in **`wifi_app.c`**. **`LOG_PRINT`** in **`app.h`** uses **`printf_mutex`** so UART output from these threads does not interleave.

If SiWx91x STA disconnects from the third-party AP, then the SoftAP HTTP server and the SoftAP instance are shutdown and the SiWx91x STA tries to reconnect to the third-party AP for a maximum of five times. If SiWx91x STA is unable to connect to the third-party AP, then SiWx91x will deinitialize and start the application from the beginning (From the SoftAP being up as a Provisioning AP).

![Figure: State Machine Diagram SoC and NCP Mode for Concurrent HTTP Server Provisioning Example](resources/readme/state_machine_diagram.png)
## Prerequisites/Setup Requirements

### Hardware Requirements

- Windows PC
- Wireless Access Point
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
      - EFR32xG25 863-876 MHz +16 dBm Radio Board [FG25-RB4271A](https://www.silabs.com/development-tools/wireless/proprietary/fg25-rb4271a-efr32fg25-radio-board?tab=overview)
      - NCP Expansion Kit with NCP Radio Boards
        - [BRD4346A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4346a-wifi-6-bluetooth-le-soc-4mb-flash-radio-board?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
        - [BRD4357A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357a-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
        - [BRD4357C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357c-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
    - Kits
    	- EFR32xG24 Pro Kit +10 dBm [xG24-PK6009A](https://www.silabs.com/development-tools/wireless/efr32xg24-pro-kit-10-dbm?tab=overview)

    > **NOTE**: The Host MCU platform (EFR32MG21) and the SiWx91x interact with each other through the SPI interface.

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
| Wi-Fi - Host Concurrent HTTP Server Provisioning FreeRTOS (FG25) | `wifi_host_concurrent_http_server_provisioning_freertos_fg25.slcp` |
| Wi-Fi - Host Concurrent HTTP Server Provisioning FreeRTOS (SPI) | `wifi_host_concurrent_http_server_provisioning_freertos_spi.slcp` |
| Wi-Fi - SoC Concurrent HTTP Server Provisioning FreeRTOS | `wifi_soc_concurrent_http_server_provisioning_freertos.slcp` |
| Wi-Fi - SoC Concurrent HTTP Server Provisioning FreeRTOS (PSRAM) | `wifi_soc_concurrent_http_server_provisioning_freertos_psram.slcp` |


### Setup Diagram

![Figure: Setup Diagram SoC and NCP Mode for Concurrent HTTP Server Provisioning Example](resources/readme/concurrent_http_server_provisioning_soc_ncp.png)

## Getting Started

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- [Install Simplicity Studio](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-simplicity-studio)
- [Install WiSeConnect extension](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-the-wi-se-connect-extension)
- [Connect your device to the computer](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#connect-si-wx91x-to-computer)
- [Upgrade your connectivity firmware ](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#update-si-wx91x-connectivity-firmware)
- [Create a Studio project ](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#create-a-project)

> **Note:** The client must set the SNI extension when connecting to an AWS server using TLS 1.3 version.

## Setup from Empty Project

Use this section when building the application from a minimal/empty template so you can see which software components and configurations the feature needs. Creating the example from **Example Projects & Demos** installs these automatically.

The component and configuration list below is for the SoC project.

1. In Simplicity Studio, create a **SiWx91x Platform - Empty C FreeRTOS** project for your board (or another minimal Wi-Fi SoC empty template if available).
2. Open the project `.slcp` file, select the **Software Components** tab, and install the components below (search by label or component ID).
3. Apply the listed configurations and preprocessor defines.
4. Copy this example's application sources into the project (replace the empty-project sources):
   - `app.c`
   - `wifi_app.c`
   - `app.h`
5. Configure credentials and application parameters as described in [Application Build Environment](#application-build-environment).
6. Build, flash, and run.

### Core / RTOS

- **sl_main (System Init)** (`sl_main`)
- **Singly-Linked List** (`slist`)
- **FreeRTOS** (`freertos`)
- **FreeRTOS Heap 3** (`freertos_heap_3`)
- **Memory Manager** (`memory_manager`)
- **System Calls** (`syscalls`)
- **Default RAM Memory Configuration** (`si91x_memory_default_config`)

### Wi-Fi / networking

- **HTTP Server** (`sl_http_server`)
- **JSON Parser** (`json_parser`)
- **Wi-Fi** (`wifi`)
- **Offload Network Stack** (`sl_si91x_internal_stack`)
- **WiSeConnect Resources** (`wifi_resources`)
- **Network Manager** (`network_manager`)
- **Basic Network Configuration Manager** (`basic_network_config_manager`)
- **BSD Socket** (`bsd_socket`)
- **SiWx91x Asynchronous Socket** (`sl_si91x_asynchronous_socket`)
- **SiWx91x Wireless** (`sl_si91x_wireless`)

### Console / logging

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

### Preprocessor defines

In the `.slcp` **Defines**, add:

- `SLI_SI91X_ENABLE_IPV6`

### Feature-specific notes

- Start a Wi-Fi Client and Wi-Fi Access Point in IPv4 and IPv6 simultaneously through provisioning from HTTP Server

> **Tip**: Prefer creating the sample from Example Projects when you only need to run the demo. Use this empty-project path when integrating the feature into your own application.
## Application Build Environment

The application can be configured to suit your requirements and development environment. Read through the following sections and make any changes needed.

1. In the Project explorer pane, expand the **config** folder and open the **sl_net_default_values.h** file.
- **SiWx91x Provisioning AP instance related parameters**

	- DEFAULT_WIFI_AP_PROFILE_SSID refers to the SSID of the SiWx91x Provisioning AP that would be created.

  	```c
  	#define DEFAULT_WIFI_AP_PROFILE_SSID                   "MY_AP_SSID"
  	```

	- DEFAULT_WIFI_AP_CREDENTIAL refers to the secret key of the SiWx91x Provisioning AP that would be created.

  	```c
  	#define DEFAULT_WIFI_AP_CREDENTIAL                     "MY_AP_PASSPHRASE"
  	```

	-  HTTP_SERVER_PORT refers to the port number of the SiWx91x Provisioning AP's HTTP server that would be created.

  	```c
  	#define HTTP_SERVER_PORT 80
  	```
    
2. Configure the following parameters in **app.c** to test Concurrent HTTP Server Provisioning app as per requirements.

- **SiWx91x STA instance related parameters**

    - SiWx91x STA instance configurations are obtained from HTTP Server.

    - Retry refers to the number of retries SiWx917 has to perform if unable to connect.

    ```c
    uint8_t retry                   = 5;
    ```

    - Other SiWx91x STA instance configurations can be modified if required in the `wifi_client_profile_4` and `wifi_client_profile_6` configuration structures in app.c.

- **SiWx91x SoftAP instance related parameters**

	- WIFI_AP_PROFILE_SSID refers to the SSID of the SiWx91x softAP that would be created.

  	```c
  	#define WIFI_AP_PROFILE_SSID                   "MY_DUAL_AP_SSID"
  	```

	- WIFI_AP_CREDENTIAL refers to the secret key of the SiWx91x softAP that would be created.

  	```c
  	#define WIFI_AP_CREDENTIAL                     "MY_AP_PASSPHRASE"
    ```
  - Other SoftAP instance configurations can be modified if required in the `wifi_ap_profile_4` and `wifi_ap_profile_6` configuration structures.

3. **UDP throughput targets (default five parallel TX clients)** — edit **`wifi_app.c`**:

   - In **`start_wifi_throughput()`**, set the destination IPv4 address passed to **`create_newsocket_with_new_osthread()`** (default **`192.168.0.156`**) and, if you change the number of iterations in the `for` loop, update **`app.h`** so **`UDP_TX_ONLY_SOCKETS`**, **`TOTAL_UDP_SOCKETS`**, and **`TOTAL_SOCKETS`** still match the maximum concurrent UDP (and other) sockets you use.
   - Default ports are **5002–5006** (`5001 + i` for `i = 1 … 5`). Any change must stay consistent with the UDP servers you run on the PC side.

> Note:
>
> 1. In concurrent mode, STA and AP should be configured on the same channel. The STA instance shall first scan for the specified external AP, wherein the channel number of AP is fetched and passed as an argument during SoftAP creation.
> 2. Valid values for CHANNEL_NO are 1 to 14 in the 2.4 GHz band. The default region code is set to US.


> Note:
>
> 1. This application provides the facility to configure the Access Point’s IP Parameters. The IPv4 address for the Silicon Labs Access point is **192.168.10.10** and the IPv6 address for the Silicon Labs Access point is **2001:db8:0:1::121**.
> 2. In concurrent mode, the IP networks of Silicon Labs STA and Silicon Labs Access Point should both be different. Configure Wireless Access Point IP network (Ex: IPv4:- 192.168.0.1 and IPv6:- 2401:4290:1245:11ed::121) other than Silicon Labs Access point IP network.

#### Open **sl_wifi_device.h** file. You can also refer to `sl_wifi_default_concurrent_v6_configuration` and modify/create configurations as per your needs and requirements.
>
> Note: In `sl_wifi_default_concurrent_v6_configuration`, `oper_mode` must be `SL_SI91X_CONCURRENT_MODE` for this example.

## Socket Configuration Macros

Configure the sockets using the following macros in `app.h` file.

The following macros are used to configure the socket parameters in the application. These settings should be updated by calling the `sl_si91x_config_socket` API based on the specific requirements of the application, such as the number of TX, RX, and TCP/UDP sockets.

### Macros

- **`TOTAL_SOCKETS`**

  - Total number of sockets (combination of TOTAL_TCP_SOCKETS + TOTAL_UDP_SOCKETS).
  - **Maximum Limit:** The value of `TOTAL_SOCKETS` must be **less than or equal to 10**.
  - **Example:** `#define TOTAL_SOCKETS 6`

- **`TOTAL_TCP_SOCKETS`**
  - Total number of TCP sockets (combination of TCP_TX_ONLY_SOCKETS + TCP_RX_ONLY_SOCKETS + TCP_RX_HIGH_PERFORMANCE_SOCKETS).
  - **Example:** `#define TOTAL_TCP_SOCKETS 1`

- **`TOTAL_UDP_SOCKETS`**
  - Total number of UDP sockets (combination of UDP_TX_ONLY_SOCKETS + UDP_RX_ONLY_SOCKETS).
  - **Example:** `#define TOTAL_UDP_SOCKETS 5`

- **`TCP_TX_ONLY_SOCKETS`**
  - Number of TCP sockets used for TX-only communication.
  - **Example:** `#define TCP_TX_ONLY_SOCKETS 0`

- **`TCP_RX_ONLY_SOCKETS`**
  - Number of TCP sockets used for RX-only communication.
  - **Example:** `#define TCP_RX_ONLY_SOCKETS 0`

- **`UDP_TX_ONLY_SOCKETS`**
  - Number of UDP sockets used for TX-only communication.
  - **Example:** `#define UDP_TX_ONLY_SOCKETS 5`

- **`UDP_RX_ONLY_SOCKETS`**
  - Number of UDP sockets used for RX-only communication.
  - **Example:** `#define UDP_RX_ONLY_SOCKETS 0`

- **`TCP_RX_HIGH_PERFORMANCE_SOCKETS`**
  - Number of high-performance TCP RX sockets. These are configured to handle high data throughput requirements.
  - **Example:** `#define TCP_RX_HIGH_PERFORMANCE_SOCKETS 1`

- **`TCP_RX_WINDOW_SIZE_CAP`**
  - The maximum size of the TCP RX window, specified in KB. This determines the buffer size for receiving TCP data.
  - **Example:** `#define TCP_RX_WINDOW_SIZE_CAP 44`

- **`TCP_RX_WINDOW_DIV_FACTOR`**
  - The division factor for the TCP RX window size. This is used for adjusting the RX window size dynamically.
  - **Example:** `#define TCP_RX_WINDOW_DIV_FACTOR 44`

### Guidelines for Configuration

- **Update values based on usage:**
  - Customize these macros according to the number and type of sockets your application requires.
  - For example, adjust the values of `TCP_TX_ONLY_SOCKETS`, `TCP_RX_ONLY_SOCKETS`, etc., based on your TX and RX requirements for TCP/UDP communication.

- **Maximum sockets:**
  - The total number of sockets (`TOTAL_SOCKETS`) **must not exceed 10**.

- **High-performance sockets:**
  - Use `TCP_RX_HIGH_PERFORMANCE_SOCKETS` for scenarios that demand high throughput.

- **Window configuration:**
  - Configure `TCP_RX_WINDOW_SIZE_CAP` and `TCP_RX_WINDOW_DIV_FACTOR` to optimize RX performance.

- **Path for wifi_app.c in Simplicity Studio IDE:**

  - The `wifi_app.c` file will be located at **wifi_concurrent_http_server_provisioning_freertos**.

## Socket Type Macros

Configure the following parameters in `wifi_app.c` file.

The following macros are used to define the type of sockets in the application:

### Macros

- **`NONE` (Value: `0`)**
  - Indicates that the socket does not require synchronization or asynchronous handling.
  - **Usage:** This is recommended for **TX sockets** as they do not require sync or async functionality.

- **`ASYNC_SOCKET` (Value: `1`)**
  - Represents an asynchronous socket type.
  - **Usage:** This macro is used for **RX sockets** when the user specifies asynchronous behavior.

- **`SYNC_SOCKET` (Value: `2`)**
  - Represents a synchronous socket type.
  - **Usage:** This macro is used for **RX sockets** when the user specifies synchronous behavior.

### Guidelines for Socket Usage

- **TX Sockets:**  
  Always use the `NONE` macro for TX sockets as synchronization is not required.
  
- **RX Sockets:**  
  Depending on the user requirement, use either `ASYNC_SOCKET` or `SYNC_SOCKET`:
  - Use `ASYNC_SOCKET` for non-blocking operations where data is received asynchronously.
  - Use `SYNC_SOCKET` for blocking operations where data is received synchronously.

### create_newsocket_with_new_osthread API

#### Description

This API creates a new socket and spawns an associated OS thread to handle the specified socket operations. It dynamically allocates memory for socket information, initializes thread attributes, and assigns the given socket handler function to the created thread. The thread runs independently to execute the specified socket operations, enabling concurrent multi-socket communication in the application.

#### Function Prototype

```c
osThreadId_t create_newsocket_with_new_osthread(socket_handler sock_handler,
                                                uint32_t Portnumber,
                                                char *ip_address,
                                                char *thread_name,
                                                uint8_t thread_priority,
                                                uint32_t thread_size,
                                                uint8_t flag);
```

#### Parameters

| **Parameter**       | **Type**             | **Description**                                                                                             |
|---------------------|----------------------|-------------------------------------------------------------------------------------------------------------|
| `sock_handler`      | `socket_handler`    | A callback function pointer for handling the socket operations (for example, sending or receiving data).           |
| `Portnumber`        | `uint32_t`          | The port number on which the socket will operate.                                                          |
| `ip_address`        | `char *`            | The IP address for the socket connection (use `NULL` for server-side sockets that do not require an address).|
| `thread_name`       | `char *`            | The name of the OS thread that will be created for this socket.                                            |
| `thread_priority`   | `uint8_t`           | The priority of the OS thread (for example, `osPriorityLow`).                                                     |
| `thread_size`       | `uint32_t`          | The stack size of the OS thread in bytes (for example, `1024 * 4`).                                               |
| `flag`              | `uint8_t`           | The socket type or behavior flag (for example, `SYNC_SOCKET` for synchronized operations or `ASYNC_SOCKET` for asynchronous). |

#### **Return Value**  

| **Type**        | **Description**                                                                                 |
|------------------|-------------------------------------------------------------------------------------------------|
| `osThreadId_t`   | Returns the ID of the newly created OS thread. On failure, it may return a NULL or error code. |

### Example: Multiple Sockets Over Multiple Threads

Below is an example demonstrating the creation of multiple sockets, each with its own thread, for various TCP/UDP/TLS operations:

#### **Example Usage of `create_newsocket_with_new_osthread` API**

The following examples demonstrate how to create multiple sockets, each handled by a dedicated thread, for various TCP, UDP and TLS operations.

##### **Creating a TCP Transmitter Socket**

Creates a socket to send data to a TCP server running on `192.168.0.156` at port `5001`.  

```c
create_newsocket_with_new_osthread(send_data_to_tcp_server,
                                   5001,
                                   "192.168.0.156", // Server IP
                                   "TCP_TX",        // Thread name
                                   osPriorityLow,   // Thread priority
                                   (1024 * 4),      // Thread stack size
                                   NONE);           // NONE
```

##### **Creating a TCP Receiver Socket**

Creates a socket to receive data from a TCP client on port `5004`.  

```c
create_newsocket_with_new_osthread(receive_data_from_tcp_client,
                                   5004,
                                   NULL,            // NULL for server-side
                                   "TCP_RX",        // Thread name
                                   osPriorityLow,   // Thread priority
                                   (1024 * 4),      // Thread stack size
                                   SYNC_SOCKET);    // Synchronous socket
```

##### **Creating Another TCP Receiver Socket**

Creates another TCP client socket to receiver data from a remote TCP server connection at port `5005` with the server IP `192.168.8.31`.  

```c
create_newsocket_with_new_osthread(receive_data_from_tcp_server,
                                   5005,
                                   "192.168.8.31",  // Server IP
                                   "TCP_RX1",       // Thread name
                                   osPriorityLow,   // Thread priority
                                   (1024 * 4),      // Thread stack size
                                   SYNC_SOCKET);    // Synchronous socket
```

##### Creating UDP Sockets

- **UDP Transmitter Socket**: Sends data to a UDP server at port `5002` with IP `192.168.0.156`.

  ```c
  create_newsocket_with_new_osthread(send_data_to_udp_server,
                                    5002,
                                    "192.168.0.156", // Server IP
                                    "UDP_TX",        // Thread name
                                    osPriorityLow,   // Thread priority
                                    (1024 * 4),      // Thread stack size
                                    NONE);           // NONE
  ```

- **UDP Receiver Socket**: Receives data from a UDP client at port `5004`.

  ```c
  create_newsocket_with_new_osthread(receive_data_from_udp_client,
                                    5004,
                                    NULL,            // NULL for server-side
                                    "UDP_RX",        // Thread name
                                    osPriorityLow,   // Thread priority
                                    (1024 * 4),      // Thread stack size
                                    SYNC_SOCKET);    // Synchronous socket
  ```

##### **Creating a TLS Transmitter Socket**

Creates a socket to send encrypted data to a TLS server running on `192.168.0.156` at port `5010`.  

```c
create_newsocket_with_new_osthread(send_data_to_tls_server,
                                   5010,
                                   "192.168.0.156", // Server IP
                                   "TLS_TX",        // Thread name
                                   osPriorityLow,   // Thread priority
                                   (1024 * 4),      // Thread stack size
                                   NONE);           // NONE 
```

##### Creating a TLS Receiver Socket

Creates a socket to receive encrypted data from a TLS server running on `192.168.0.156` at port `5011`.  

```c
create_newsocket_with_new_osthread(receive_data_from_tls_server,
                                   5011,
                                   "192.168.0.156", // Server IP
                                   "TLS_RX",        // Thread name
                                   osPriorityLow,   // Thread priority
                                   (1024 * 4),      // Thread stack size
                                   SYNC_SOCKET);    // Synchronous socket
```

- Throughput test options (in **`wifi_app.c`**; values below match the **checked-in** project)

    ```c
      #define BYTES_TO_SEND     (1 << 30)     // TX cap per thread (~1024 MiB), UDP TX path
      #define BYTES_TO_RECEIVE  (1 << 30)     // Used by RX / async callback paths when enabled
      #define TEST_TIMEOUT      30000         // Throughput test timeout in ms
    ```

- Change the `PLL_MODE` to `1` in the `sl_si91x_protocol_types.h` file.

  **File path in Simplicity Studio IDE:**

  - In the Project Explorer pane, navigate to **wiseconnect3_sdk_xxx/components/device/silabs/si91x/wireless/inc** and open the **sl_si91x_protocol_types.h** file.

  ```c
  #define PLL_MODE      1
  ```

> **Note**: For recommended settings, please refer the [recommendations guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/).

## Test the Application

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- Build the application.
- Flash, run, and debug the application.

**Step 1** : Upon successful execution, the SiWx91x will act as Provisioning Access Point (SiWx91x Provisioning AP).

**Step 2** : The application will initialize an HTTP server in SiWx91x Provisioning AP mode (Provisioning HTTP server) and add default request handlers for the "/login" and "/connect" URIs.

![HTTP Webpage](resources/readme/HTTP_webpage.png)

**Step 3** : Once the Provisioning HTTP server is started, connect a third-party station to the SiWx91x Provisioning AP. Open a web browser on the third-party station and navigate to the IP address of the SiWx91x with the URI set to /login. The default IP address is 192.168.10.10, so you can access it using 192.168.10.10/login.

**Step 4** : On the webpage, enter the correct SSID, Password, and Security Type of the third-party AP credentials, then click on Connect.

**Step 5** : The credentials from the webpage will be retrieved through a "/connect" POST request. Provisioning HTTP server and the SiWx91x Provisioning AP will be shutdown.

**Step 6** : The SiWx91x STA will then connect to the third-party AP specified on the webpage in client mode and SiWx91x SoftAP will start advertising.

**Step 7** : HTTP server is initialized again on SoftAP instance (SoftAP HTTP server).

**Step 8** : IPv4 **UDP TX** runs on the **SiWx91x STA** (not on the SoftAP data path in the default project). On a host **reachable from the STA** through the third-party AP (by default the firmware targets **`192.168.0.156`**), start **five** UDP servers on **ports 5002, 5003, 5004, 5005, and 5006**, or change the IP and port loop in **`start_wifi_throughput()`** in **`wifi_app.c`** to match your LAN. The firmware then starts **five** RTOS threads, each sending UDP from the STA toward that host.

**Step 9** : To trigger rejoin failure on SiWx91x STA, change the SSID, PSK, or CH_NO of the third-party AP by opening its Admin/login page. Once rejoin is triggered, SiWx91x will shutdown the SoftAP HTTP server and SiWx91x SoftAP. SiWx917 STA then tries to reconnect to the same third-party AP. If unable to reconnect, SiWx917 deinits and goes to Step 1.

>
> Note:
>
> When data transfer occurs, communication happens between the client-side and the server-side. Start the **PC UDP listeners** (or iPerf servers) **before** or as soon as concurrent mode is up, because the device threads begin sending shortly after entering the data-transfer state.

The following subsection describes UDP iPerf usage for the default throughput path. TCP and TLS throughput patterns exist as commented examples in **`wifi_app.c`** if you enable them and adjust socket counts in **`app.h`**.

### UDP Tx on IPv4 (default: five STA clients)

The SiWx91x STA acts as **five** simultaneous **UDP clients** to the configured server IP, **one UDP server port per thread** (**5002–5006** with the stock `for` loop in **`start_wifi_throughput()`** in **`wifi_app.c`**).

On the PC (Windows example), start **five** iPerf UDP servers—one per port—or use another tool that listens on those UDP ports:

> `C:\> iperf.exe -s -u -p 5002 -i 1`  
> `C:\> iperf.exe -s -u -p 5003 -i 1`  
> `C:\> iperf.exe -s -u -p 5004 -i 1`  
> `C:\> iperf.exe -s -u -p 5005 -i 1`  
> `C:\> iperf.exe -s -u -p 5006 -i 1`

Use the **same** IP address in **`wifi_app.c`** as the PC’s address on the third-party AP subnet. Generic form:

> `C:\> iperf.exe -s -u -p <SERVER_PORT> -i 1`

## Application Output

   ![Application prints](resources/readme/application_console_output_soc_ncp_1.png)

   ![Application prints](resources/readme/application_console_output_soc_ncp_2.png)
   
   ![Application prints](resources/readme/application_console_output_soc_ncp_3.png)

## Troubleshooting

If you encounter issues while running the Concurrent HTTP Server Provisioning example, check the following:

- Connect to the SiWx91x provisioning AP and complete the HTTP provisioning webpage before you expect STA and SoftAP concurrent mode to start.
- Verify that the third-party AP credentials entered on the provisioning page are correct. The provisioning AP and HTTP server shut down after credentials are received.
- If the STA disconnects, the application retries up to five times before it restarts from the provisioning AP state. Review console logs against the state machine diagram in [Purpose/Scope](#purposescope).
- For UDP throughput testing, start iPerf UDP servers on ports 5002–5006 on the PC before the DUT connects, and match the server IP in `wifi_app.c` to the PC address on the third-party AP subnet.
- Ensure that socket pool macros in `app.h` (`TOTAL_SOCKETS`, `UDP_TX_ONLY_SOCKETS`, etc.) match the enabled throughput code in `wifi_app.c`.
- If you enable commented TCP/TLS or SoftAP server variants in `wifi_app.c`, retune the `app.h` socket configuration accordingly.
- For NCP mode, verify that the host interface matches the project variant.

## Resources

- [WiSeConnect Getting Started Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/)
- [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/#example-folder-structure)
- [WiSeConnect Recommended Settings Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/)
- [iPerf 2.0.8 Download](https://sourceforge.net/projects/iperf2/files/iperf-2.0.8-win.zip/download)

## Report Bugs and Get Support

You are always encouraged and welcome to report any issues you found to us via [Silicon Labs Community](https://www.silabs.com/community).
