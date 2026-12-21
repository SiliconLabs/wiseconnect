# Migrating from WiSeConnect™ SDK v4.1.x to v4.2.0

## Table of Contents

- [Overview](#overview)
- [Migration Steps](#migration-steps)
  - [Enable Log Output on VCOM UART](#enable-log-output-on-vcom-uart)

## Overview

This guide shows you how to update an existing application using the WiSeConnect™ SDK extension v4.1.0, v4.1.1, or v4.1.2 to v4.2.0.

A few component-level changes are made in v4.2.0 as compared to v4.1.x, primarily to align the logging subsystem with the standard Simplicity SDK I/O Stream infrastructure. Migration might require the components in the existing application `.slcp` to be updated.

## Migration Steps

To convert a WiSeConnect SDK extension v4.1.x application to a v4.2.0 application:

1. Open your existing application project in Simplicity Studio.

2. In the `.slcp` file of the project, update the components as described in the sections that follow.

### Enable Log Output on VCOM UART

**Note**: The following element applies to system-on-chip (SoC) mode on SiWx91x.

- Starting from the v4.2.0 release, the log backend used by `si91x_log_backend_uart` has been changed to the formatted I/O Stream backend in sl_si91x_ps3_state and psram_driver_example sample apps. As a result, after upgrading, log prints may no longer appear on the on-board Virtual COM Port (VCOM) by default.

  > **Note**: If your application was using `si91x_log_backend_uart` as the log backend in v4.1.x, add the following components to the `component:` section of your `.slcp` to restore log output on VCOM.

  ```yaml
  component:
    # ... existing components ...
    - id: iostream_si91x
    - id: iostream_retarget_stdio
    - id: iostream_uart_si91x
      instance:
        - vcom
  ```

  | **Component**                           | **Purpose**                                                                                   |
  |-----------------------------------------|-----------------------------------------------------------------------------------------------|
  | `iostream_si91x`                        | SiWx91x I/O Stream console.                                                                   |
  | `iostream_retarget_stdio`               | Routes C-library stdio (`printf`, etc.) through the I/O Stream console.                       |
  | `iostream_uart_si91x` (instance `vcom`) | I/O Stream UART transport bound to the on-board VCOM USART. The `instance: [vcom]` entry is required. |

  Refer to the shipped reference example at `extension/examples/si91x_soc/mcu_powerstate/sl_si91x_ps3_state/sl_si91x_ps3_state.slcp` for the canonical configuration.
