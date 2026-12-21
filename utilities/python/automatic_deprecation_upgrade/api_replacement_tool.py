#!/usr/bin/env python3
"""
API Replacement Tool for WiSeConnect Codebase

This script scans app.c and app.h files for deprecated APIs/structures
and replaces them with their new equivalents based on configuration.

Usage:
    python api_replacement_tool.py [options]

Options:
    --config FILE     Path to configuration file (default: api_mappings.json)
    --dry-run         Show what would be changed without making changes
    --verbose         Enable verbose output
    --include-pattern PATTERN  Additional file pattern to include (default: app.c, app.h)
"""

import os
import re
import json
import yaml
import argparse
from pathlib import Path
from typing import Dict, List, Tuple, Optional, Set
from dataclasses import dataclass
from datetime import datetime


@dataclass
class ReplacementRule:
    """Represents a single API replacement rule"""
    deprecated: str
    replacement: str
    type: str  # 'function', 'macro', 'struct', 'include', 'variable'
    case_sensitive: bool = True
    whole_word: bool = True
    file: Optional[str] = None  # File path where the replacement is defined


@dataclass
class ReplacementResult:
    """Result of a replacement operation"""
    file_path: str
    line_number: int
    original_line: str
    new_line: str
    rule: ReplacementRule
    success: bool
    error_message: str = ""
    replacement_file: Optional[str] = None  # File path from the rule where replacement is defined
    header_file: Optional[str] = None  # Extracted header file name from replacement_file path


