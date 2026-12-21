# API Replacement Tool for WiSeConnect

This Python script automatically scans source files in the WiSeConnect codebase and replaces deprecated APIs/structures with their new equivalents based on a configuration file. It also automatically adds missing header includes when replacements are made.

## Features

- **Automated API Replacement**: Scans and replaces deprecated APIs, functions, macros, structures, and enums
- **Automatic Include Management**: Automatically adds missing header includes when replacements are made
- **SLCP File Support**: Extracts source and include files from `.slcp` project files
- **Configurable Rules**: JSON-based configuration with file path tracking
- **Dry Run Mode**: Preview changes before applying them
- **In-Place Editing**: Modifies files directly without creating backups
- **Detailed Reporting**: Generates comprehensive reports with header file information
- **Pattern Matching**: Supports whole-word matching and case sensitivity options
- **Error Handling**: Robust error handling with detailed error reporting

## Installation

The script requires Python 3.6+ and uses the following modules:

**Standard Library:**
- `os`
- `re`
- `json`
- `argparse`
- `pathlib`
- `dataclasses`
- `datetime`
- `typing`

**Third-Party (install with pip if not available):**
- `yaml` (PyYAML) - For parsing `.slcp` files
  ```bash
  pip install PyYAML
  ```

## Usage

### Basic Usage

```bash
# Run with default configuration (auto-discovers .slcp files)
python api_replacement_tool.py

# Dry run to see what would be changed
python api_replacement_tool.py --dry-run

# Verbose output
python api_replacement_tool.py --verbose

# Process files from specific .slcp file
python api_replacement_tool.py --slcp-file project.slcp
```

### Advanced Usage

```bash
# Use custom configuration file
python api_replacement_tool.py --config my_mappings.json

# Process specific directory (auto-finds .slcp in directory)
python api_replacement_tool.py --root-dir /path/to/project --verbose

# Use explicit .slcp file with custom directory
python api_replacement_tool.py --root-dir /path/to/project --slcp-file project.slcp

# Include additional file patterns (fallback if no .slcp found)
python api_replacement_tool.py --include-pattern "*.c" --include-pattern "*.h"

# Generate detailed report
python api_replacement_tool.py --report replacement_report.txt

# Combined: dry-run with verbose and report
python api_replacement_tool.py --dry-run --verbose --report preview.txt
```

### Command Line Options

- `--config FILE`: Path to configuration file (default: `api_mappings.json`)
- `--dry-run`: Show what would be changed without making changes
- `--verbose`: Enable verbose output (shows file discovery and include additions)
- `--slcp-file FILE`: Path to `.slcp` file to extract source/include files from
- `--include-pattern PATTERN`: Additional file pattern to include (fallback if no .slcp found, can be used multiple times)
- `--root-dir DIR`: Root directory to search for app files or .slcp file (default: current directory)
- `--report FILE`: Output file for detailed report

## Configuration File

The tool uses a JSON configuration file (`api_mappings.json` by default) to define replacement rules. Each rule specifies:

```json
{
  "deprecated": "old_api_name",
  "replacement": "new_api_name",
  "type": "function|struct|enum",
  "case_sensitive": true,
  "whole_word": true,
  "file": "path/to/header/file.h"
}
```

### Rule Properties

- **deprecated**: The old API/structure name to replace
- **replacement**: The new API/structure name (can be `null` if API is just removed)
- **type**: Type of the item being replaced (`function`, `struct`, `enum`)
- **case_sensitive**: Whether the replacement should be case-sensitive (default: `true`)
- **whole_word**: Whether to match whole words only (default: `true`)
- **file**: File path where the replacement API/structure is defined (used for automatic include management)

### Example Configuration

```json
{
  "description": "API Replacement Configuration for WiSeConnect (derived from SL_DEPRECATED_API_WISECONNECT_4_0)",
  "version": "2.0",
  "replacements": [
    {
      "deprecated": "sl_wifi_get_wireless_info",
      "replacement": "sl_wifi_get_interface_info",
      "type": "function",
      "case_sensitive": true,
      "whole_word": true,
      "file": "components/protocol/wifi/inc/sl_wifi.h"
    },
    {
      "deprecated": "sl_si91x_band_mode_t",
      "replacement": "sl_wifi_band_mode_t",
      "type": "enum",
      "case_sensitive": true,
      "whole_word": true,
      "file": "components/protocol/wifi/inc/sl_wifi_constants.h"
    },
    {
      "deprecated": "sl_si91x_get_saved_firmware_status",
      "replacement": "sl_wifi_get_saved_firmware_status",
      "type": "function",
      "case_sensitive": true,
      "whole_word": true,
      "file": "components/protocol/wifi/inc/sl_wifi_callback_framework.h"
    }
  ]
}
```

## File Processing

The tool uses the following strategies to find files to process:

### 1. SLCP File Parsing (Primary Method)

When a `.slcp` file is found or specified:
- **Source Files**: Extracts all files from the `source` field in the `.slcp` file
- **Include Files**: Extracts all files from the `include` field (including nested `file_list` entries)
- Files are resolved relative to the `.slcp` file location
- Source files are printed to console for debugging

### 2. Pattern Matching (Fallback)

If no `.slcp` file is found, falls back to pattern matching:
- Default patterns: `app.c`, `app.h`
- Searches only in the root directory (not subdirectories)
- Additional patterns can be specified using `--include-pattern`

