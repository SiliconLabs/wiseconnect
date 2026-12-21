# SiWx917 Software Reference

## Introduction

This reference manual provides detailed information about the software architecture, features, and functionalities of the SiWx917™, the first chip in the SiWx91x™ chipset family. This manual is designed to assist developers in leveraging the full potential of the SiWx917 for their applications.

The SiWx917 system-on-chip (SoC) has two processing cores:
- **Network Wireless Processor (NWP)**: Handles network and wireless communication tasks.
- **ARM Cortex M4 Application Processor (MCU)**: Manages user applications and provides high-performance computing capabilities.

The SiWx917 operates with two flash memory options: common flash or dual flash. In the common flash configuration, both the MCU and the NWP share the same flash memory, while in the dual flash configuration, each processor has its own dedicated flash memory. Additionally, a shared SRAM is accessible by both processors, allowing for efficient data exchange.

The NWP includes support for in-built network and wireless protocol stacks, which applications running on the MCU can access via pre-defined APIs provided by the WiSeConnect™ SDK. Both the processors are connected over an AHB interface. The MCU and NWP rely on firmware-based state machines to manage and coordinate their individual and joint functionalities. These state machines control the operational flow within each processor, ensuring that each one transitions through specific states required for seamless processing and reliable performance

MCU applications can be developed, compiled, and run on the SiWx917 using the WiSeConnect SDK extension (or **WiSeConnect** extension) on Simplicity Studio. The NWP firmware is available as a pre-built binary with the WiSeConnect SDK package. See the [Getting Started](http://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) documentation for more details.

>**Note:** RTOS support is available at Application and Service level. Applications developers must use the correct RTOS primitives when accessing MCU peripherals from multiple SW threads. When using RTOS, developers need to configure interrupt priorities for all MCU interrupts being used in the application.

### Key Features

The SiWx91x is the industry's first wireless microcontroller unit (MCU) family with a comprehensive multiprotocol wireless subsystem. It has an integrated ultra-low-power microcontroller, a built-in wireless subsystem, advanced security, high-performance mixed-signal peripherals, and integrated power management.

Key features of the SiWx917 include:

- Dual processing cores: Network wireless processor (NWP) and ARM Cortex M4 application processor (MCU)
- Support for multiple flash memory configurations: separate flash for MCU and NWP or shared flash memory
- Shared SRAM for both processors
- In-built network and wireless stacks accessible via pre-defined APIs in the WiSeConnect™ SDK
- Advanced security features
- High-performance mixed-signal peripherals
- Integrated power management

These features make the SiWx917 a versatile and powerful solution for a wide range of applications, providing developers with the tools they need for efficient and effective development.

## System Processor

The SiWx917 family include ARM® Cortex®-M4 processor for user application. The Cortex-M4 processor is a high performance 32-bit processor designed for the micro-controller market. It offers significant benefits to developers, including:

- Outstanding processing performance combined with fast interrupt handling
- Enhanced system debug with extensive break-point and trace capabilities
- Efficient processor core, system and memories
- Ultra-low power consumption with integrated sleep modes

## Software Architecture

This section provides an overview of the software components of the SiWx917. The firmware architecture is divided into two main parts: the MCU application and the NWP (Network wireless Processor) wireless firmware. The MCU application uses the [WiSeConnect SDK](http://github.com/SiliconLabs/wiseconnect) which includes source code in C and example applications with cloud SDKs, sensor-hub, MCU peripherals, Wi-Fi, BLE, and low-level MCU drivers.

The following diagram illustrates the software architecture of the SiWx917:

![Software Architecture Diagram](./resources/Si917.png)

### SiWx91x MCU

The SiWx917 features an ARM Cortex M4 application processor (MCU) that operates at high performance, reaching speeds up to 180 MHz.

This processor is equipped with a variety of core peripherals, including systick timer, FPU, NVIC, etc.

The WiSeConnect SDK offers CMSIS-supported drivers for several peripherals, while others are managed by non-CMSIS drivers. The following diagram highlights the different peripheral blocks, indicating both CMSIS and non-CMSIS peripherals, as well as the ultra-low-power (ULP) peripherals.

For more details on MCU Peripherals, see the [SiWx917 Reference Manual](https://www.silabs.com/documents/public/reference-manuals/siw917x-family-rm.pdf)

![SiWx917 MCU Architecture](./resources/SiWx917_mcu_architecture.png)

- When using low-power features in high-power mode with DMA enabled, it is recommended to use the ULP Memory block for buffer storage. For more details on buffer allocation, refer to the example applications: ULP_I2S, ULP_UDMA, ULP_SSI, and ULP_UART.

### Application Flow

The following diagram demonstrates the flow of code in an SiWx917 MCU application code created using the WiSeConnect SDK.

Code blocks in green represent SiWx91x MCU APIs and code blocks in orange represent Wireless APIs. For further details, see the [WiSeConnect API Reference Guide](http://docs.silabs.com/wiseconnect/latest/wiseconnect-api-reference-guide-summary/).

![Application Flow](./resources/application_flow.png)

## Memory Architecture

The SiWx917 SoC contains the following memory components:
  
  **On-chip SRAM**
  The SoC features on-chip Static Random Access Memory (SRAM) available in configurations of 192 KB, 256 KB, or 320 KB. This SRAM is crucial for storing critical data and variables during program execution, including stack and heap areas.

  **Ultra-Low Power (ULP) Memory**
  ULP memory is of size 8 KB. This can be accessed in PS4/PS3/PS2/PS1 states. This is mainly used for sensor data collection from ULP peripherals. In PS2 state, processor will be accessing this memory directly without going through ICM and AHB2AHB bridge. This will reduce the cycles required to access this memory
  
  **Read-Only Memory (ROM)**
  The SoC includes 64 KB of non-volatile M4 ROM, which stores essential firmware and system-level software that do not change during normal operations. This memory holds bootloaders and critical code required for the SoC’s startup processes.
  
  **Quad SPI Flash Memory**
  The Quad SPI flash memory, with a capacity of up to 8 MB depending on the package configuration, improves data transfer rates using the Quad Serial Peripheral Interface (Quad SPI). This non-volatile memory is suitable for storing large applications, firmware images, and data logs, and can be rewritten as needed
  
  **Quad SPI PSRAM**
  PSRAM (Pseudo Static RAM) in the SiWx917 supports capacities of up to 8 MB, depending on the package configuration. By utilizing Quad SPI, it enables high-speed access, making it ideal for temporary storage of data or buffers in applications that require rapid data handling.

  **e-Fuse**
  The SiWx917 features 32 bytes of M4 eFuse and it is available for cusmoer applications. These e-fuses enable secure and permanent storage of important configuration settings, such as unique device identifiers and security keys. Once programmed, e-fuses remain unchanged, ensuring that critical settings are preserved.

For detailed information on the memory components, see [SiWx917 SoC Memory Map Application Note](https://www.silabs.com/documents/public/application-notes/an1416-siwx917-soc-memory-map.pdf)

#### PSRAM

The PSRAM on the SiWx917 provides additional RAM space to the MCU application beyond the SRAM. It is available in either stacked or external configurations, depending on the package. The stacked version offers enhanced security for application execution and data storage. The MCU application can use the PSRAM for additional RAM space beyond the SRAM.

The SiWx917 provides the PSRAM in a ready-to-use state upon boot up. During boot up, the bootloader:

- Initializes the PSRAM die according to the chip and PSRAM configurations in the master boot record (MBR).
- Makes the PSRAM available as in-system memory. 

The application may use the PSRAM for different memory segments like .data, .bss, .stack, .heap, .text, or user defined segments. Different PSRAM components are available in the Simplicity Studio application project depending on the memory segments required. See the components starting from Segments in PSRAM in the [Peripherals](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-migr-sdk-changes/application-components#peripherals) section of the **Application Components** documentation page.

PSRAM can be used for runtime data storage and executing MCU applications. It uses the instruction cache (I-cache) to improve instruction memory access performance. The PSRAM D-cache path is disabled to prevent incorrect data during specific back-to-back accesses. For more information, see [DCACHE_E301 Errata](https://www.silabs.com/documents/public/errata/siwg917-soc-ic-errata.pdf).

There is a provision to modify the PSRAM configuration settings in addition to boot up and default settings with the help of driver APIs which are part of the WiSeConnect SDK. These additional configurations include interface mode, read/write type, clock, pinset, and others. The WiSeConnect SDK offers various [examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/) to demonstrate the use of PSRAM memory and driver APIs.

The PSRAM interface comes with security features which allow the user to protect the data stored in the PSRAM.  It is possible to configure up to four secure segments within the PSRAM by specifying each segment's start address and length in the MBR. Each secure segment represents a designated memory area where data protection is applied, allowing users to choose specific areas of memory that require enhanced security. This segmentation flexibility lets users secure only the data that needs protection.

An inline AES engine within the Quad SPI controller encrypts and decrypts data on the fly for these secure segments, supporting CTR mode with a key size of either 128 or 256 bits. The security configurations for these secure segments are locked in place at system boot-up; they can only be written once and cannot be modified afterward, providing write protection for the security settings.

The WiSeConnect SDK provides a power save mechanism for the PSRAM which effectively utilizes the hardware power handles and sleep features of the PSRAM die across sleep and wakeup to minimize power consumption.

**Supported PSRAM Variants**


On the SiWx917 platform, the PSRAM is available mainly in two variants Stacked and External.

- Stacked PSRAM: The PSRAM is integrated within IC module and by default interfaced on GPIO 0-5 Pinset.
  There are two variants of stacked PSRAM being mounted in relation to OPNs:
  - APS6404L_SQRH variant of PSRAM, with a capacity of 8 MB and supporting Half Sleep Functionality.
  - APS1604M_SQR variant of PSRAM, with a capacity of 2 MB and lacking support for Half Sleep Functionality.
- External PSRAM: The PSRAM is interfaced externally.
  - APS6404L_SQH variant of PSRAM, with a capacity of 8 MB and supporting Half Sleep Functionality.

 |  Board       |       OPN         | PSRAM Variant | Flash Variant  |
 ---------------|-------------------|---------------|----------------|
 |  BRD4342A / BRD4340A  |  SIWG917M111MGTBA   | APS6404L_SQH | Macronix(MX25R6435F) |  
 |      |  SIWG917M141XGTBA  | APS6404L_SQRH |Macronix (MX25R6435F) |
 |    |  SIWG917M121XGTBA  | APS1604M_SQR  | Macronix (MX25R6435F)  |
 |     |   SIWG917Y121MGNBA  | APS1604M_SQR  | Giga Device (GD25WQ64ENIG)| 

For more information on the memory architecture and hardware interfaces of PSRAM, see the **SiWx917 Memory Architecture** and **SiWx917 SPI Flash/PSRAM Controller** sections of the [SiWx917 Reference Manual](https://www.silabs.com/documents/public/reference-manuals/siw917x-family-rm.pdf)

> **Note:** Currently, the radio boards map the CSN0 to drive the PSRAM die and thus enable CSN0 address space 0x0A00_0000-0x0AFF_FFFF.

#### Recommendations

- **Cache Coherency:** This is especially crucial when a buffer placed in PSRAM is accessed by both the NWP and M4 cores for bidirectional transactions. While the M4 core accesses PSRAM through cache, the Master (NWP core and DMA) interacts with PSRAM directly. Therefore, if PSRAM is used as a shared buffer, it's essential to move such buffers to SRAM.
- Only the Text and Data segments are recommended for installation in Wireless Applications from PSRAM.
- **BSS, Heap and Stack Region:** In PSRAM-enabled demos, moving of text and data segments to PSRAM is supported. However, the BSS, Heap, and Stack regions should remain in SRAM. For SDK applications, the BSS, Heap, and Stack regions are not configured to PSRAM.
- **PSRAM Code Classifier Usage:** The PSRAM Code Classifier can be used to optimize memory allocation by selectively moving specific elements between SRAM and PSRAM. This is particularly useful in scenarios where performance improvements or memory usage optimizations are required. By classifying code, initialized data, or uninitialized data, developers can ensure efficient memory utilization and enhance application performance. For usage details, refer to the PSRAM Code Classifier Demo Application.
  > **Note:** PSRAM code classifier support does not extend to **static** variables.  

#### Flash and PSRAM Combinations

This section describes the package combinations of flash and PSRAM provided by the SiWx917. Users can select the appropriate combination based on their application requirements.

The available PSRAM options depend on the flash configuration of the SiWx917 package:

- In the common flash configuration, both the NWP and MCU will use the same flash memory which is either stacked or external.
- In the dual flash configuration, the NWP uses stacked flash and MCU uses external flash.

The following table shows the possible combinations and the available options to add on PSRAM:

| **Modes**    | **Common flash**    | **External**     |   **PSRAM (Stacked)** |  **PSRAM (External)** |
| -------------|----------------|------------------|--------------------- |-------------------------|
| Common Flash | Yes [0:5]      |      Yes[46-51]/[52-57]   |   No            |       Yes[46-51]/[52-57]     |
|              | Yes [46:51]    |      Yes[52-57]           |  Yes[0-5]       |       Yes[52-57]    |
| Dual Flash   | Yes [0:5]      |      Yes [46-51]/[52-57]  |         No      |       No             |
|              | Yes [46:51]    |      Yes [52:57]          |         No      |       Yes [52:57]    |

**Note:** The above flash configurations may vary based on the IC/OPN. Users should select the appropriate configuration according to their specific IC/OPN. Please refer to the [SiWx917 SoC Memory Map Application Note](https://www.silabs.com/documents/public/application-notes/an1416-siwx917-soc-memory-map.pdf) for memory configuration details. See the **OPN** section in the datasheet for more information.

#### SiWx91x FreeRTOS Heap Combinations

This section describes the supported heap combinations for SiWx91x FreeRTOS projects in Simplicity Studio. Each supported combination is designed so that FreeRTOS, the C library (`malloc`/`free`), and Silicon Labs allocation APIs share **one unified heap** under a **single heap owner**. Do **not** mix FreeRTOS Heap 4 components with FreeRTOS Heap 3 and the Native Memory Manager.

##### Unified Heap and Single Heap Owner

On SiWx91x, applications can accidentally end up with two heaps (for example FreeRTOS `ucHeap` and a separate libc heap). The combinations below avoid that by naming one owner and routing all common allocators through that owner.

| Mode | Single heap owner | Unified heap model |
| --- | --- | --- |
| 1) Heap 3 + Native Memory Manager (recommended) | **Native Memory Manager** (linker heap) | FreeRTOS Heap 3 calls C `malloc`; Native Memory Manager owns the linker heap and retargets libc. App, FreeRTOS, and `sl_malloc` share one Native MM–owned heap |
| 2) Heap 3 + Native Memory Manager + PSRAM fallback | **Native Memory Manager** (SRAM heap, then PSRAM spill) | Same single owner as mode 1; Native Memory Manager keeps the fast internal SRAM heap and adds a separate PSRAM fallback heap in its allocation chain |
| 3) Heap 4 + Unified Heap Redirect (legacy / default) | **FreeRTOS Heap 4** (`ucHeap` / `configTOTAL_HEAP_SIZE`) | Libc `malloc`/`free` wrap to `pvPortMalloc`/`vPortFree` so app, libraries, and FreeRTOS share one FreeRTOS-owned heap. Optional malloc wrap; Unified Heap Redirect raises the default `configTOTAL_HEAP_SIZE` from 51200 to 81920 |

Without Unified Heap Redirect in the Heap 4 path, FreeRTOS and libc can use **two separate heaps**. That split-ownership configuration is not recommended.

For Native Memory Manager API details, see the [Memory Manager API documentation](https://docs.silabs.com/gecko-platform/latest/platform-service/memory-manager).
Reference example: `examples/si91x_soc/service/siwx91x_platform_memory_manager_heap3_freertos` (`freertos` + `freertos_heap_3` + `memory_manager`)

##### Heap 3 + Native Memory Manager — Native Memory Manager As Single Heap Owner (Recommended)

In this combination, the **Native Memory Manager owns the linker heap**. FreeRTOS Heap 3 does not keep a separate FreeRTOS heap; `pvPortMalloc` calls C `malloc`, which Native Memory Manager provides. Application, FreeRTOS, libc, and `sl_malloc` share one unified heap.

**Allocation path (unified):** FreeRTOS `pvPortMalloc` / libc `malloc` / `sl_malloc` → Native Memory Manager → linker heap

**SLCP — keep / use**

```yaml
component:
  - id: freertos_heap_3
  - id: memory_manager
```

**SLCP — remove if present**

```yaml
# - id: freertos_heap_4
# - id: sl_si91x_freertos_heap_4_redirect
# - id: sl_si91x_memory_manager            # Heap Statistics — Heap 4 path only
```

**Simplicity Studio steps**

1. Uninstall **FreeRTOS Heap 4**.
2. Uninstall **SiWx91x FreeRTOS Unified Heap Redirect**.
3. Uninstall **SiWx91x FreeRTOS Heap Statistics** if present.
4. Install **FreeRTOS Heap 3**.
5. Install **Memory Manager** (`memory_manager`). Region, pool, and retention components are pulled in automatically.
6. Regenerate the project and rebuild.

| Component ID | Studio display name | Mandatory? | Description |
| --- | --- | --- | --- |
| `freertos_heap_3` | FreeRTOS Heap 3 | Yes | FreeRTOS `pvPortMalloc` calls C `malloc`; this component requires Native Memory Manager as the single heap owner |
| `memory_manager` | Memory Manager | Yes (often auto-added with Heap 3) | Single heap owner: native allocator owns the linker heap and retargets libc `malloc`. Pulls region, pool, and retention automatically |

**Notes**

- Do **not** install **SiWx91x FreeRTOS Unified Heap Redirect**. That component makes FreeRTOS the heap owner and conflicts with Native Memory Manager malloc wraps.
- Do **not** install **SiWx91x FreeRTOS Heap Statistics**. It requires Memory Manager Redirect, which conflicts with Native Memory Manager on SiWx91x. Use Native Memory Manager heap statistics instead.
- Reference example: `examples/si91x_soc/service/siwx91x_platform_memory_manager_heap3_freertos` (`freertos` + `freertos_heap_3` + `memory_manager`).

##### Heap 3 + Native Memory Manager + PSRAM Fallback — Same Single Owner, SRAM Then PSRAM

This configuration keeps **Native Memory Manager as the single heap owner** and extends its allocation chain with a PSRAM fallback heap. Allocations use internal SRAM first, then spill to PSRAM when the internal heap is exhausted. FreeRTOS, libc, and `sl_malloc` still share one unified ownership model.

**Allocation path (unified owner, two regions):** allocators → Native Memory Manager → SRAM heap → (if full) PSRAM fallback heap

**SLCP — add / change to**

```yaml
component:
  - id: freertos_heap_3
  - id: memory_manager
  - id: sl_si91x_memory_manager_psram      # required for SRAM→PSRAM spill
    from: wiseconnect3_sdk
```

**SLCP — remove if present**

```yaml
# - id: freertos_heap_4
# - id: sl_si91x_freertos_heap_4_redirect
# - id: sl_si91x_memory_manager
#    from: wiseconnect3_sdk
```

**Simplicity Studio steps**

1. Uninstall **FreeRTOS Heap 4**, **SiWx91x FreeRTOS Unified Heap Redirect**, **SiWx91x FreeRTOS Heap Statistics**, and **Heap Segment in PSRAM** if present.
2. Install **FreeRTOS Heap 3**.
3. Install **Memory Manager**.
4. Install **Memory Manager PSRAM Heap (SiWx917)** for the PSRAM fallback heap.
5. Regenerate the project and rebuild.

| Component ID | Studio display name | Mandatory? | Description |
| --- | --- | --- | --- |
| `freertos_heap_3` | FreeRTOS Heap 3 | Yes | FreeRTOS routes to C `malloc` under Native Memory Manager ownership |
| `memory_manager` | Memory Manager | Yes (often auto-added with Heap 3) | Single heap owner (native allocator) |
| `sl_si91x_memory_manager_psram` | Memory Manager PSRAM Heap (SiWx917) | Yes for PSRAM spill | Adds a PSRAM fallback region after the internal SRAM heap is full; does not change the single owner |

**Notes**

- `sl_si91x_memory_manager_psram` keeps the fast internal SRAM general-purpose heap and adds a separate PSRAM fallback heap. It is not the same as moving the single linker heap into PSRAM.
- Do not combine this path with `heap_segment_in_psram`.
- This aligns with the recommendation that the primary BSS, heap, and stack regions remain in SRAM while still allowing overflow allocations into PSRAM.

##### Heap 4 — FreeRTOS As Single Heap Owner (Legacy, Unified Heap Via Redirect)

Use this path for existing or legacy applications that still use FreeRTOS Heap 4. In this combination, **FreeRTOS Heap 4 owns the heap**. Install **SiWx91x FreeRTOS Unified Heap Redirect** so C library allocations join the same FreeRTOS heap.

**Allocation path (unified):** `malloc` / `sl_memory_*` (stats) → FreeRTOS `pvPortMalloc` → `ucHeap`

**SLCP — keep / use**

```yaml
component:
  - id: freertos_heap_4
  - id: sl_si91x_freertos_heap_4_redirect   # required for unified / single-heap ownership
  - id: sl_si91x_memory_manager             # optional — heap statistics only
```

**SLCP — remove if present**

```yaml
# - id: freertos_heap_3
# - id: memory_manager                    # Native Memory Manager — do not use with the Heap 4 statistics path
```

**Simplicity Studio steps**

1. Install **FreeRTOS Heap 4**.
2. Install **SiWx91x FreeRTOS Unified Heap Redirect** (`sl_si91x_freertos_heap_4_redirect`) if it is not added automatically.
3. Optional: Install **SiWx91x FreeRTOS Heap Statistics** (`sl_si91x_memory_manager`). This pulls in **Memory Manager Redirect**.
4. Uninstall **FreeRTOS Heap 3** and **Memory Manager** (Native) if they were added.
5. Regenerate the project and rebuild.

| Component ID | Studio display name | Mandatory? | Description |
| --- | --- | --- | --- |
| `freertos_heap_4` | FreeRTOS Heap 4 | Yes | Single heap owner: static FreeRTOS heap (`ucHeap` sized by `configTOTAL_HEAP_SIZE`) |
| `sl_si91x_freertos_heap_4_redirect` | SiWx91x FreeRTOS Unified Heap Redirect | Strongly recommended (required for unified heap) | Wraps C `malloc`/`free` to `pvPortMalloc`/`vPortFree` so the application and libraries share one FreeRTOS-owned heap. Without it, FreeRTOS and libc can use two separate heaps. Also increases the default `configTOTAL_HEAP_SIZE` to 80 KB when defined |
| `sl_si91x_memory_manager` | SiWx91x FreeRTOS Heap Statistics | No (optional) | FreeRTOS used/free/high-watermark APIs. Studio pulls in `memory_manager_redirect`. Do **not** use with Native `memory_manager` |
| `memory_manager_redirect` | Memory Manager Redirect | Auto with Heap Statistics | Gecko `sl_memory_*` heap-stat APIs redirect to FreeRTOS heap statistics |

**Notes**

- Configure heap size with `configTOTAL_HEAP_SIZE` in FreeRTOSConfig (default 51200; **81920** when Unified Heap Redirect is installed).
- Native Memory Manager region, pool, and retention components are not required for Heap 4.
- Do **not** add Native **Memory Manager** (`memory_manager`) in this configuration. It conflicts with **Memory Manager Redirect** on SiWx91x.

##### Quick Rules

1. Always keep a **single heap owner** and a **unified heap** for FreeRTOS, libc, and Silicon Labs allocators. Do not leave Heap 4 without Unified Heap Redirect.
2. **Heap 3 unified heap (recommended):** Native Memory Manager is the owner — use `freertos_heap_3` + `memory_manager` (Memory Manager is often auto-added with Heap 3).
3. **Heap 3 + PSRAM spill:** Same Native Memory Manager owner; also add `sl_si91x_memory_manager_psram`.
4. **Heap 4 unified heap (legacy):** FreeRTOS is the owner — use `freertos_heap_4` + `sl_si91x_freertos_heap_4_redirect`. Heap Statistics is optional.
5. **Never mix:** Heap 4 ownership with Native Memory Manager ownership, or Heap Statistics with Native Memory Manager.
6. After changing components in Studio or the SLCP file, regenerate the project and rebuild.

## Clock Architecture

The SiWx917 clock subsystem is designed to facilitate dynamic adjustments of the clock source and frequency for various functionalities, enabling fine-tuning of power usage and performance for specific applications. This subsystem supports the configuration of on-chip clocks, including ULP clock oscillators, high-frequency PLLs, and clocks for the processor and peripherals (including MCU HP, MCU ULP, and UULP Vbat).

> **Note**
> **`CLK_CONFIG_REG2` (M4CLK `0x46000000` + `0x01C`) field names:** The [SiWx917 family RM](https://www.silabs.com/documents/public/reference-manuals/siw917x-family-rm.pdf) and WiseConnect `si91x_device.h` use different labels for the same bits:
>
> | Family RM (example names) | SDK (`CLK_CONFIG_REG2_b`) |
> | ------------------------- | --------------------------- |
> | `USART0_*`                | `USART1_*`                  |
> | `UART1_*`                 | `USART2_*`                  |
>
> **`USART3_*`** appears only in the SDK for this register. If your RM omits it, ignore the field.

**High-Frequency Clocks:**
  * 40MHZ_XTAL_CLK
  * RC_32MHZ_CLK 
  * SOC_PLL_CLK 
  * INTF_PLL_CLK
  * I2S_PLL_CLK

**Low-Power Clocks Generated by ULP Clock Oscillators:**
  * XTAL_32KHZ_CLK: External Crystal Clock
  * RC_32KHZ_CLK: 32 kHz clock generated by the RC oscillator
  * XTAL_32KHZ_CLK: 32 kHz clock from the external oscillator

**Peripheral Clock Sources:**
![ Clock Sources](./resources/peripheral_clock_sources.png)
 
When **Power Manager** component is installed, the default power state is set to **PS3 Powersave** where MCU core clock is set to 40 MHz and QSPI clock will be configured to 10 MHz.

> **Note**: 
To configure the core to maximum clock speed,set power state to **PS4 Performance** where the M4 Core clock is configured to 180 MHz.
In this mode, enabling the SL_SI91X_REQUIRES_INTF_PLL define will configure the QSPI clock speed to 80 MHz.

**Frequencies Across all the Power States**
![ Frequencies](./resources/frequencies_across_power_states.png)

  

### External Oscillator(32 kHz) Usage with UULP_GPIOs

This section outlines how to utilize a 32 kHz external oscillator with UULP_GPIOs. To enable this functionality, users must install the `32kHz External Oscillator` component, which provides the necessary configurations for the UULP_GPIOs. Additionally, this component includes a UC for selecting the appropriate UULP_GPIO. The component switches the LF-FSM clock to the internal 32 kHz RC oscillator.
 
> **Note**: 
> - For module boards, this component will be installed by default, and for ICs, the default configuration is an external 32.768kHz XTAL available on pins XTAL_32KHz_P and XTAL_32KHz_N.
> - Switching the LF-FSM clock to the internal 32 kHz RC oscillator may result in timer drifts due to the change in the clock source.

### Recommendations

- It is strongly recommended not to use RO clock in MCU
- Configure the clock source and frequency based on the application's power and performance requirements.
- Use low-power clock oscillators for energy-efficient applications.
- In an RTOS environment, it is recommended to use signaling mechanisms (such as Semaphore, Mutex, or EventFlag) rather than using simple "Variables/Flags" within user callbacks to detect "*Transfer Complete*" for high-speed communication peripherals. This approach helps to ensure thread safety and reliable communication

Refer to the User callback recommendation code snippet in the [Appendices](#user-callback-recommendation) for details on how to override the default SysTick handler in the CMSIS wrapper.

### 32 kHz Clock Configurations

- By default, the 32 kHz XTAL clock source is enabled for Sleep-Timer, LF-FSM, and SysRTC on IC boards. For module boards, the Sleep-Timer and SysRTC use an External Oscillator clock, while LF-FSM operates with a 32 kHz RC clock.
- To change the clock source:
  - For Sleep-Timer, switch from XTAL to RC by installing the **Sleep Timer Clock Selection** component.
  - For SysRTC, use the UC configuration for SysRTC.
  - For LF-FSM, install the **LF-FSM Clock Selection** component.
- For module boards, LF-FSM does not support clock source selection, because the external oscillator does not feed into the LF-FSM domain.

### 32 KHz Internal RC Calibration Component

The **32KHZ RC Calibration** component is designed to enhance clock accuracy by reducing drift through periodic calibration. While the internal RC oscillator is functional, it does not provide the precision required for peripherals dependent on the Low-Frequency FSM (LF-FSM). Installing this component improves clock accuracy, ensuring an error margin of no more than 500 PPM.

The calibration process is performed periodically to maintain sustained accuracy over time. The calendar alarm peripheral serves a dual purpose by managing both periodic calibration triggers and standard alarm events. An intelligent algorithm determines the next trigger, categorizing interrupts as either calibration events or alarm events using flags. This implementation is seamlessly integrated into the primary functionality of the calendar alarm without causing interference.

Pre-requisites for installing the 32 kHz RC calibration component are as follows:

- For IC Boards: Users must configure the LF-FSM clock as internal 32 kHz RC clock. To achieve this, install the **LF-FSM Clock Selection** component and update the LF-FSM to operate using the 32 kHz RC clock prior to installing the RC calibration component.
- For Module Boards: The internal 32 KHz RC Clock is fed to the LF-FSM by default. The user can directly install the **32KHZ RC Calibration** component to enable the calibration.

##### Notes: (Applicable only when the 32kHz RC calibration is enabled)
- When 32 kHz RC calibration is enabled, the M4 is active for 7.11 milliseconds every 30 minutes, consuming a current of 8.75 milliamperes.
- When calibration is enabled, users can choose to use either the calendar peripheral or calendar wakeup functionality. Using both simultaneously is not supported, because it may cause conflicts within the calibration framework's time management.
- When calibration is enabled with the alarm wakeup source, calendar wakeup initialization occurs only once during service initialization, instead of before entering sleep mode.
- During sleep, the system automatically wakes up when the calibration event is triggered.
- In the calendar alarm wakeup source, the initial wakeup will encounter overhead due to wakeup path execution. However, this overhead will be mitigated in subsequent cycles.
- This component is intended for use only when the 32 kHz RC clock is supplied to the LF-FSM.
- The 32 kHz calibration feature is available exclusively in PS3 and PS4 states.

##### Limitations:
- If the user configures the alarm as a wakeup source, the minimum configurable value is 10 milliseconds. 
- In the current framework, calibration does not enhance the timing accuracy of the SysRTC and WDT.

## Power Architecture

### Power Save

The SiWx917 SoC supports sleep on both the MCU and NWP with or without RAM retention.

Sleep with RAM retention makes it possible for the configured SRAM banks to be retained across sleep and wakeup. It is possible to select sleep without RAM retention if the retention of SRAM banks is not required.

Any peripherals (HP and ULP peripherals) that are initialized on powering up must be re-initialized at wakeup.
#### Power States
The power states available in different power modes (PS0, PS1, PS2, PS3, PS4) are listed below
- Reset State
- Active States
  - Power State1 (PS1)
  - Power State2 (PS2)
  - Power State3 (PS3)
  - Power State4 (PS4)
- Standby States
  - PS2-STANDBY
  - PS3-STANDBY
  - PS4-STANDBY
- Sleep States
  - PS2-SLEEP
  - PS3-SLEEP
  - PS4-SLEEP
- Shutdown States (Deep Sleep state)
  - Power State0 (PS0)

After reset, the processor starts in PS4 state which is the highest activity state where the full functionality is available. The other Active
states (PS2/PS3) will have limited functionality or Processing power.

#### Sleep Wakeup Sequence

**MCU Sleep Wakeup**

![ MCU Sleep Wakeup](./resources/MCU_sleep_wakeup.png)

**SoC Sleep Wakeup - Peripheral Interrupt Based Wakeup**

![ Peripheral wakeup](./resources/peripheral_wakeup.png)

**SoC Sleep Wakeup - Wireless Based Wakeup (Wake On Wireless)**

![ Wireless wakeup](./resources/wireless_wakeup.png)

#### MCU Wakeup Modes

The wakeup mode defines the bootloader sequence the SiWx917 will undergo once it comes out of sleep. The table below lists the different types of wakeup modes available.

![ MCU wakeup modes](./resources/MCU_wakeup_modes.png)

#### Sequence to Configure MCU Power Save

1. Initialize the peripheral for the wakeup source.
    - Configure the wakeup source.
    - For example, if it is a button based wakeup, then configure the GPIO button interrupt.

    ```C
    //!Configure Wakeup-Source as wireless based 
    RSI_PS_SetWkpSources(WIRELESS_BASED_WAKEUP);
     ```

2. Set the retention size of the MCU RAM.
    - Possible retentions are
      - WISEMCU_16KB_RAM_IN_USE
      - WISEMCU_64KB_RAM_IN_USE
      - WISEMCU_128KB_RAM_IN_USE
      - WISEMCU_192KB_RAM_IN_USE
      - WISEMCU_256KB_RAM_IN_USE
      - WISEMCU_320KB_RAM_IN_USE

    ```C
    //!Configure RAM Usage and Retention Size
    sl_si91x_configure_ram_retention(WISEMCU_192KB_RAM_IN_USE, WISEMCU_RETAIN_DEFAULT_RAM_DURING_SLEEP);
    ```

3. Invoke the API to put the MCU to sleep.
    - To sleep with RAM retention:

      ```C
      //!Sleep With RAM Retention 
      sl_si91x_trigger_sleep(SLEEP_WITH_RETENTION, DISABLE_LF_MODE, WKP_RAM_USAGE_LOCATION, (uint32_t) RSI_PS_RestoreCpuContext, IVT_OFFSET_ADDR, RSI_WAKEUP_FROM_FLASH_MODE);
      ```

    - To sleep without RAM retention:

      ```C
      //!Sleep Without RAM Retention 
      sl_si91x_trigger_sleep(SLEEP_WITHOUT_RETENTION, DISABLE_LF_MODE, WKP_RAM_USAGE_LOCATION, (uint32_t) RSI_PS_RestoreCpuContext, IVT_OFFSET_ADDR, RSI_WAKEUP_FROM_FLASH_MODE);
      ```

    - The following are the parameters passed to the `sl_si91x_trigger_sleep()` API:

    | **Parameters** | **Values** |
    |-----------|---------------|
    |Sleep Type |  SLEEP_WITH_RETENTION / SLEEP_WITHOUT_RETENTION |
    |lf_clk_mode | DISABLE_LF_MODE |
    |stack_address | WKP_RAM_USAGE_LOCATION (0x24061EFC) |
    |jump_cb_address | (uint32_t) RSI_PS_RestoreCpuContext |
    |vector_offset| IVT_OFFSET_ADDR (0x8202000 - common flash) |
    |        | 0x8012000 (dual flash)|
    |        | 0xA001000 (PSRAM) |
    |mode    | RSI_WAKEUP_FROM_FLASH_MODE |

4. Invoke the following API function to check the wakeup status.

    ```C
    //!Get wakeup source 
    RSI_PS_GetWkpUpStatus();
    ```

    - The following table describes the wakeup status bits:

    | **NPSS interrupt number** | **Interrupt Number in VIT** | **NPSS Interrupt**|
    |-----------|---------------|--------------|
    |0  |  20  |  uulp_wdt_intr |
    |1-5|  21  | uulp_gpio_intr     |
    |6-9|  22  | uulp_cmp_intr  |
    |10  | 22  | uulp_sysrtc_intr |
    |11  | 23  | uulp_bod_intr |
    |12  | 24  |  uulp_button_intr |
    |13  |25  | uulp_sdc_intr    |
    |14  | 26 | uulp_wakeup_intr                |
    |15| 27  | uulp_alarm_intr            |
    |16| 28 | uulp_alarm_intr                    |
    |17| 29  | uulp_sec_intr            |
    |18| 29  |uulp_msec_intr              |

>**Note:**
>* rsi_deepsleep_soc.c file should compiled to SRAM.
>
>* Refer to the [Wi-Fi - TCP Tx on Periodic Wakeup (SoC)](https://github.com/SiliconLabs/wiseconnect/tree/v4.2.0-content-for-docs/examples/snippets/wlan/tcp_tx_on_periodic_wakeup) example for a detailed >example of M4 sleep wakeup.
>
>* Enable SL_SI91X_ENABLE_LOWPWR_RET_LDO macro to optimize the deepsleep >power number. By default, it is disabled.
>
>* FreeRTOS Tickless Idle Mode is mandatory for power save mechanism. 

### Front-End Switch Selection GPIOs

 It is possible to configure the front-end switch GPIO pin selection through opermode.

The following table describes the front-end switch selection for the SiWx917.

|**BIT[30]** |**BIT[29]** | **ANT_SEL_0(VC3)** | **ANT_SEL_1(VC2)** | **ANT_SEL_2(VC1)**|
|---------|---------|--------|-------|------|
|0|0|Reserved|Reserved|Reserved|
|0|1|ULP GPIO 4|ULP GPIO 5|ULP GPIO 0|
|1|0|Internal Switch|Internal Switch|Internal Switch|
|1|1|Reserved|Reserved|Reserved|

> **Note:**
>* SiWx917 has an integrated on-chip transmit/receive (T/R) switch. This Internal RF Switch configuration uses internal logic present in the IC, and GPIOs are not needed. RF_BLE_TX (8dbm) mode is not supported in this configuration.
>* VC1, VC2, and VC3 are control voltage pins of the radio frequency (RF) switch. See the Reference Schematics for details.
>* ULP_GPIO_0, ULP_GPIO_4, and ULP_GPIO_5 are reserved for NWP when an external RF switch is used. Configuring these pins in the application may negatively impact RF performance.

### Recommendations
- Select the appropriate power state based on the application's power consumption and performance requirements.
- Use sleep states to conserve energy when the system is idle.
- For any wakeup source, ensure the corresponding peripheral component is installed in powersave applications
- SYSRTC and wake on wireless wakeup resources are enabled by default when tickeless idle mode is enabled. Avoid installing **Sleep Timer** component in power save applications (where FreeRTOS tickless is enabled by default).

### Notes
- After reset, the processor starts in PS4 state which is the highest activity state where the full functionality is available. The other Active states (PS2/PS3) will have limited functionality or processing power.

## Configuring M4 PS1 State in FreeRTOS Tickless Idle Mode
- The SiWx917 SoC supports the M4 PS1 state in FreeRTOS Tickless Idle mode. 
- To enable this functionality, the user must integrate the **Power Manager** component along with the appropriate ULP peripheral component into the application. 
- The PS1 state does not support the UULP wakeup source.
- The following ULP peripherals are supported in the PS1 state:

  | **ULP Peripherals Supported** |
  |---------------------| 
  | **ULP GPIO**        | 
  | **ULP Timer**       |
  | **ULP ADC**         | 
  | **ULP Comparator**  | 
  | **ULP UART**        | 

### Sequence to Configure M4 PS1 State in FreeRTOS Tickless Idle Mode

![ PS1 State Sequence](./resources/PS1_Sequence.png)

## Configuring M4 Standby State in FreeRTOS Tickless Idle Mode
- The SiWx917 SoC supports the M4 Standby state in Tickless Idle mode.  
- To enable this functionality, the user must integrate the Power Manager component into the application.  
- The Standby state also supports the UULP wakeup source through UC.  

### Sequence to Configure M4 Standby State in FreeRTOS Tickless Idle Mode

![ Standby State Sequence](./resources/Standby_Sequence.png)

## SL Debug Logger
The Silicon Labs Debug Logger (`sl_log`) is a platform-level service that gives an
application a single, unified logging API with selectable backends (UART /
IO Stream, RTT, SEGGER SystemView, no-op) and compile-time and runtime level
filtering. It is the recommended replacement for ad-hoc `printf` /
`DEBUGOUT` paths used today.

SL Log provides:

- Printf-style string logging with explicit levels: `SL_PRINT_STRING_DEBUG`,
  `SL_PRINT_STRING_INFO`, `SL_PRINT_STRING_WARN`, `SL_PRINT_STRING_ERROR`.
- Event-style numeric logging: `SL_PRINT_EVENT_INFO`, `SL_PRINT_EVENT_DEBUG`,
  `SL_PRINT_EVENT_WARN`, `SL_PRINT_EVENT_ERROR` for trace IDs, dictionaries, and
  machine-parsed logs.
- Compile-time level filtering (`SL_LOG_CONFIG_LEVEL_COMPILE_TIME`) that
  removes lower-priority calls from the binary.
- Runtime level control through `sl_log_set_loglevel()` /
  `sl_log_get_loglevel()`.
- Configurable maximum argument count per log call (`SL_LOG_CONFIG_ARG`, set in UC as **CONFIG_MAX_ARGS**, dropdown **0**–**10**, default **3**)
  and configurable ring-buffer depth (`SL_LOG_NUMBER_OF_EVENTS`, set in UC as **No of Logs**, range 1–255, default **128**).
- Multiple backends selected at the component level:
  - **Log Backend I/O Stream – Compact Binary Output** or **Log Backend I/O Stream – Formatted Output** (`log_backend_iostream` transport shim) over **IO Stream RTT** or UART (VCOM).
  - **Log Segger Systemview** (`log_backend_systemview`) for trace/timeline
    correlation.
  - `log_none` that keeps logger calls compilable when no real backend
    is installed.

  > Only one backend may be installed at a time. Adding a second backend
  > component triggers a Simplicity Studio conflict dialog that offers
  > Replace or Keep.
- Multi-core timestamp synchronization (`sl_log_sync_timestamp`) for
  correlating Host MCU and Captive Core (e.g. NWP / Wi-Fi / BLE) logs on
  SiWx91x.
- Power-aware integration (`sl_log_pre_sleep_process`,
  `sl_log_post_sleep_process`) so logs survive normal low-power transitions.

### SL_DEBUG_LOG_V2

`SL_DEBUG_LOG_V2` is a convenience wrapper around the `SL_PRINT_STRING_*` macros. It is defined in `sl_constants.h`, and used by the SDK components and examples in level-tagged diagnostics.

```c
SL_DEBUG_LOG_V2(INFO,  "message\r\n");
SL_DEBUG_LOG_V2(ERROR, "failed: 0x%lX", (unsigned long)status);
```

The `level` argument is one of `DEBUG`, `INFO`, `WARN`, or `ERROR`.

**Platform support**

| Platform | Behavior |
|----------|----------|
| Silicon Labs SoC (SiWx91x) | Expands to `SL_PRINT_STRING_<level>` → SL Log backend |
| Silicon Labs NCP (EFR32 host boards only) | Same as SoC — expands to `SL_PRINT_STRING_<level>` → SL Log backend |
| All other host boards | Expands to `printf`-style output via `sl_debug_log()` |

For SoC and EFR NCP builds, include `sl_constants.h` only. For other hosts, output is displayed on the host console. If configured, log level filtering uses `SLI_HOST_CURRENT_DBGLOG_LEVEL`.

### Architecture

![SL Log common service architecture: shared logger layers, board-specific platform adapters, and captive-core log ingress to the host MCU.](resources/sl_log_common_architecture.png)

SL Log is delivered as a common service. Application code uses the same
logging API regardless of the host MCU family; board-specific behavior
(timestamp source, power hooks, captive-core ingress, backend transport) is
isolated in a platform adapter. Logs from the host core and any captive core
funnel into the same ring buffer, level filter, and selected backend.

| Component `id:`                   | Provides (`provides:`)                          | Visible in UC | Role                                                                                       |
|-----------------------------------|-------------------------------------------------|---------------|--------------------------------------------------------------------------------------------|
| `log`                             | `log`                                            | hidden        | SL Log core (ring buffer, level filtering, public APIs).                                    |
| `log_none`                        | `log_none`                                       | hidden        | Headers + weak no-op stubs; keeps callers buildable when no real backend is installed.      |
| `log_platform_specific`           | `log_platform_core`                              | hidden        | Timer / sleep / wake hooks for the host platform; provides the `log_platform_core` capability. |
| `log_backend_iostream`            | `log_backend_iostream`                           | visible       | I/O Stream transport shim (UART (VCOM) / **IO Stream RTT**). Requires one output-format implementation. |
| `log_backend_iostream_compact`    | `log_backend`, `log_backend_iostream_impl`       | visible       | **Log Backend I/O Stream – Compact Binary Output**: raw `sl_log_event_t` records for offline host-side decoding. |
| `log_backend_iostream_formatted`  | `log_backend`, `log_backend_iostream_impl`       | visible       | **Log Backend I/O Stream – Formatted Output**: human-readable text lines (printf-style format expansion on target). |
| `log_backend_systemview`          | `log_backend`, `log_backend_systemview`          | visible       | **Log Segger Systemview** trace backend.                                                    |

> IO Stream backend pair. Selecting the IO Stream path means installing
> the transport shim (`log_backend_iostream`) plus exactly one
> output-format implementation (**Log Backend I/O Stream – Compact Binary Output** *or*
> **Log Backend I/O Stream – Formatted Output**). The shim defaults to the compact
> implementation (`recommends`), but the choice is exposed in the UC.
>
> In each logger backend UC, the **General** section exposes **LOG_LEVEL** (**NONE**, **DEBUG**, **INFO**, **WARN**, or **ERROR**), **CONFIG_MAX_ARGS** (dropdown **0**–**10**, default **3**), **No of Logs** (numeric spinner, default **128**), and **Enable Debug Assertions** (toggle). **Log Segger Systemview** and **Log Backend I/O Stream – Formatted Output** use the same **General** fields. **Log Backend I/O Stream – Compact Binary Output** adds **DEBUG LOGGER Proprietary UC Configuration** with **PROPRIETARY_CONFIG_MODE** (**Buffer Mode**, **Console Mode**, or **Host Mode**; default **Console Mode** for UART decode).

Public headers, configuration files, readme documents, API header documentation and example code live under
`platform/service/sl_log/` (see `inc/sl_log.h`, `inc/sl_log_helper.h`, and
`config/sl_log_common_config.h`).

### Migration Guidelines

Most existing customer code emits diagnostics through `printf`, the
WiSeConnect `DEBUGOUT(...)` macro, or a third-party library’s own logger.
A “big-bang” switch to SL Log is rarely practical on a real product. SL Log is
designed to support a staged migration so that legacy and new logging
coexist during the transition and become a single unified stream once
migration is complete.

The recommended path has three stages.

#### Stage 1 – Coexistence (no source changes to legacy code)

Goal: Keep the customer’s existing log path unchanged, and capture
SL Log output on a separate backend. Drivers and services that already
emit through `SL_PRINT_STRING_*` start producing usable output without
disturbing legacy `printf` / `DEBUGOUT` traffic.

Setup:

1. Leave existing `printf` / `DEBUGOUT` over UART untouched. Existing
   board UART, baud rate, and host capture continue to work as before.
2. Install one SL Log backend stack on a transport that does not
   collide with the legacy path. The SL Log core (`log`) and the platform
   integration (`log_platform_specific`) are pulled in transitively.
   - **`log_backend_systemview`** (**Log Segger Systemview**) — if **IO Stream RTT** / J-Link is available, this is
     the cleanest separation: no UART contention.
   - **`log_backend_iostream` + `log_backend_iostream_compact`** (**Log Backend I/O Stream – Compact Binary Output**) over
     **IO Stream RTT** — also fully separate from legacy UART; smallest on-wire
     footprint, decoded host-side by `log_compact_decoder.py`.
   - **`log_backend_iostream` + `log_backend_iostream_formatted`** (**Log Backend I/O Stream – Formatted Output**) over
     **IO Stream RTT** — same as above when no host decoder is desired.
   - **`log_backend_iostream` (compact or formatted)** over
     UART (VCOM) is acceptable only if a second UART is available;
     sharing one UART between `printf` and SL Log is not recommended at
     this stage.
3. Build and flash. Two streams are now visible:
   - Legacy `printf` / `DEBUGOUT` lines on UART, as before.
   - SL Log output (from drivers/services that already use SL Log) on the
     chosen secondary backend.

What is achieved:

- No changes to any application file that uses `printf` or `DEBUGOUT`.
- SL Log–native subsystems begin producing structured, level-filtered output.
- The customer can evaluate viewers (RTT, SystemView), level filtering, and
  backend behavior in production-like conditions before touching legacy code.

#### Stage 2 – Bridge legacy macros to SL Log (no call-site changes)

Goal: Stop emitting two parallel streams. Redirect existing
`printf` / `DEBUGOUT` calls into SL Log so that the SL Log backend becomes
the single sink. Call sites stay unchanged.

Two equivalent mechanisms are provided:

#### Macro redirect (recommended for simple cases)

In a central header included before the legacy log header (or by gating the
existing one), redefine the legacy macro to an SL Log macro:

```c
#if defined(SL_CATALOG_LOGGER_COMPONENT_PRESENT)
  #include "sl_log.h"
  #include "sl_log_helper.h"
  #define DEBUGOUT(...)  SL_PRINT_STRING_INFO(__VA_ARGS__)
  #define DEBUGINIT()    do { } while (0)   /* sl_log_init() handled by sl_main / sl_system_init */
#endif
```

Notes and constraints:

- `SL_PRINT_STRING_*` macros accept up to **CONFIG_MAX_ARGS** arguments
  (default **3**). A small number of legacy call sites with more than **3**
  arguments must be split or simplified.
- All redirected calls land at one chosen level (typically **INFO** in **LOG_LEVEL**), this is not the intent of SL Logger. Promote
  to **WARN** / **ERROR** selectively in code that matters.
- Use `sl_log_set_loglevel()` at runtime to throttle verbosity in the
  field without a rebuild.

For supported logger backends (**Log Backend I/O Stream – Compact Binary Output** or **Log Backend I/O Stream – Formatted Output** over **IO Stream RTT** or UART, and **Log Segger Systemview**), use the SL SI91x Logger Backend (`examples/si91x_soc/service/siwx91x_platform_logger_backend_routing_freertos/readme.md`).

What is achieved:

- One log stream. All legacy and SL Log output goes through SL Log’s
  ring buffer, level filtering, and the chosen backend.
- Existing source tree is largely untouched.
- The customer’s log viewer, log levels, and tooling are now the long-term
  ones.

#### Stage 3 – Direct SL Log API at call sites (long-term form)

Goal: Use SL Log natively. New code is written directly with
`SL_PRINT_STRING_*` and `SL_PRINT_EVENT_*`; legacy macro redirects and the
adapter layer can be retired over time.

Typical actions:

- Replace `DEBUGOUT("Error: 0x%lX", status);` with
  `SL_PRINT_STRING_ERROR("Error: 0x%lX", (uint32_t)status);`.
- Pick the right **LOG_LEVEL** per call site (**DEBUG**, **INFO**, **WARN**, **ERROR**).
- For high-volume numeric trace, prefer `SL_PRINT_EVENT_*` with a
  module-scoped event-ID range.
- Drop the redirection header / adapter component once no caller uses it.

What is achieved:

- Full benefit of SL Log: explicit levels, compile-time stripping, runtime
  filtering, multi-backend choice, captive-core correlation, and assert
  logging.
- Unified logging across Application and silicon labs components.

#### Migration checklist

| Step | Action                                                                                                                                  |
|------|-----------------------------------------------------------------------------------------------------------------------------------------|
| 1    | Confirm existing `printf` / `DEBUGOUT` works as a baseline before adding SL Log.                                                         |
| 2    | Install one backend stack (`log_backend_iostream` + `_compact`/`_formatted`, or `log_backend_systemview`) on a transport separate from the legacy UART (Stage 1). |
| 3    | Verify SL Log–native subsystems produce output on the new backend.                                                                       |
| 4    | Choose a redirect mechanism (macro redirect or adapter) and unify streams (Stage 2).                                                     |
| 5    | Audit call sites that exceed **CONFIG_MAX_ARGS**; split or simplify them (default **3**).                                                   |
| 6    | Re-tune **LOG_LEVEL**, **CONFIG_MAX_ARGS** (**0**–**10**), **No of Logs** (default **128**), **Enable Debug Assertions**, and **PROPRIETARY_CONFIG_MODE** (**Buffer Mode** / **Console Mode** / **Host Mode**) for production. |
| 7    | Replace remaining legacy macros with `SL_PRINT_STRING_*` / `SL_PRINT_EVENT_*` (Stage 3).                                                 |
| 8    | Pick the production backend pair: `_compact` (smallest, needs `log_compact_decoder.py`) vs `_formatted` (plain text), or `log_backend_systemview`.|
| 9    | If logger is intentionally disabled in a build, install **Log None** (`log_none`) or set **LOG_LEVEL** to **NONE**.                        |

### M4 and TA logs visibility with backend

![M4 and TA logs visibility with backend](./resources/M4_TA_logs_visibility_with_backend.png)

#### Captive core (NWP) logging enablement

NWP (Captive Core) logging is disabled by default. The NWP log paths listed in the table above require captive-core logs to be forwarded from the wireless stack to the host-side logger. To enable the NWP logging, set `SL_SI91X_ENABLE_NWP_LOGGING` in the `config_feature_bit_map` field of `sl_wifi_device_configuration_t`, before initializing the wireless stack. For example:

```c
.config_feature_bit_map = SL_SI91X_ENABLE_NWP_LOGGING,
```

#### NWP Component Log Selection

By default every NWP component logs at the same level. To keep only some components, call `sl_si91x_nwp_log_set_component_mask()` (declared in `sl_utility.h`) after `sl_wifi_init()` or `sl_net_init()`. Selected components log at DEBUG; all others are silenced on the NWP and are not sent to the host.

```c
#include "sl_utility.h"

status = sl_si91x_nwp_log_set_component_mask(SL_SI91X_NWP_LOG_COMPONENT_WLAN_LMAC
                                             | SL_SI91X_NWP_LOG_COMPONENT_WLAN_UMAC);
```

| Macro | Component |
|-------|-----------|
| `SL_SI91X_NWP_LOG_COMPONENT_COMMON` | COMMON |
| `SL_SI91X_NWP_LOG_COMPONENT_CM_PM` | CM_PM |
| `SL_SI91X_NWP_LOG_COMPONENT_WLAN_LMAC` | WLAN_LMAC |
| `SL_SI91X_NWP_LOG_COMPONENT_WLAN_UMAC` | WLAN_UMAC |
| `SL_SI91X_NWP_LOG_COMPONENT_WLAN_NETSTACK` | WLAN_NETSTACK |
| `SL_SI91X_NWP_LOG_COMPONENT_BT_BLE_CTRL` | BT_BLE_CTRL |
| `SL_SI91X_NWP_LOG_COMPONENT_BT_BLE_STACK` | BT_BLE_STACK |
| `SL_SI91X_NWP_LOG_COMPONENT_BTDM` | BTDM |
| `SL_SI91X_NWP_LOG_COMPONENT_ALL` | All components |

- The API is available only when **LOG_LEVEL** is **DEBUG** and **PROPRIETARY_CONFIG_MODE** is **Host Mode**. In any other build it returns `SL_STATUS_NOT_SUPPORTED`. It returns `SL_STATUS_INVALID_STATE` if the runtime level was changed away from DEBUG with `sl_log_set_loglevel()`.
- A mask of `0` disables NWP logging; `SL_SI91X_NWP_LOG_COMPONENT_ALL` restores every component.
- `sl_wifi_init()` resets every component to the runtime level, so call the API again after each re-initialization.

### Format specifiers and argument-type requirements by backend

| Backend | Allowed specifiers | Required cast | Mixing rules |
|---------|-------------------|----------------|--------------|
| Log Backend I/O Stream – Formatted Output | `%d`, `%x`, `%p`, `%s` | `(uint32_t)` for non-pointer / non-string args; `(uintptr_t)` for `%p` and `%s` arguments. | May mix freely. |
| Log Backend I/O Stream – Compact Binary Output | `%lu` | `(uint32_t)` for every argument; strings cannot be rendered (decode on the host with `log_compact_decoder.py`). | Numeric only. |
| Log Segger Systemview | `%d`, `%u`, `%x` | None enforced by the macro. | None |

### Decoding Log Backend I/O Stream – Compact Binary Output messages

With **Log Backend I/O Stream – Compact Binary Output**, the target sends encoded `sl_log_event_t` records (not plain text). On the host PC, run `log_compact_decoder.py` from `components/device/silabs/si91x/mcu/drivers/service/sl_log/scripts/`; the user guide `log_compact_decoder_user_guide.md` in the same folder describes every option (including `--component`, `--min-level`, and `--component-level`). The logger examples `siwx91x_platform_debug_logger_freertos` and `siwx91x_platform_logger_backend_routing_freertos` document usage with the same paths. Point **`--app-out`** at the built firmware image (`.out` / `.axf`; examples use the placeholder **`app.out`**) and `--nwp-out` at the NWP image (`nwp_logging_fw.out`) so the script reads format strings from each `.log_fmt` ELF section (alias **`--m4-out`**, same as the platform decoder). `--max-args` is **10** (match **CONFIG_MAX_ARGS** in UC). For compact UART logging, set **PROPRIETARY_CONFIG_MODE** to **Console Mode**; use **Host Mode** when selecting NWP components with `sl_si91x_nwp_log_set_component_mask()`.

UART (VCOM) — decode from the board virtual COM port. `--port` is the host serial port (`COM4`, `COM5`, or the matching `/dev/ttyACM*` / `/dev/ttyUSB*` path):

```text
python log_compact_decoder.py --app-out app.out --nwp-out nwp_logging_fw.out --port COM4 --max-args 10
```

These flags are optional. Omit them to keep the defaults; set them only when the capture needs a different value:

| Flag | Default | When to set it |
|------|---------|----------------|
| `--baud` | `115200` | UART baud rate. Use `921600` when NWP logging is enabled on UART; lower rates drop M4 + TA traffic. |
| `--event-width` | `56` | Width of the EVENT column. Longer names are clipped with `...`; the full text stays in MESSAGE. |
| `--log-file` | none | Also write the decoded lines to this path, as plain text. |
| `--component` | all | Print only these NWP (core 1) components, e.g. `--component WLAN_LMAC,WLAN_UMAC`. Host / M4 (core 0) lines are not filtered. Repeat the flag or pass a comma-separated list. This filters the display only; to stop the NWP from sending a component, use `sl_si91x_nwp_log_set_component_mask()`. |
| `--min-level` | none | Hide lines below this severity (`DEBUG`, `INFO`, `WARN`, `ERROR`) on **both** cores; `TRACE` counts as `DEBUG`. `CRASH` and buffer overflow markers are always printed. |
| `--component-level` | none | Per-component minimum for **NWP** lines only, e.g. `--component-level WLAN_LMAC=WARN,BT_BLE_CTRL=INFO`. Repeat or use comma-separated `COMP=LEVEL` pairs. See `log_compact_decoder_user_guide.md`. |
| `--app-out` | — | Preferred name for the host / M4 ELF (`.out` / `.axf`). **Alias:** `--m4-out` (same as the platform `log_compact_decoder.py`). |

**IO Stream RTT** — decode from the J-Link RTT stream while the target runs (use the same **CONFIG_MAX_ARGS** value as in UC). **`--device`** is optional (default **`SiWG917M111M`**); use **`--rtt-speed 1000`** if J-Link connect fails with the default **`auto`** speed. Press **Ctrl+C** to stop and print byte/record diagnostics if the stream stays silent.

```text
python log_compact_decoder.py --source rtt --app-out app.out --nwp-out nwp_logging_fw.out --max-args 10
```

List format strings stored in the firmware `.log_fmt` section (no device connection):

```text
python log_compact_decoder.py --app-out app.out --list-formats
```

For backend setup, UC settings (**General** and **DEBUG LOGGER Proprietary UC Configuration**), and **PROPRIETARY_CONFIG_MODE** **Console Mode** for compact UART, see `examples/si91x_soc/service/siwx91x_platform_logger_backend_routing_freertos/readme.md`. Additional `log_compact_decoder.py` flags (`--layout`, `--descriptor`, RTT options, `--dump-discards`) are described in `components/device/silabs/si91x/mcu/drivers/service/sl_log/scripts/log_compact_decoder_user_guide.md` and in the script's `--help` text.

### Limitations

1. Buffer overflow is reported, not blocked. When the ring buffer fills, new events are dropped and an `event_id = 0xFFFFFFFF` overflow marker (with the dropped count) is delivered the next time `sl_log_flush()` runs. Increase **No of Logs** above the default **128**, or call `sl_log_flush()` more often, if you see overflows.

2. Lowest allowable power state is PS3 for **IO Stream RTT** and **Log Segger Systemview** backends when a debugger is connected. When using **Log Backend I/O Stream – Compact Binary Output** or **Log Backend I/O Stream – Formatted Output** over **IO Stream RTT**, or **Log Segger Systemview**, the logger prevents the device from entering sleep or active power states below PS3 while an active debugger connection is detected, so debug and log capture sessions can remain connected.

3. **IO Stream RTT** and **Log Segger Systemview** are not supported on encrypted SiWx91x SoC boards. On an encrypted board, the RTT viewer may show a garbage buffer name and missing or unreadable log text because debugger reads of flash-resident strings return ciphertext. Use UART (VCOM) logging on encrypted boards. RTT works as expected on plain (non-encrypted) boards.

4. For UART + BLE with NWP logging at **LOG_LEVEL** **INFO** or **DEBUG**, use **Log Backend I/O Stream – Compact Binary Output** and `IOStream Si91x UART at 921600 baud`; lower baud rates cannot carry M4 + TA traffic and `most logs will be dropped`. If needed, reduce **LOG_LEVEL**, flush more often, or use **IO Stream RTT** with a log backend, or **Log Segger Systemview**.

5. NWP (Captive Core) logging is not recommended for applications using the BLE Advertising Extension (AE) feature. Do not enable `SL_SI91X_ENABLE_NWP_LOGGING` in the `config_feature_bit_map` field of `sl_wifi_device_configuration_t` when BLE AE is enabled.

6. In **Host Mode**, an RTOS task function must not return. Log calls only store events in the ring buffer, and the events are sent when `sl_log_flush()` runs from the idle task. If a FreeRTOS task function returns, the port halts in `prvTaskExitError()` with interrupts masked, the idle task never runs again, and the logs queued just before the return are never sent. End the task with `osThreadExit()` (or `vTaskDelete(NULL)`) instead of `return`, including on error paths:

   ```c
   static void application_start(void *argument)
   {
     UNUSED_PARAMETER(argument);

     if (sl_net_up(SL_NET_WIFI_CLIENT_INTERFACE, SL_NET_DEFAULT_WIFI_CLIENT_PROFILE_ID) != SL_STATUS_OK) {
       SL_DEBUG_LOG_V2(ERROR, "Failed to connect to AP\r\n");
       osThreadExit();
     }

     // ... application work ...

     SL_DEBUG_LOG_V2(INFO, "Test completed\r\n");
     osThreadExit();
   }
   ```

   **Console Mode** sends each log during the log call, so the last logs are printed even though the task still halts the system when it returns.

## Chip/Module Programming

### ISP Mode

The SiWx917 SoC provides a configuration option to enter In-System Programming (ISP) mode by setting GPIO_34 to a low state and then issuing a reset

ISP mode enables the programming or re-programming of the flash memory using the security bootloader. The security bootloader can be directed to boot up in ISP mode by pulling down the GPIO_34 pin with a 100 ohms resistor. When ISP mode is enabled, the security bootloader does not initiate the execution of the code. Additionally, entering ISP mode disables the JTAG interface, allowing the flash to be re-programmed, regardless of whether the application code uses JTAG pins for functionality or not.

JTAG or SWD interface can also be used to flash the binaries if ISP mode is enabled. This is particularly useful when programming fails due to the M4 being in sleep or similar scenarios. In such cases, the SiWx917 can be set to ISP mode, and the binary can be flashed via the Simplicity Commander using the SWD interface.

ISP mode is supported via the following interfaces:

| **Interface** |         **Pins**          |
|---------------| --------------------------|
| **UART**      | RX: GPIO_8, TX: GPIO_9    |
| **SDIO**      | GPIO_25 - GPIO_30         |
| **HSPI**      | GPIO_25 - GPIO_28         |
| **JTAG/SWD**  | JTAG_TCK_SWCLK: GPIO_31   | 
|               | JTAG_TDI: GPIO_32         |
|               | JTAG_TMS_SWDIO: GPIO_33   |
|               | JTAG_TDO_SWO: GPIO_34     |

## Firmware Upgrade
Firmware  is  the  software  that  is  embedded  into  a  hardware  device.  It  contains  a  set  of  commands  that  control  the behavior  of  a  network  device. Whenever  a  new  firmware  version  is  available,  it  is  recommended  that  users  update their  devices  to  the  latest  version.  Complete  details  about  the  latest  firmware  will  be  available  in  the  Release  Notes (shared  as  part  of  the  release  package),  which  will  help  the  users  decide  whether  to  update  to  the  new  firmware  or not.

### Firmware File Format

The NWP Bootloader uses a proprietary format for its upgrade images, called RPS. These files have extension “.rps”. 

The RPS Format is a binary executable format understood by the Bootloader to conduct integrity and authenticity verification, as well as to load and execute the application. The Firmware Image in RPS format includes an RPS header, Boot descriptors, Application's binary image and an optional trailer (digital signature).

### SiWx917 Firmware Load and Update Process

The firmware load process  loads  firmware  onto  SiWx917  device  for  the  first  time  in  the  case  of  new  devices. The firmware update process updates SiWx917 devices with the latest firmware by replacing the firmware already existing in the device. 

The steps are as follows: 
1. To  update  existing  firmware  or  a  device  without  firmware,  download  the  new  firmware  file  to  the  device’s  flash memory from host (MCU/PC) through any host interface or through OTA process.
2. After reboot, the current firmware is replaced by the new firmware in flash memory, and the device is updated with the new firmware.

> **Note:** The device should be kept in ISP mode.

### SiWx917 Firmware Update Mechanisms

Firmware in the SiWx917 device can be updated using the following mechanisms:

1. **Firmware update via Over-The-Air (OTA)**: In this mechanism, firmware in the device can be updated by the following methods:
   * **HTTP/S**: Firmware is updated by downloading the firmware file from a remote HTTP/S or cloud server via Wi-Fi. The firmware file is directly downloaded to the NWP flash location.
   * **M4 as Host**: Using host interfaces – SPI/UART/SDIO or a remote TCP server via Wi-Fi or BLE, the firmware is received in chunks by the M4. The user can choose to send the firmware to the NWP Bootloader for upgrade or save it in the external flash as per their requirements.

2. **Firmware update via Bootloader**: In this mechanism, firmware in the device can be updated by the following methods:
   * **Kermit**: Firmware is updated using the Kermit protocol in a serial terminal like Tera Term running on a Windows/Linux PC connected to the device through the UART interface in ISP mode.
   * **External Host Interfaces - SPI/SDIO**: The following two methods of firmware update - SPI and SDIO use two different modes of operation called Master Mode and Slave Mode. These modes are selected by the Bootloader depending on the secure zone's status. When the secure zone is disabled, the device can receive the data in Master mode. If the secure zone is enabled, the device can receive the data only in Slave mode.

#### SPI/SDIO

* Enable the SPI/SDIO interface on the Host and read the register 0x4105003C, which should read out 0xAB11. This indicates that the NWP Bootloader is ready to receive commands from the Host.
* Send the "Burn" command to the device. For NWP firmware, the command is 'B', and for M4 firmware, the command is '4'. This command should be written on register address 0x41050034. In the case of M4, the burn command should be OR'ed with value 0x1 to indicate the image number.
* Once the NWP Bootloader receives this command, the device will respond with an acknowledgment, which will be (0xAB | '2') written on register 0x4105003C. This means the device has requested the Host to send the RPS file.
* The Host now sends the RPS file in chunks of 4096 bytes.

##### Master Mode:
* The Host should first write the 4096 bytes to the PING address and write 'I' | 0xAB on 0x41050034.
* The device will respond with 0xAB | 'O' on 0x4105003C. The 'I' indicates that the Host has valid data in the device's PING memory address, and the 'O' response from the device indicates that it is now expecting the next chunk on the PONG address.
* The next 4096 bytes are written to the PONG address, and 'O' | 0xAB is written on 0x41050034. The response after the device receives the data on 0x4105003C will be 0xAB | 'I'.
* The PING and PONG addresses are 0x51400 and 0x52400, respectively.
* When sending the last 4096 bytes of data, the Host should indicate End Of File to the device by writing 'E' | 0xAB on 0x41050034 along with the firmware chunk.
* When the device identifies the End Of File command on the Host register, it will save the chunk in the appropriate location in flash and then start the verification of the newly received firmware.
* If the firmware is verified correctly, the device Bootloader will move the firmware from the download area to the execution area and then update the FMC.

##### Slave Mode:
* In Slave mode, the Host would not know the PING and PONG addresses. So the Host would send the firmware chunk of 4096 bytes to the SPI/SDIO FIFO register. In Slave mode, the Host will also have to send firmware chunks and indicate PING and PONG validity using the HOST interact registers. For every chunk of data sent, dummy bytes have to be sent at the beginning as the Bootloader expects it (12 dummy bytes for SPI and 256 dummy bytes for SDIO).
* The sending of the End Of File (EOF) command is the same in Slave mode as in Master mode.
* The response to the EOF command will be 0xABAA in case of a successful update or 0xABCC in case of verification or update failure.

#### Simplicity Commander Tool/Command Line Interface (CLI)
Using the Simplicity Commander tool or by using the CLI commands, the firmware is updated.

> **Note:** SiWx917 also supports Secure and Non-Secure Firmware updates. The above mechanisms are the same for both secure and non-secure updates, except that the firmware performs security-related integrity checks before loading the device with the new firmware.

### Secure Firmware Update

In the case of bootloader and OTA, a secure firmware update can be carried out by enabling security in the firmware image using the SiWx917 Manufacturing Utility (refer to the SiWx917 Manufacturing Utility User Guide). The process of firmware update remains the same for Non-Secure and Secure Firmware updates except that in the case of a secure firmware image, integrity checks are performed.

> **Note:** For more information on firmware upgrades, see the Firmware Update App Note.

## Bootup Flow
This section outlines the bootup sequence of the SiWx917, detailing the software execution flow from the initial bootup until the MCU application starts running. The SiWx917 employs two distinct bootloaders: the Security Bootloader and the Application Bootloader.

### Bootloaders Overview:
#### Security Bootloader: 
This bootloader is embedded within the NWP ROM. It is responsible for implementing secure boot processes to ensure the integrity of the firmware.
#### Application Bootloader: 
This bootloader resides in the M4 ROM and manages the loading and execution of the application firmware.

### Bootup Sequence: 
Upon bootup, the Security Bootloader performs the following steps:
1. **Hardware Configuration**: Configures the module hardware based on the settings stored in the e-fuse and flash memory.
2. **Configuration Authentication**: Authenticates the flash configuration settings to ensure they are valid and secure.
3. **Information Transfer**: Passes essential information from the e-fuse to the Application Bootloader for proper execution.
4. **Firmware Authentication**: Utilizes public and private key-based digital signatures to authenticate firmware images, ensuring that only verified code is executed.
5. **Invoke Application Bootloader**: Finally, it calls the Application Bootloader to initiate the application firmware loading process.

**NWP and M4 Bootloader Flow**

![NWP and M4 bootloader flow](./resources/boot_up_flow.png)

## Services

### NVM3

This section provides an overview of the NVM3 in SiWx917 SoC.

**NVM3:**

The NVM3 provides a means to write and read data objects (key/value pairs) stored in flash. Wear-leveling is applied to reduce erase and write cycles and maximize flash lifetime. The driver is resilient to power loss and reset events, ensuring that objects retrieved from the driver are always in a valid state. A single NVM3 instance can be shared among several wireless stacks and application code, making it well-suited for multiprotocol applications.

For more detailed information about NVM3, refer to [Third Generation NonVolatile Memory (NVM3) Data Storage](https://www.silabs.com/documents/public/application-notes/an1135-using-third-generation-nonvolatile-memory.pdf).

**Working of NVM3 in Si91x Common Flash:**

![NVM3 implementation in Si91x common flash](./resources/NVM3_implementation_in_Si91x_Common_Flash.png)

**Procedure 1: Installing from Simplicity Studio**

1. **Launch the Application:**
   - Open Simplicity Studio and navigate to your project.
   - Double-click on the application `.slcp` file in the Project Explorer.

   ![application slcp](./resources/app_slcp.png)

2. **Select Software Components:**
   - In the `.slcp` file, go to the "SOFTWARE COMPONENTS" tab.
   - Enter "NVM3" in the search bar.
   - Select **NVM3** from the search results and click "Install".

   ![NVM3 component install](./resources/NVM3_select_and_install.png)

**Procedure 2: Adding to the Application slcp File**

1. Add the following lines to the application `.slcp` file and launch the project in Simplicity Studio:

   ```yaml
   requires:
     -name: nvm3_lib

**NVM3 region in flash:**

NVM3 region is allocated at the end of the M4 flash. A separate nvm3 section is used in the linker script with configurable size to allocate nvm3 memory.

![NVM3 memory allocation](./resources/NVM3_memory_allocation.png)

For example, refer to the section of the .map file for NVM3 memory allocation in Si91x common flash (brd4338a). By default, the NVM3 size is 36 kB.

![NVM3 memory allocation example](./resources/NVM3_memory_allocation_example.png)

**Configuring NVM3 Size:**

1. Open nvm3_default_config.h from `wiseconnect/components/device/silabs/si91x/mcu/drivers/service/nvm3/inc/`
2. Update NVM3_DEFAULT_NVM_SIZE

For example, after updating NVM3_DEFAULT_NVM_SIZE to 51200, the NVM3 region in the .map file is updated as follows:

![NVM3 memory configuration example](./resources/NVM3_memory_config_example.png)

**NVM3 usage in Si91x:**

Wireless initialization needs to be done before using NVM3 APIs in common flash as NWP M4 communication is required to perform flash writes/erases. sl_net_init() function initializes the specified network interface with the provided configuration, network context, and event handler.

1. After successful wireless initialization, the nvm3_initDefault() API will open the NVM3 instance with default parameters.
2. Any of the default NVM3 parameters can be overridden by updating the corresponding macros in nvm3_default_config.h.
3. In NVM3, data is stored in the form of objects. An object is a combination of a key and data.
4. A key can be an identifier for the data stored in NVM3.
5. After successfully initializing NVM3, objects can be written using nvm3_writeData().
6. Data can be read using nvm3_readData() with the corresponding object key.
7. Objects can also be deleted using nvm3_deleteObject().

**Note:**

1. Wireless initialization is only required for Si91x common flash. For Si91x dual flash, nvm3_initDefault() can be directly called without wireless init.
2. If nvm3_initDefault() is called before wireless initialization on common flash, it may return `SL_STATUS_NVM3_NO_VALID_PAGES` (0x5E) even when the NVM3 region size and linker layout are correct. On SiWx91x SoC, this status can reflect missing NWP-M4 communication rather than corrupted or invalid flash; verify initialization order before treating it as an NVM3 layout problem.
3. NVM3 APIs should not be called from an ISR.
4. For more information about NVM3 usage, refer to [NVM3 - NVM Data Manager](https://docs.silabs.com/gecko-platform/3.1/driver/api/group-nvm3).

### IOSTREAM

This section provides an overview of the IOSTREAM in SiWx917 SoC.

**IOSTREAM:**

The IO Stream module is a software platform component that facilitates input and output operations through stream-based communication. Streams serve as abstractions that provide a consistent method for reading and writing data, independent of the underlying physical communication interface. Within the Silicon Labs wiseconnect SDK, the IO Stream module supports various stream types , including RTT, SWO, UART, debug, and VUART.

**Working of IOSTREAM in Si91x:**

![IOSTREAM in Si91x](./resources/IOSTREAM_diagram.png)

**Procedure 1: Installing from Simplicity Studio**

1. **Launch the Application:**
   - Open Simplicity Studio and navigate to your project.
   - Double-click on the application `.slcp` file in the Project Explorer.

   ![application slcp](./resources/empty_app_slcp.png)

2. **Select Software Components:**
   - In the `.slcp` file, go to the "SOFTWARE COMPONENTS" tab.
   - Enter **IO Stream** in the search bar.
   - Select required IOSTREAM component from the search results and click "Install".

   ![IOSTREAM component install](./resources/IOSTREAM_select_and_install.png)

**Procedure 2: Adding to the Application slcp File**

1. Add the following lines to the application `.slcp` file and launch the project in Simplicity Studio:

   ```yaml
   requires:
     -name: iostream_rtt_si91x

2. For using other IOSTREAM add any of the following ```iostream_swo_si91x``` , ```iostream_vuart_si91x``` , ```iostream_debug_si91x``` .

**Using IOSTREAM for prints:**
1. To use IOSTREAM for printf or DEBUGOUT install component **IO Stream Log**.

  ![IOSTREAM LOG stream select](./resources/IOSTREAM_select_log_stream.png)

2. Select the interface to use for IOSTREAM.

  ![IOSTREAM LOG config](./resources/IOSTREAM_LOG_config.png)  

> **Note:** 
> 1. Ensure that the corresponding IO Stream component for your selected interface is installed.
> 2. **IO Stream Log** does not support UART. To use `printf` or `DEBUGOUT` with UART, please refer to the IO Stream USART example.
> 3. On encrypted SiWx91x SoC boards, **IO Stream RTT** is not supported for readable console or logger output. Use a UART/VCOM stream instead. RTT works as expected on plain (non-encrypted) boards.

**IOSTREAM usage in Si91x:**

1. Use  ```sl_iostream_write(sl_iostream_t *stream,const void *buffer,size_t buffer_length)``` api to write to a IOSTREAM.
2. Use  ```sl_iostream_read(sl_iostream_t *stream,void *buffer,size_t buffer_length,size_t *bytes_read)``` api to read from a IOSTREAM.
3. If multiple IOSTREAM components are installed, **IO Stream Log** can be used for selecting which IOSTREAM to use.

> **Note:**
> 1. For more information on how use above IOSTREAM apis refere to IOSTREAM USART BAREMETAL example.
> 2. **IO Stream VUART** and **IO Stream Debug** have limited support.


### SLEEP-Timer

The Sleep Timer service component is listed in Software Components as **Sleep Timer**. Clock source selection for the Sleep Timer uses **Sleep Timer Clock Selection**, as described under **32 kHz Clock Configurations** above.

#### Understanding the Use of OS-Timer instead of Sleep-Timer in Tick-less Mode 
- When FreeRTOS operates in TICKLESS-MODE (low-power mode), the core enters a sleep state, and the OS runs using the sleep timer service instead of the usual SYSTICK timer. This is because the SYSTICK timer stops functioning when the core is a sleep, while the SYSRTC driver continues to run. The SYSRTC is configured as the wake-up source for the core, meaning it will trigger the core to wake up after the specified time has elapsed.

- Issue with Using Sleep Timer for Software Timers
  - In tickless mode, if software timers are created using the sleep timer (SYSRTC), the OS is unaware of the precise expiration times of these timers. This can cause unexpected wake-ups from sleep, as the SYSRTC, acting as the wake-up source, is not synchronized with the software timer expiration time.
- Solution: Use OS-Timer
  - To avoid conflicts and ensure proper operation, it is recommended to use the OS-TIMER for creating software timers. The OS is aware of the OS-TIMER timeouts, and the OS-TIMER operates based on the sleep timer (SYSRTC). By using the OS-TIMER, the system will be able to manage timer expirations correctly without causing unnecessary wake-ups.

### Watchdog Timer(WDT) Manager 

The Watchdog Timer(WDT) Manager is a crucial component for ensuring the reliability and stability of the system. It helps to recover from unexpected software failures by resetting the system if the software becomes unresponsive. The WDT Manager is specifically meant for system reset recovery and should not be utilized for any other purpose. When interrupts are disabled, make sure to stop the WDT to avoid unintended resets. Once interrupts are re-enabled, restart the WDT to ensure system reliability

#### Key Features
- Programmable timeout intervals.
- Ability to generate system resets
- Interrupt generation before reset for graceful shutdown

> **Note:** <br>
> 1. When the RC clock is used as the source for the LF-FSM, the timeout durations may vary due to the inherent frequency instability of the RC oscillator.<br>
> 2. The minimum WDT timeout that can be set is approximately 1ms.


#### WDT Manager installation and usage for Si91x:

To configure and use the Watchdog Timer Manager, follow these steps:

1. **Launch the Application**:
   - Open Simplicity Studio and navigate to your project.
   - Double-click on the application `.slcp` file in the Project Explorer.

   ![WDT Manager Configuration](./resources/launch_console.png)

2. **Select Software Components**:
   - In the `.slcp` file, go to the "SOFTWARE COMPONENTS" tab.
   - Enter **WDT Manager** in the search bar.
   - Select **WDT Manager** from the search results and click "Install".

   ![WDT Manager Configuration](./resources/WDT_select_and_install.png)

3. **Configure the WDT**:
   - After installation, click on the "Configure" option for the WDT Manager.
   - Set the WDT interrupt time according to your requirements. By default, it is configured for 32 seconds.

   ![WDT Manager Configuration](./resources/WDT_configure.png)

4. **Set the Interrupt Time**:
   - Adjust the interrupt time as needed. If the WDT interrupt is not serviced and the WDT is not restarted, the system will reset after the configured system reset time (default is 4 seconds).

   ![WDT Manager Configuration](./resources/WDT_timer_configuration.png)

#### Recommendations
- The WDT Manager is specifically meant for system reset recovery and should not be utilized for any other purpose. When interrupts are disabled, make sure to stop the WDT to avoid unintended resets. Once interrupts are re-enabled, restart the WDT to ensure system reliability
- It is strongly recommended to use `sl_si91x_soc_nvic_reset()` API for system soft reset rather than the `sl_si91x_soc_soft_reset()` function, since this uses the WDT for soft reset, which is specifically intended for system reset recovery
## Trace and Debug

The SiWx917 integrates trace and debug functions within the ARM Cortex-M4 processor, featuring two output modes supported by the TPIU:
* Clocked mode, using up to 4-bit parallel data output ports
* SWV mode, using single-bit SWV output

> **Note:** A CLK supply is required on the **M4SS_TRACE_CLKIN pin** pin for trace and debug functionalities.

![Trace and Debug Interfaces](./resources/trace_debug_interface.png)

### Serial Wire Viewer (SWV) Support

The SWV provides real-time data trace information from various sources within a Cortex-M4 device. It is transmitted via the **SWO** pin while your system processor continues to run at full speed. Information is available from the ITM and DWT units. SWV data trace is available via the SWO pin. 

**Setup Instructions:**

 - Configure GPIO_12 in mode 8 (MCU_CLK_OUT) and connect it back to GPIO_15 (mode 6, M4SS_TRACE_CLKIN).
 - Ensure that the MCU_CLK_OUT frequency is below 40 MHz for SWO functionality.
 - After configuration, data traces can be viewed using compatible debug probes.

For detailed information, refer to the **SiWx917 MCU HP Clock Architecture > MCUHP_CLK_CONFIG_REG3** in the **SiWx917 Reference Manual**.

### Embedded Trace Macrocell (ETM) Support

The Embedded Trace Macrocell (ETM) enables high-bandwidth instruction tracing through four dedicated trace pins accessible on the 20-pin Cortex debug + ETM connector.
**Setup Instructions:**

 - Configure GPIO_52 to GPIO_57 in mode 6 and GPIO_12 in mode 8 (MCU_CLK_OUT).
 - The MCU_CLK_OUT frequency must be between 40 MHz and 90 MHz for effective instruction tracing.

> **Note:** Ensure that a free-running clock is present on MCU_CLK_OUT (GPIO_12) prior to configuring the trace pins; otherwise, you may encounter **Trace HW not present** error in the IDE.

### VCOM

The virtual COM (VCOM) port is available on the wireless pro kit mainboard (BRD4002B) and supports several functionalities:

**Flash, Erase, and Debug over SWD:**
  * If the ULP UART peripheral is configured, VCOM cannot be used for debug prints because the ULP UART is mapped to the VCOM.
  * To enable both the ULP UART and VCOM, configure the UART1/UART2 instance for debug prints. In this case, a USB-to-TTL converter is required. See the [Console Input](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-soc-mode#enter-the-console-input-for-other-boards) section for the BRD4325 series boards for instructions.
  * If the ULP UART is functioning in the PS2 state, UART1/UART2 cannot be used for debug prints.

> **Note:**
> The `DEBUGOUT` macro is a wrapper for `printf` and is used for debug prints. Since `stdout` is typically line-buffered and most UART terminals expect CRLF (`\r\n`), always end debug messages with `\r\n` so they appear immediately on the terminal.
>
> **Example:**
>
> ```c
> DEBUGOUT("Init OK\r\n");
> ```
>
> **Alternatives:** You can call `fflush(stdout)` after prints

**UART RX and TX:**
  * Use for command line applications and debug prints.
  * In this mode, ULP_GPIO_9 (RX) and ULP_GPIO_11 (TX) will be mapped to the MCU UART.

**Flash Programming in ISP Mode:**
  * In this mode, GPIO_8 (RX) and GPIO_9 (TX) will be mapped to the NWP UART.

**VCOM Disable Procedure:**
  * VCOM can be disabled by following these steps (note that VCOM will reset to enabled upon power cycle of BRD4002B):
    * Step 1: Open "Tools" in Simplicity Studio. Search for "Device Console" and click OK.
    * Step 2: Switch to the "Admin" tab and press Enter. Issue the command `serial vcom ctrl sense deassert`. The VCOM LED on the BRD4002B will turn OFF.

> **Note:** Debug logs from the NWP can be fetched via the NWP UART, which is available on the EXP header's EXP14 (UART_RX) and EXP12 (UART_TX) pins.

### Link Time Optimization

**Link Time Optimization** is a Compiler option that allows the compiler to optimize the code by removing unused functions and variables. When LTO is enabled, the object-file-based approach (file.o) for moving code from Flash to RAM is not supported because the linker can no longer reliably identify and place functions based on source or object file names.
To address this, the latest WiSeConnect releases have been updated to use the Silicon Labs code classifier (function-based approach) for Flash-to-RAM placement. This approach is supported in both LTO and non-LTO builds.
If LTO is enabled in your application, it is recommended to use the latest WiSeConnect release and mark the required functions using the appropriate code placement classifier.
For user-defined functions that need to be placed in RAM, refer to the Silicon Labs Code Placement documentation:
https://docs.silabs.com/gecko-platform/latest/platform-common/code-placement#code-placement

## Appendices

### Appendix A: Preprocessor Macros

#### SLI_SI91X_MCU_ENABLE_RAM_BASED_EXECUTION

Enable this macro to execute selected WiSeConnect SDK files from RAM. This is required to achieve atomicity during the simulataneous access of the flash by both the MCU and NWP.

This is necessary in the following scenarios:
* Wireless de-initialization,
* Firmware update,
* Throughput, and
* Power save

The `SLI_SI91X_MCU_ENABLE_RAM_BASED_EXECUTION` macro will be enabled if the **device_needs_ram_execution** component is present in the example's slcp file. The slcp file can be edited in the example project in Simplicity Studio.

> **Note:** It is recommended you install this component when your application implements one or more of the above scenarios.


#### SLI_SI91X_MCU_4MB_LITE_IMAGE

The current wireless flash image is 1.6 MB. A lite image has been implemented to free up the space for MCU applications.
The Lite configuration is used for 4 MB SoC OPN where 1.3 MB is allocated for the NWP image and approximately 1MB reserved for the M4 image.

The `SLI_SI91X_MCU_4MB_LITE_IMAGE` macro will be enabled if the **lite_image_for_4mb** component is installed.

For low-power M4 sleep states such as PS2, PS3, and PS4, certain files must be run from RAM memory. Refer to [Power manager integration guide](
https://github.com/SiliconLabs/wiseconnect/blob/v4.2.0-content-for-docs/examples/si91x_soc/service/sl_si91x_power_manager_tickless_idle/resources/power_manager_integration_guide/power_manager_integration.pdf) for more details.

### Appendix B: Code Snippets

#### User callback recommendation

Below is an example demonstrating the use of a Mutex mechanism in a GSPI callback when using an RTOS:

```C
  // Example GSPI callback using Mutex
  void GSPI_TransferComplete_Callback(void) {
      // Lock the mutex before accessing shared resources
      xSemaphoreTake(xMutex, portMAX_DELAY);

      // Perform operations on shared resources

      // Release the mutex after operations are complete
      xSemaphoreGive(xMutex);
  }
```

### Appendix C: Custom Sys-Tick Handler

When using the CMSIS_OS2 wrapper for FreeRTOS, the SysTick handler is provided by default. This handler increments the OS ticks with every SysTick interrupt. However, when tickless mode is enabled, the RTOS relies on the Sleep timer, and OS ticks are incremented in the Sleep timer IRQ handler. Thus, simultaneously using the SysTick and Sleep timer can affect the OS ticks.

Recommendation: It is advisable not to use the SysTick while tickless mode is enabled. If it is necessary to use the SysTick, override the default SysTick handler in the CMSIS wrapper. The custom handler should not increment the OS ticks to avoid impacting the tick count.

EX: To hide the SysTick handler in the cmsis_os2.c file, you can implement the following code snippet:

```C
#if (USE_CUSTOM_SYSTICK_HANDLER_IMPLIMENTATION == 0)
  void SysTick_Handler (void) {
  /* Clear overflow flag */
  SysTick->CTRL;

  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    /* Call tick handler */
    xPortSysTickHandler();
  }
}
#endif /* SysTick */
```

### Appendix D: GPIO(31-34) JTAG Pins 

By default, GPIO pins 31-34 are used for JTAG and SWD functions, which are required for debugging and programming. To use these pins as regular GPIOs, call sl_si91x_gpio_driver_enable_pad_selection() to override the default behavior, and then configure the pins using sl_gpio_set_configuration(). The PAD selection number for GPIO pins 31-34 is 9.
The following code snippet illustrates how to configure GPIO pin 32 for GPIO mode:

```C
  // Define a configuration structure for any GPIO pins that are required, specifying the port, pin number, and direction.
  // The following configuration example is for GPIO 32. In this example, SL_SI91X_GPIO_32_PORT corresponds to GPIO pin 32 port and
  // SL_SI91X_GPIO_32_PIN refers to GPIO pin number 32. Follow this representation for other ports and pins.
  static sl_si91x_gpio_pin_config_t sl_gpio_pin_config = { { SL_SI91X_GPIO_32_PORT, SL_SI91X_GPIO_32_PIN }, GPIO_OUTPUT };
  // Pad selection for GPIO 32
  sl_si91x_gpio_driver_enable_pad_selection(9);
  // Configure GPIO pin 32 using driver pin configuration API.
  // When using this API, GPIO mode by default is set as MODE 0. If any other mode is selected for any GPIO, use
  // corresponding API sl_gpio_driver_set_pin_mode() to set the mode.
  sl_gpio_set_configuration(sl_gpio_pin_config);
```

### Appendix E: Millisecond Delay Function (sl_si91x_delay_ms) 

The sl_si91x_delay_ms() function provides a software-based millisecond delay, allowing developers to introduce appropriate pauses into their application's execution. While simple to use, understanding its behavior and potential limitations is crucial for ensuring system stability and predictable timing.

Functionality:

The sl_si91x_delay_ms function halts the processor for a specified duration, measured in milliseconds.

```C
  sl_si91x_delay_ms(100); // Pause execution for 100 milliseconds.
```

### Appendix F: RS485 with UART Combination

When a project includes both RS485-enabled UART0 and UART1 (or vice-versa), the application's data buffers for both UARTs should be defined as uint16_t to properly manage the 9-bit data associated with RS485 communication.

### Appendix G: Exception Handlers

Exception handlers are critical for managing unexpected events and ensuring system stability. Implementing custom exception handlers allows developers to handle specific exceptions and perform necessary actions to maintain system reliability. 

### Appendix H: ULP UART Limitations

The Ultra-Low Power (ULP) UART is optimized for minimal energy consumption but comes with certain limitations that developers need to consider when designing low-power or high-performance applications.

Limitations:

- ULP UART does not support FIFO threshold in both high-performance and low-power modes due to UDMA limitations.
- In high-performance mode, GPDMA is required to use FIFO threshold, but there is currently no software support for this feature.
- Always review the latest SDK and Hardware reference manual for updates or changes.

### Appendix I: Acronyms and Abbreviations

| **Term** | **Description** |
|----------|-----------------|
| AHB (Advanced High-performance Bus) | A bus protocol used in ARM microcontrollers for high-speed data transfer. |
| API (Application Programming Interface) | A set of functions and protocols that allow different software components to communicate. |
| DWT (Data Watchpoint and Trace) | A component in ARM Cortex-M microcontrollers that provides data watchpoint and trace capabilities. |
| ETM (Embedded Trace Macrocell) | A technology that provides instruction trace capabilities for ARM processors. |
| FMC (Flash Memory Controller) | A controller that manages the reading, writing, and erasing of flash memory. |
| FPU (Floating Point Unit) | A part of a computer system specially designed to carry out operations on floating-point numbers. |
| GPIO (General-Purpose Input/Output) | A generic pin on an integrated circuit that can be controlled by software. |
| ISP (In-System Programming) | A method of programming or reprogramming a device's flash memory while it is installed in the end system. |
| ITM (Instrumentation Trace Macrocell) | A component in ARM Cortex-M microcontrollers that provides trace capabilities for debugging. |
| MCU (Microcontroller Unit) | A small computer on a single integrated circuit containing a processor core, memory, and programmable input/output peripherals. |
| NWP (Network Wireless Processor) | A processor dedicated to handling network and wireless communication tasks. |
| OTA (Over-The-Air) | A method of distributing new software updates or configuration settings to devices wirelessly. |
| PLL (Phase-Locked Loop) | A control system that generates a signal with a fixed relation to the phase of a reference signal. |
| PSRAM (Pseudo Static Random Access Memory) | A type of RAM that combines the high density of DRAM with the ease-of-use of SRAM. |
| RC (Resistor-Capacitor) | A type of electronic circuit used for filtering or timing applications. |
| ROM (Read-Only Memory) | Non-volatile memory used to store firmware or software that is rarely changed. |
| RPS (Remote Procedure Call) | A protocol that allows a program to request a service from a program located on another computer in a network. |
| RTOS (Real-Time Operating System) | An operating system designed to serve real-time applications that process data as it comes in. |
| SDK (Software Development Kit) | A collection of software development tools and libraries for creating applications. |
| SDIO (Secure Digital Input Output) | An interface for connecting peripheral devices to a host controller. |
| SPI (Serial Peripheral Interface) | A synchronous serial communication interface used for short-distance communication. |
| SRAM (Static Random Access Memory) | A type of memory that uses bistable latching circuitry to store each bit. |
| SWD (Serial Wire Debug) | A two-pin interface for debugging ARM Cortex-M microcontrollers. |
| SWV (Serial Wire Viewer) | A real-time data trace technology for ARM Cortex-M microcontrollers. |
| TPIU (Trace Port Interface Unit) | A unit that provides real-time trace data from a microcontroller. |
| UART (Universal Asynchronous Receiver-Transmitter) | A hardware communication protocol that uses asynchronous serial communication with configurable speed. |
| VCOM (Virtual COM Port) | A software interface that emulates a physical COM port. |
| XTAL (Crystal Oscillator) | An electronic oscillator circuit that uses the mechanical resonance of a vibrating crystal to create an electrical signal with a precise frequency. |

### Appendix J: Contact Information
For further assistance and support, please contact:

* Silicon Labs Support: [Silicon Labs Support] (https://www.silabs.com/support)
* Sales Inquiries: [Contact Sales] (https://www.silabs.com/about-us/contact-sales)


## References

| **Reference** | **Link** |
|---------------|----------|
| SiWx917 Datasheet | [SiWx917 Datasheet](https://www.silabs.com/documents/public/data-sheets/SiWx917-datasheet.pdf) |
| WiSeConnect SDK Documentation | [WiSeConnect SDK Documentation](http://docs.silabs.com/wiseconnect/latest/) |
| Getting Started with WiSeConnect | [Getting Started](http://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) |
| NVM3 - NVM Data Manager | [NVM3 Documentation](https://docs.silabs.com/gecko-platform/3.1/driver/api/group-nvm3) |
| Third Generation NonVolatile Memory (NVM3) Data Storage | [NVM3 Application Note](https://www.silabs.com/documents/public/application-notes/an1135-using-third-generation-nonvolatile-memory.pdf) |
| Power Manager Integration Guide | [Power Manager Integration Guide](https://github.com/SiliconLabs/wiseconnect/blob/v4.2.0-content-for-docs/examples/si91x_soc/service/sl_si91x_power_manager_tickless_idle/resources/power_manager_integration_guide/power_manager_integration.pdf) |
| SiWx917 Reference Manual | Contact [Silicon Labs Sales](https://www.silabs.com/about-us/contact-sales) for access. |