class APIReplacementTool:
    """Main class for API replacement operations"""
    
    def __init__(self, config_file: str = "api_mappings.json", verbose: bool = False):
        self.config_file = config_file
        self.verbose = verbose
        self.rules: List[ReplacementRule] = []
        self.results: List[ReplacementResult] = []
        self.stats = {
            'files_processed': 0,
            'files_changed': 0,
            'total_replacements': 0,
            'errors': 0
        }
        
    def load_config(self) -> bool:
        """Load replacement rules from configuration file"""
        try:
            with open(self.config_file, 'r', encoding='utf-8') as f:
                config = json.load(f)
                
            self.rules = []
            for rule_data in config.get('replacements', []):
                # Handle file field if present, default to None if not
                rule_data_with_defaults = {
                    'deprecated': rule_data.get('deprecated', ''),
                    'replacement': rule_data.get('replacement', ''),
                    'type': rule_data.get('type', 'function'),
                    'case_sensitive': rule_data.get('case_sensitive', True),
                    'whole_word': rule_data.get('whole_word', True),
                    'file': rule_data.get('file', None)
                }
                rule = ReplacementRule(**rule_data_with_defaults)
                self.rules.append(rule)
                
            if self.verbose:
                print(f"Loaded {len(self.rules)} replacement rules from {self.config_file}")
            return True
            
        except Exception as e:
            print(f"Error loading configuration: {e}")
            return False
    
    
    def find_app_files(self, root_dir: str, include_patterns: List[str] = None, slcp_file: Optional[str] = None) -> List[str]:
        """Find files from .slcp file source and include fields, or fallback to pattern matching
        
        Args:
            root_dir: Root directory to search for slcp file or files
            include_patterns: Fallback patterns if no slcp file found (default: ["app.c", "app.h"])
            slcp_file: Optional path to .slcp file. If None, searches for .slcp in root_dir
            
        Returns:
            List of file paths to process
        """
        app_files = []
        root_path = Path(root_dir)
        
        # Try to find and parse .slcp file
        slcp_path = None
        if slcp_file:
            slcp_path = Path(slcp_file)
        else:
            # Search for .slcp file in root_dir
            slcp_files = list(root_path.glob("*.slcp"))
            if slcp_files:
                slcp_path = slcp_files[0]
                if self.verbose:
                    print(f"Found .slcp file: {slcp_path}")
        
        if slcp_path and slcp_path.exists():
            try:
                with open(slcp_path, 'r', encoding='utf-8') as f:
                    slcp_data = yaml.safe_load(f)
                
                if not isinstance(slcp_data, dict):
                    if self.verbose:
                        print(f"Warning: Invalid .slcp file format, falling back to pattern matching")
                else:
                    slcp_dir = slcp_path.parent
                    
                    # Extract source files
                    source_files = []
                    if 'source' in slcp_data and isinstance(slcp_data['source'], list):
                        for source_item in slcp_data['source']:
                            if isinstance(source_item, dict) and 'path' in source_item:
                                source_path = source_item['path']
                                full_path = (slcp_dir / source_path).resolve()
                                if full_path.exists() and full_path.is_file():
                                    source_files.append(str(full_path))
                    
                    # Extract include files
                    include_files = []
                    if 'include' in slcp_data and isinstance(slcp_data['include'], list):
                        for include_item in slcp_data['include']:
                            if isinstance(include_item, dict):
                                # Get the base path for this include entry
                                include_base_path = include_item.get('path', '.')
                                include_base = (slcp_dir / include_base_path).resolve()
                                
                                # Get file_list if present
                                if 'file_list' in include_item and isinstance(include_item['file_list'], list):
                                    for file_item in include_item['file_list']:
                                        if isinstance(file_item, dict) and 'path' in file_item:
                                            file_path = file_item['path']
                                            full_path = (include_base / file_path).resolve()
                                            if full_path.exists() and full_path.is_file():
                                                include_files.append(str(full_path))
                    
                    # Print source files for debugging
                    if source_files:
                        print(f"\nSource files from .slcp:")
                        for src_file in source_files:
                            print(f"  {src_file}")
                    
                    # Combine source and include files
                    app_files = source_files + include_files
                    
                    if self.verbose:
                        print(f"Found {len(source_files)} source files and {len(include_files)} include files from .slcp")
                        if include_files:
                            print(f"Include files from .slcp:")
                            for inc_file in include_files:
                                print(f"  {inc_file}")
                    
                    if app_files:
                        return app_files
                    else:
                        if self.verbose:
                            print("Warning: No files found in .slcp source/include fields, falling back to pattern matching")
            
            except yaml.YAMLError as e:
                print(f"Error parsing .slcp file {slcp_path}: {e}")
            except Exception as e:
                print(f"Error reading .slcp file {slcp_path}: {e}")
        
        # Fallback to pattern matching
        if include_patterns is None:
            include_patterns = ["app.c", "app.h"]
        
        if self.verbose:
            print(f"Using fallback pattern matching with patterns: {include_patterns}")
        
        # Only scan files directly in the root directory, not subdirectories
        for pattern in include_patterns:
            for file_path in root_path.glob(pattern):
                if file_path.is_file():
                    app_files.append(str(file_path))
        
        if self.verbose:
            print(f"Found {len(app_files)} app files to process")
        
        return app_files
    
    def process_file(self, file_path: str, dry_run: bool = False) -> List[ReplacementResult]:
        """Process a single file for API replacements"""
        file_results = []
        
        try:
            with open(file_path, 'r', encoding='utf-8', errors='ignore') as f:
                content = f.read()
                lines = content.splitlines()
            
            modified_lines = lines.copy()
            file_changed = False
            
            # Extract included header files
            included_headers = self._extract_includes(lines)
            needed_headers = {}  # Track header files needed: {header_name: file_path}
            
            for rule in self.rules:
                for line_num, line in enumerate(lines):
                    if self._should_replace_line(line, rule):
                        new_line = self._replace_in_line(line, rule)
                        if new_line != line:
                            modified_lines[line_num] = new_line
                            file_changed = True
                            
                            # Extract header file name from file path
                            header_file = None
                            if rule.file:
                                header_file = os.path.basename(rule.file)
                                # Track if this header file needs to be included
                                if header_file not in included_headers:
                                    needed_headers[header_file] = rule.file
                            
                            result = ReplacementResult(
                                file_path=file_path,
                                line_number=line_num + 1,
                                original_line=line,
                                new_line=new_line,
                                rule=rule,
                                success=True,
                                replacement_file=rule.file,
                                header_file=header_file
                            )
                            file_results.append(result)
                            
                            if self.verbose:
                                if header_file:
                                    file_info = f" (from {header_file})"
                                elif rule.file:
                                    file_info = f" (from {rule.file})"
                                else:
                                    file_info = ""
                                print(f"  Line {line_num + 1}: {rule.deprecated} -> {rule.replacement}{file_info}")
            
            # Add missing header includes if needed
            if needed_headers:
                if not dry_run:
                    modified_lines, includes_added = self._add_includes(modified_lines, needed_headers)
                    if includes_added:
                        file_changed = True
                else:
                    # In dry-run mode, just report what would be added
                    includes_added = True
                
                if includes_added and self.verbose:
                    for header in needed_headers.keys():
                        action = "Would add include" if dry_run else "Added include"
                        print(f"  {action}: {header}")
            
            if file_changed and not dry_run:
                # Write modified content directly to file (no backup)
                with open(file_path, 'w', encoding='utf-8') as f:
                    f.write('\n'.join(modified_lines) + '\n')
                    
                self.stats['files_changed'] += 1
                self.stats['total_replacements'] += len(file_results)
            
            self.stats['files_processed'] += 1
            
        except Exception as e:
            error_result = ReplacementResult(
                file_path=file_path,
                line_number=0,
                original_line="",
                new_line="",
                rule=ReplacementRule(deprecated="", replacement="", type="function", file=None),
                success=False,
                error_message=str(e),
                replacement_file=None,
                header_file=None
            )
            file_results.append(error_result)
            self.stats['errors'] += 1
            
        return file_results
    
    def _should_replace_line(self, line: str, rule: ReplacementRule) -> bool:
        """Determine if a line should be processed for replacement"""
        # Skip comments and strings in certain contexts
        stripped = line.strip()
        if stripped.startswith('//') or stripped.startswith('/*'):
            return False
            
        # Check if the deprecated pattern exists in the line
        flags = 0 if rule.case_sensitive else re.IGNORECASE
        pattern = rule.deprecated
        
        if rule.whole_word:
            pattern = r'\b' + re.escape(pattern) + r'\b'
            
        return bool(re.search(pattern, line, flags))
    
    def _replace_in_line(self, line: str, rule: ReplacementRule) -> str:
        """Replace deprecated API with new API in a line"""
        flags = 0 if rule.case_sensitive else re.IGNORECASE
        pattern = rule.deprecated
        
        if rule.whole_word:
            pattern = r'\b' + re.escape(pattern) + r'\b'
            
        return re.sub(pattern, rule.replacement, line, flags=flags)
    
    def _extract_includes(self, lines: List[str]) -> set:
        """Extract all included header file names from the file"""
        included_headers = set()
        include_pattern = re.compile(r'#include\s+[<"]([^>"]+)[>"]')
        
        for line in lines:
            match = include_pattern.search(line)
            if match:
                header_name = os.path.basename(match.group(1))
                included_headers.add(header_name)
        
        return included_headers
    
    def _find_include_insertion_point(self, lines: List[str]) -> int:
        """Find the best position to insert new include statements"""
        # Look for the end of existing includes (typically after last #include)
        last_include = -1
        last_preprocessor = -1
        
        for i, line in enumerate(lines):
            stripped = line.strip()
            if stripped.startswith('#include'):
                last_include = i
                last_preprocessor = i
            elif stripped.startswith('#'):
                # Other preprocessor directives (but not #include)
                if not stripped.startswith('#include'):
                    last_preprocessor = i
        
        # Insert after the last include, or after last preprocessor directive
        # If no includes found, look for typical file header patterns
        if last_include >= 0:
            return last_include + 1
        elif last_preprocessor >= 0:
            return last_preprocessor + 1
        else:
            # Find first non-comment, non-empty line after initial comments
            for i, line in enumerate(lines):
                stripped = line.strip()
                if stripped and not stripped.startswith('//') and not stripped.startswith('/*'):
                    # Check if it's a function/struct definition - insert before it
                    if not any(keyword in stripped for keyword in ['typedef', 'struct', 'enum', 'static', 'extern']):
                        return i
            # Default to line 0 if we can't find a good spot
            return 0
    
    def _determine_include_format(self, header_file: str, replacement_file_path: str) -> str:
        """Determine whether to use angle brackets or quotes for include
        
        Args:
            header_file: Just the header filename (e.g., "sl_wifi.h")
            replacement_file_path: Full path to the header file (for determining format)
            
        Returns:
            Include statement with just the header filename
        """
        if replacement_file_path:
            # Check if it's a system/include path (typically uses angle brackets)
            # System paths often contain 'inc' or are in standard include locations
            if '/inc/' in replacement_file_path or '\\inc\\' in replacement_file_path:
                # Use angle brackets with just the header file name
                return f'#include <{header_file}>'
            # Otherwise use quotes with just the header file name
            return f'#include "{header_file}"'
        else:
            # Default to angle brackets for standard headers
            return f'#include <{header_file}>'
    
    def _add_includes(self, lines: List[str], needed_headers: Dict[str, str]) -> Tuple[List[str], bool]:
        """Add missing header includes to the file
        
        Args:
            lines: Current file lines
            needed_headers: Dictionary mapping header filename to full file path
            
        Returns:
            Tuple of (modified lines, whether includes were added)
        """
        if not needed_headers:
            return lines, False
        
        # Sort headers for consistent ordering
        sorted_headers = sorted(needed_headers.keys())
        
        # Find insertion point
        insert_pos = self._find_include_insertion_point(lines)
        
        # Generate include statements
        include_statements = []
        for header in sorted_headers:
            # Determine the include format based on the replacement file path
            include_stmt = self._determine_include_format(header, needed_headers[header])
            include_statements.append(include_stmt)
        
        # Insert the includes
        new_lines = lines[:insert_pos] + include_statements + lines[insert_pos:]
        
        return new_lines, True
    
    def generate_report(self, output_file: str = None) -> str:
        """Generate a detailed report of all replacements"""
        report_lines = [
            "API Replacement Tool Report",
            "=" * 50,
            f"Generated: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}",
            f"Configuration: {self.config_file}",
            "",
            "Statistics:",
            f"  Files processed: {self.stats['files_processed']}",
            f"  Files changed: {self.stats['files_changed']}",
            f"  Total replacements: {self.stats['total_replacements']}",
            f"  Errors: {self.stats['errors']}",
            "",
            "Replacement Details:",
            "-" * 30
        ]
        
        # Group results by file
        by_file = {}
        for result in self.results:
            if result.file_path not in by_file:
                by_file[result.file_path] = []
            by_file[result.file_path].append(result)
        
        for file_path, results in by_file.items():
            report_lines.append(f"\nFile: {file_path}")
            for result in results:
                if result.success:
                    report_lines.append(f"  Line {result.line_number}: {result.rule.deprecated} -> {result.rule.replacement}")
                    if result.header_file:
                        report_lines.append(f"    Header file: {result.header_file}")
                    if result.replacement_file:
                        report_lines.append(f"    Full path: {result.replacement_file}")
                    report_lines.append(f"    Original: {result.original_line.strip()}")
                    report_lines.append(f"    Modified: {result.new_line.strip()}")
                else:
                    report_lines.append(f"  ERROR: {result.error_message}")
        
        report_content = '\n'.join(report_lines)
        
        if output_file:
            with open(output_file, 'w', encoding='utf-8') as f:
                f.write(report_content)
            print(f"Report saved to: {output_file}")
        
        return report_content
    
    def run(self, root_dir: str, dry_run: bool = False, 
            include_patterns: List[str] = None, slcp_file: Optional[str] = None) -> bool:
        """Run the API replacement tool"""
        if not self.load_config():
            return False
        
        app_files = self.find_app_files(root_dir, include_patterns, slcp_file)
        if not app_files:
            print("No app files found to process")
            return False
        
        print(f"Processing {len(app_files)} files...")
        if dry_run:
            print("DRY RUN MODE - No files will be modified")
        
        for file_path in app_files:
            if self.verbose:
                print(f"Processing: {file_path}")
            
            file_results = self.process_file(file_path, dry_run)
            self.results.extend(file_results)
        
        # Generate and display report
        report = self.generate_report()
        print("\n" + report)
        
        return self.stats['errors'] == 0