### Example SLCP Structure

```yaml
source:
  - path: demo.c
  - path: wifi_commands.c
include:
  - path: .
    file_list:
      - path: app.h
  - path: config
    file_list:
      - path: ble_config.h
```

All files from `source` and `include` fields will be processed.

## Automatic Include Management

When a replacement is made, the tool:
1. **Tracks header files**: Extracts header filename from the `file` field in replacement rules
2. **Checks existing includes**: Scans the file for existing `#include` statements
3. **Adds missing includes**: Automatically adds `#include` statements for headers that are not already included
4. **Smart formatting**: Uses angle brackets `<>` for system headers (paths with `/inc/`) and quotes `""` for others
5. **Includes only filename**: Adds just the header filename (e.g., `sl_wifi.h`) not the full path

### Example Include Addition

If a file uses `sl_wifi_get_wireless_info` (deprecated) and it gets replaced:
- Replacement made: `sl_wifi_get_wireless_info` → `sl_wifi_get_interface_info`
- Header check: `sl_wifi.h` not included
- Include added: `#include <sl_wifi.h>` (after existing includes)

## Output and Reporting

The tool provides:

1. **Console Output**: Real-time progress, source file discovery, and include additions
2. **Detailed Report**: Comprehensive report with header file information
3. **Statistics**: Count of files processed, changed, and replacements made
4. **Error Reporting**: Detailed error messages for any issues encountered

### Report Format

```
API Replacement Tool Report
==================================================
Generated: 2024-01-15 14:30:25
Configuration: api_mappings.json

Statistics:
  Files processed: 25
  Files changed: 8
  Total replacements: 45
  Errors: 0

Replacement Details:
------------------------------

File: examples/snippets/wlan/tcp_client/app.c
  Line 45: sl_wifi_get_wireless_info -> sl_wifi_get_interface_info
    Header file: sl_wifi.h
    Full path: components/protocol/wifi/inc/sl_wifi.h
    Original: sl_status_t status = sl_wifi_get_wireless_info(&info);
    Modified: sl_status_t status = sl_wifi_get_interface_info(&info);
```

## Safety Features

1. **Dry Run Mode**: Test changes without modifying files (shows what would be changed and what includes would be added)
2. **In-Place Editing**: Direct file modification without backups (review changes with `--dry-run` first)
3. **Error Handling**: Graceful handling of file access, YAML parsing, and configuration errors
4. **Validation**: Checks for valid configuration files and rules
5. **File Existence Checks**: Verifies files exist before processing
6. **Header Deduplication**: Prevents duplicate includes from being added

## Best Practices

1. **Always run in dry-run mode first** (`--dry-run --verbose`) to review all changes
2. **Use version control** to track changes (git commit before running, review diff after)
3. **Test on a small subset** of files before processing the entire codebase
4. **Review the generated report** to ensure all changes and includes are correct
5. **Verify .slcp file** contains the correct source/include files before running
6. **Update configuration** as new deprecated APIs are identified

## Troubleshooting

### Common Issues

1. **Configuration file not found**: Ensure `api_mappings.json` exists in the current directory or use `--config`
2. **YAML parsing errors**: Install PyYAML with `pip install PyYAML` if you see import errors
3. **SLCP file not found**: The tool falls back to pattern matching if no `.slcp` file is found
4. **Permission errors**: Ensure write permissions for the target directory
5. **Encoding issues**: The tool handles UTF-8 encoding with error recovery
6. **Pattern matching**: Use `whole_word: false` for partial matches (update config manually)
7. **Include conflicts**: The tool checks for existing includes before adding, but review manually if needed

### Debug Mode

Use `--verbose` flag to see detailed processing information:

```bash
python api_replacement_tool.py --verbose --dry-run
```

## Examples

### Example 1: Basic Replacement with SLCP

```bash
# Preview changes (auto-discovers .slcp in current directory)
python api_replacement_tool.py --dry-run --verbose

# Apply changes
python api_replacement_tool.py --verbose
```

### Example 2: Using Explicit SLCP File

```bash
# Process files from specific .slcp file
python api_replacement_tool.py --slcp-file project.slcp --dry-run --verbose

# Apply changes
python api_replacement_tool.py --slcp-file project.slcp --verbose
```

### Example 3: Custom Configuration

```bash
# Use custom configuration
python api_replacement_tool.py --config my_custom_mappings.json --dry-run
```

### Example 4: Specific Directory with SLCP

```bash
# Process project directory (auto-finds .slcp)
python api_replacement_tool.py --root-dir examples/snippets/wlan/station_ping --verbose

# Or specify explicit .slcp file
python api_replacement_tool.py --root-dir examples/snippets/wlan/station_ping \
    --slcp-file wifi_station_ping_soc.slcp --verbose
```

### Example 5: Generate Report

```bash
# Generate detailed report with preview
python api_replacement_tool.py --dry-run --report api_replacement_report.txt --verbose

# Generate report after applying changes
python api_replacement_tool.py --report api_replacement_report.txt --verbose
```

## Contributing

To add new replacement rules:

1. Edit the `api_mappings.json` file
2. Add new rules to the `replacements` array
3. Test with `--dry-run` mode
4. Apply changes when satisfied

## License

This tool is provided as part of the WiSeConnect SDK and follows the same licensing terms.


