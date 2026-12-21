/***************************************************************************/ /**
 * @file sl_utility_log_helper.h
 * @brief Component-scoped logging for the WiSeConnect Utility
 *
 * Compile-time filter: @ref SL_LOG_COMPONENT_UTILITY_COMPILE_LEVEL
 * defaults to @c SL_LOG_CONFIG_LEVEL_COMPILE_TIME.
 *******************************************************************************
 * # License
 * <b>Copyright 2026 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: Zlib
 */

#ifndef SL_UTILITY_LOG_HELPER_H
#define SL_UTILITY_LOG_HELPER_H

#include "sl_log_sdk_component_config.h"

/**
 * @def SL_LOG_COMPONENT_UTILITY_COMPILE_LEVEL
 * @brief Compile-time log filter level for the WiSeConnect Utility component.
 *
 * @details
 * Controls which Utility-component log messages are compiled into the binary.
 * Messages with a severity below this threshold are removed at compile time and
 * have no code-size or runtime cost. Messages at or above this threshold remain
 * in the build and are still subject to the runtime Utility component log level
 * (@c sl_log_utility_component_level).
 *
 * Defaults to @c SL_LOG_CONFIG_LEVEL_COMPILE_TIME (the global SDK compile-time
 * log level). Override this macro in project configuration before including
 * this header if Utility logs need a different compile-time filter than the
 * rest of the SDK.
 */
#ifndef SL_LOG_COMPONENT_UTILITY_COMPILE_LEVEL
#define SL_LOG_COMPONENT_UTILITY_COMPILE_LEVEL SL_LOG_CONFIG_LEVEL_COMPILE_TIME
#endif

/** @cond DO_NOT_INCLUDE_WITH_DOXYGEN */
#define SLI_SDK_LOG_COMPONENT_RUNTIME_LEVEL sl_log_utility_component_level
#define SLI_SDK_LOG_COMPONENT_COMPILE_LEVEL SL_LOG_COMPONENT_UTILITY_COMPILE_LEVEL
/** @endcond */
#include "sli_sdk_component_log_helper.h"

#endif