def main():
    """Main entry point"""
    parser = argparse.ArgumentParser(
        description="API Replacement Tool for WiSeConnect Codebase",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__
    )
    
    parser.add_argument('--config', default='api_mappings.json',
                       help='Path to configuration file (default: api_mappings.json)')
    parser.add_argument('--dry-run', action='store_true',
                       help='Show what would be changed without making changes')
    parser.add_argument('--verbose', action='store_true',
                       help='Enable verbose output')
    parser.add_argument('--include-pattern', action='append', default=[],
                       help='Additional file pattern to include (can be used multiple times)')
    parser.add_argument('--root-dir', default='.',
                       help='Root directory to search for app files (default: current directory)')
    parser.add_argument('--slcp-file', help='Path to .slcp file to extract source/include files from')
    parser.add_argument('--report', help='Output file for detailed report')
    
    args = parser.parse_args()
    
    # Set default include patterns if none specified
    include_patterns = args.include_pattern if args.include_pattern else ['app.c', 'app.h']
    
    # Create and run the tool
    tool = APIReplacementTool(args.config, args.verbose)
    
    success = tool.run(
        root_dir=args.root_dir,
        dry_run=args.dry_run,
        include_patterns=include_patterns,
        slcp_file=args.slcp_file
    )
    
    if args.report:
        tool.generate_report(args.report)
    
    return 0 if success else 1


if __name__ == '__main__':
    exit(main())


