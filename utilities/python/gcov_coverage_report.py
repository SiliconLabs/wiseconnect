#!/usr/bin/env python3
"""
Generate a SiWx917 Unity coverage project, build it, optionally flash it, capture GCOV
output from serial, rebuild .gcda files, and generate HTML/XML coverage reports.

Outputs (defaults):
  - Build tree:   --build-dir (or C:/wc_cov/<project>_coverage on Windows when the
                  nested <slcp-dir>/out/<project>_coverage path would exceed MAX_PATH)
  - Reports:      <build-dir>/coverage/coverage_out/coverage.html
  - Serial log:   <build-dir>/coverage/serial_capture.txt
  - gcovr --root: <build-dir> (copied project/SDK sources; do not point at GSDK alone)

Optional coverage filters (not in .slcp — SLCS v8 rejects unknown keys):

  components/.../automation_unit_test/gcov.yml

    projects:
      - project_name: test_adc
        include:
          - sl_si91x_adc.c
          - rsi_adc.c
        exclude:
          - adc_test_main.c

  Plain filenames are expanded to path regexes. They become
  -fprofile-filter-files / -fprofile-exclude-files at build time and
  --filter / --exclude for gcovr report generation.

  When flashing an already-built Studio project (no --slcp/--project), the
  script matches the project against gcov.yml (or a legacy gcov_coverage
  block in an .slcp under --source-root / cwd) for report filters.

Full generate + build + flash + capture + report:

  python utilities/python/gcov_coverage_report.py \
      --slc-exe "C:/path/to/slc-cli.exe" \
      --gsdk-root "C:/path/to/gecko-sdk" \
      --wiseconnect-root "C:/path/to/wiseconnect" \
      --slcp "C:/path/to/wiseconnect/.../automation_unit_test/test_adc.slcp" \
      --board brd4338a \
      --build-dir "C:/wc_cov/test_adc_coverage" \
      --flash \
      --port COM7 \
      --baud 115200 \
      --make-tool "C:/path/to/make.exe" \
      --commander-tool "C:/path/to/commander.exe" \
      --gcov-tool "C:/path/to/arm-none-eabi-gcov.exe" \
      --gcovr-tool "C:/path/to/gcovr.exe" \
      --clean-gcda

Build only:

  python utilities/python/gcov_coverage_report.py \
      --slc-exe "C:/path/to/slc-cli.exe" \
      --gsdk-root "C:/path/to/gecko-sdk" \
      --wiseconnect-root "C:/path/to/wiseconnect" \
      --project test_adc \
      --board brd4338a \
      --build-dir "C:/wc_cov/test_adc_coverage" \
      --make-tool "C:/path/to/make.exe" \
      --build-only

Report from an existing serial capture (no generate/build/flash):

  python utilities/python/gcov_coverage_report.py \
      --input-log "C:/wc_cov/test_adc_coverage/coverage/serial_capture.txt" \
      --build-dir "C:/wc_cov/test_adc_coverage" \
      --slcp "C:/path/to/wiseconnect/.../automation_unit_test/test_adc.slcp" \
      --gsdk-root "C:/path/to/gecko-sdk" \
      --wiseconnect-root "C:/path/to/wiseconnect" \
      --gcov-tool "C:/path/to/arm-none-eabi-gcov.exe" \
      --gcovr-tool "C:/path/to/gcovr.exe" \
      --skip-generate --skip-build --clean-gcda

Requirements:
  - Python package: pyserial (only for --port mode)
  - Host tools in PATH or passed by option: slc, make, commander, gcov, gcovr
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import threading
import time
from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path
import re


COVERAGE_BEGIN_RE = re.compile(r"\{\{coverage begin;([^}]+)\}\}")
COVERAGE_END = "{{coverage end}}"
HEX_BYTE_RE = re.compile(r"\\0x(?:0x)?([0-9A-Fa-f]{2})")
GCOV_COMPILER_FLAGS = ("-fprofile-arcs", "-ftest-coverage")
GCOV_LINKER_FLAGS = ("--coverage",)
ENABLE_TEST_COVERAGE_DEFINE = "ENABLE_TEST_COVERAGE"
UNITY_GCOV_COMPONENT = "test_framework_unity_gcov"
FLASH_IMAGE_EXTENSIONS = (".rps", ".hex", ".s37", ".srec", ".bin")


def repository_root() -> Path:
    return Path(__file__).resolve().parents[3]


def wiseconnect_root() -> Path:
    return Path(__file__).resolve().parents[2]


def automation_unit_test_dir() -> Path:
    return (
        wiseconnect_root()
        / "components"
        / "device"
        / "silabs"
        / "si91x"
        / "mcu"
        / "drivers"
        / "unified_api"
        / "test"
        / "automation_unit_test"
    )


def default_sdk_package_paths(gsdk_root: Path, wiseconnect_package_root: Path) -> list[Path]:
    return [
        gsdk_root / "package" / "base_sdk",
        wiseconnect_package_root,
    ]


@dataclass
class CoverageBlock:
    gcda_name: str
    payload_text: str


@dataclass
class GcovCoverageFilters:
    """File filters from gcov.yml (or a legacy SLCP gcov_coverage block)."""

    include: list[str]
    exclude: list[str]

    @property
    def has_filters(self) -> bool:
        return bool(self.include or self.exclude)


@dataclass
class CoverageReports:
    html_path: Path
    xml_path: Path
    sonarqube_path: Path


@dataclass
class GeneratedProject:
    slcp_path: Path
    coverage_slcp_path: Path
    build_dir: Path
    project_name: str
    makefile_path: Path


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Capture Unity GCOV serial output and generate HTML coverage."
    )
    source_group = parser.add_mutually_exclusive_group()
    source_group.add_argument("--port", help="Serial port, for example COM7.")
    source_group.add_argument(
        "--input-log",
        type=Path,
        help="Existing serial capture text file to parse instead of reading a live serial port.",
    )
    parser.add_argument("--baud", type=int, default=115200, help="Serial baud rate.")
    parser.add_argument(
        "--build-dir",
        type=Path,
        help=(
            "Build directory that contains the generated .gcno/.o files. "
            "Default with --slcp/--project: <slcp-dir>/out/<project>_coverage, "
            "or C:/wc_cov/<project>_coverage on Windows when that nest would exceed MAX_PATH."
        ),
    )
    parser.add_argument(
        "--source-root",
        type=Path,
        help=(
            "Root used by gcovr to decide which files appear in the report. "
            "Default: the coverage --build-dir (copied project/SDK sources). "
            "Do not point this at only the GSDK root or WiseConnect sources will be filtered out."
        ),
    )
    parser.add_argument(
        "--report-root",
        type=Path,
        help=(
            "Directory for serial log and generated HTML/XML. "
            "Default: <build-dir>/coverage."
        ),
    )
    parser.add_argument(
        "--gsdk-root",
        type=Path,
        default=repository_root(),
        help="GSDK/repository root. Default: inferred from this script location.",
    )
    parser.add_argument(
        "--wiseconnect-root",
        type=Path,
        default=wiseconnect_root(),
        help="WiseConnect package root. Default: <gsdk-root>/wiseconnect when running in this repo.",
    )
    parser.add_argument(
        "--sdk-extension",
        "--sdk-extensions",
        dest="sdk_extensions",
        action="append",
        type=Path,
        help=(
            "Path passed to slc as --sdk-extensions for signature trust and generation. "
            "Can be passed multiple times. Default: --wiseconnect-root."
        ),
    )
    project_group = parser.add_mutually_exclusive_group()
    project_group.add_argument(
        "--slcp",
        type=Path,
        help="SLC project file to generate and build before capturing coverage.",
    )
    project_group.add_argument(
        "--project",
        help=(
            "Project name or .slcp stem under the automation_unit_test directory, "
            "for example test_usart."
        ),
    )
    parser.add_argument(
        "--automation-unit-test-dir",
        type=Path,
        help=(
            "Directory containing WiseConnect automation unit test .slcp files. "
            "Default: <wiseconnect-root>/components/device/silabs/si91x/mcu/drivers/unified_api/test/automation_unit_test"
        ),
    )
    parser.add_argument(
        "--sdk-root",
        type=Path,
        help="Path passed to slc as --sdk. Default: --gsdk-root.",
    )
    parser.add_argument(
        "--sdk-package-path",
        action="append",
        type=Path,
        help=(
            "Package path passed to slc as --sdk-package-path. Can be passed multiple times. "
            "Default: package/base_sdk and wiseconnect."
        ),
    )
    parser.add_argument(
        "--slc-tool",
        "--slc-exe",
        dest="slc_tool",
        default="slc",
        help="SLC executable name or absolute path.",
    )
    parser.add_argument(
        "--skip-slc-setup",
        action="store_true",
        help="Skip 'slc configuration' and 'slc signature trust' setup commands before generate.",
    )
    parser.add_argument(
        "--force",
        action="store_true",
        default=True,
        help="Pass --force to 'slc generate' so warnings (for example SDK version mismatches) do not fail generation. Default: enabled.",
    )
    parser.add_argument(
        "--no-force",
        action="store_false",
        dest="force",
        help="Do not pass --force to 'slc generate'.",
    )
    parser.add_argument(
        "--make-tool",
        default="make",
        help="Make executable name or absolute path.",
    )
    parser.add_argument(
        "--board",
        help="Board id passed to SLC generation as --with <board>, for example brd4338a.",
    )
    parser.add_argument(
        "--with",
        dest="with_components",
        action="append",
        default=[],
        help=(
            "Additional SLC --with value, such as a board id. Can be passed multiple times; "
            "comma-separated values are also accepted."
        ),
    )
    parser.add_argument(
        "--without",
        dest="without_components",
        action="append",
        default=[],
        help=(
            "SLC --without value. Can be passed multiple times; comma-separated values are also accepted. "
            "Default for SiWx91x radio boards: opn_config."
        ),
    )
    parser.add_argument(
        "--mainboard",
        default="brd4002a",
        help=(
            "WPK/mainboard id auto-added with SiWx91x radio boards so hardware_board_mainboard resolves. "
            "Default: brd4002a. Pass empty string to disable."
        ),
    )
    parser.add_argument(
        "--jobs",
        type=int,
        default=max(os.cpu_count() or 1, 1),
        help="Parallel make jobs. Default: host CPU count.",
    )
    parser.add_argument(
        "--skip-generate",
        action="store_true",
        help="Skip SLC generation and use the existing --build-dir contents.",
    )
    parser.add_argument(
        "--skip-build",
        action="store_true",
        help="Skip make build after generation.",
    )
    parser.add_argument(
        "--build-only",
        action="store_true",
        help="Generate/build the coverage project and exit without serial capture or report generation.",
    )
    parser.add_argument(
        "--keep-coverage-slcp",
        action="store_true",
        help="Keep the temporary *_coverage.slcp file generated next to the original project.",
    )
    parser.add_argument(
        "--flash-command",
        help=(
            "Optional shell command to flash/run after build and before serial capture. "
            "Placeholders: {build_dir}, {project}, {slcp}."
        ),
    )
    parser.add_argument(
        "--flash",
        action="store_true",
        help="Flash the built image with Simplicity Commander before serial capture.",
    )
    parser.add_argument(
        "--commander-tool",
        default="commander",
        help="Simplicity Commander executable name or absolute path used by --flash.",
    )
    parser.add_argument(
        "--flash-image",
        type=Path,
        help="Image file to flash. Default with --flash: first .rps/.hex/.s37/.srec/.bin found under --build-dir.",
    )
    parser.add_argument(
        "--commander-arg",
        action="append",
        default=[],
        help="Extra argument passed to 'commander flash'. Can be passed multiple times.",
    )
    parser.add_argument(
        "--gcov-tool",
        default="gcov",
        help="gcov executable name or absolute path.",
    )
    parser.add_argument(
        "--gcovr-tool",
        default="gcovr",
        help="gcovr executable name or absolute path.",
    )
    parser.add_argument(
        "--html-title",
        default="SiWx917 GCOV Coverage",
        help="Title shown in the generated HTML report.",
    )
    parser.add_argument(
        "--sonarqube-report",
        type=Path,
        help="Path for the generated SonarQube generic coverage XML. Default: <report-root>/coverage_out/sonarqube.xml",
    )
    parser.add_argument(
        "--capture-timeout",
        type=float,
        default=120.0,
        help="Seconds to wait for the first coverage block when reading serial.",
    )
    parser.add_argument(
        "--idle-timeout",
        type=float,
        default=3.0,
        help="Seconds of inactivity allowed after coverage begins.",
    )
    parser.add_argument(
        "--post-end-wait",
        type=float,
        default=1.0,
        help="Extra quiet period after '{{coverage end}}' is seen before stopping serial capture.",
    )
    parser.add_argument(
        "--clean-gcda",
        action="store_true",
        help="Delete existing .gcda files under --build-dir before writing new ones.",
    )
    parser.add_argument(
        "--keep-gcov-files",
        action="store_true",
        help="Keep generated .gcov files instead of deleting them before the run.",
    )
    parser.add_argument(
        "--gcovr-exclude",
        action="append",
        default=[],
        help="Extra gcovr exclude regex. Can be passed multiple times.",
    )
    parser.add_argument(
        "--gcov-ignore-parse-errors",
        default="all",
        choices=[
            "all",
            "negative_hits.warn",
            "negative_hits.warn_once_per_file",
            "suspicious_hits.warn",
            "suspicious_hits.warn_once_per_file",
        ],
        help="gcovr parse error handling mode. Default: all (needed for arm-none-eabi-gcov quirks).",
    )
    parser.add_argument(
        "--gcov-suspicious-hits-threshold",
        type=int,
        help="Optional gcovr threshold for detecting suspicious hit counts.",
    )
    args = parser.parse_args()
    args.gsdk_root = args.gsdk_root.resolve()
    args.wiseconnect_root = args.wiseconnect_root.resolve()
    args.sdk_root = (args.sdk_root or args.gsdk_root).resolve()
    if args.sdk_extensions is None:
        # Prefer the extension installed under the GSDK; SLC rejects external
        # extension paths as "not valid for the requested SDK" for --extension-path.
        gsdk_extension = args.gsdk_root / "extension" / "wiseconnect"
        if gsdk_extension.is_dir() and (gsdk_extension / "wiseconnect.slce").is_file():
            args.sdk_extensions = [gsdk_extension.resolve()]
        else:
            args.sdk_extensions = [args.wiseconnect_root]
    else:
        args.sdk_extensions = [path.resolve() for path in args.sdk_extensions]
    if args.source_root is not None:
        args.source_root = args.source_root.resolve()
    if args.automation_unit_test_dir is None:
        args.automation_unit_test_dir = (
            args.wiseconnect_root
            / "components"
            / "device"
            / "silabs"
            / "si91x"
            / "mcu"
            / "drivers"
            / "unified_api"
            / "test"
            / "automation_unit_test"
        )
    if not args.build_only and not args.port and not args.input_log:
        parser.error("one of --port or --input-log is required unless --build-only is used")
    if not args.slcp and not args.project and not args.build_dir:
        parser.error("--build-dir is required when --slcp/--project is not used")
    return args


def ensure_tool_exists(tool_name: str) -> None:
    tool_path = Path(tool_name)
    if not tool_path.is_file() and shutil.which(tool_name) is None:
        raise SystemExit(f"Required tool '{tool_name}' was not found in PATH.")


def default_report_root(build_dir: Path, slcp_path: Path | None = None) -> Path:
    """Put reports under the coverage build directory: <build-dir>/coverage/."""
    del slcp_path  # kept for call-site compatibility
    return (build_dir / "coverage").resolve()


def project_name_from_slcp(slcp_path: Path) -> str:
    match = re.search(r"^project_name:\s*([^\s#]+)", slcp_path.read_text(encoding="utf-8"), re.MULTILINE)
    if match:
        return match.group(1).strip().strip("'\"")
    return slcp_path.stem


def resolve_slcp_path(args: argparse.Namespace) -> Path | None:
    if args.slcp:
        return args.slcp.resolve()
    if not args.project:
        return None

    project_name = args.project
    if not project_name.endswith(".slcp"):
        project_name = f"{project_name}.slcp"

    slcp_path = (args.automation_unit_test_dir / project_name).resolve()
    if not slcp_path.exists():
        raise SystemExit(f"SLC project was not found: {slcp_path}")
    return slcp_path


def _normalize_project_key(name: str) -> str:
    """Normalize build/project/.slcp names for matching (e.g. test_adc_coverage → test_adc)."""
    key = name.strip()
    if key.lower().endswith(".slcp"):
        key = key[: -len(".slcp")]
    if key.lower().endswith("_coverage"):
        key = key[: -len("_coverage")]
    return key.lower()


def default_gcov_yml_path() -> Path:
    return automation_unit_test_dir() / "gcov.yml"


def discover_gcov_yml(
    explicit_slcp: Path | None,
    source_root: Path | None,
    build_dir: Path | None,
) -> Path | None:
    """Locate gcov.yml next to the project .slcp / automation_unit_test tree."""
    candidates: list[Path] = []
    if explicit_slcp is not None:
        candidates.append(explicit_slcp.parent / "gcov.yml")
    if source_root is not None:
        candidates.append(source_root / "gcov.yml")
    candidates.append(default_gcov_yml_path())
    candidates.append(Path.cwd() / "gcov.yml")
    if build_dir is not None:
        candidates.append(build_dir / "gcov.yml")
        candidates.append(build_dir.parent / "gcov.yml")
        if build_dir.parent.name.lower() == "out":
            candidates.append(build_dir.parent.parent / "gcov.yml")

    seen: set[Path] = set()
    for path in candidates:
        try:
            resolved = path.resolve()
        except OSError:
            continue
        if resolved in seen:
            continue
        seen.add(resolved)
        if resolved.is_file():
            return resolved
    return None


def discover_gcov_filter_slcp(
    explicit_slcp: Path | None,
    source_root: Path | None,
    build_dir: Path | None,
) -> Path | None:
    """
    Find an .slcp used to resolve project_name for gcov.yml lookup.

    When --slcp/--project is omitted (Studio flash/capture workflow), look next to
    --source-root, cwd, and --build-dir parent for a project .slcp. This is used
    only for report filters / metadata — it does not trigger SLC generate.

    Prefer projects listed in gcov.yml. Fall back to legacy inline gcov_coverage
    blocks. If multiple matches remain, require a unique match against the build
    directory name (e.g. test_sysrtc_coverage → test_sysrtc.slcp).
    """
    if explicit_slcp is not None and explicit_slcp.is_file():
        return explicit_slcp

    search_dirs: list[Path] = []
    if source_root is not None:
        search_dirs.append(source_root)
    search_dirs.append(Path.cwd())
    if build_dir is not None:
        search_dirs.append(build_dir)
        search_dirs.append(build_dir.parent)

    seen: set[Path] = set()
    candidates: list[Path] = []
    for directory in search_dirs:
        try:
            resolved = directory.resolve()
        except OSError:
            continue
        if resolved in seen or not resolved.is_dir():
            continue
        seen.add(resolved)
        for path in sorted(resolved.glob("*.slcp")):
            # Prefer the non-temporary project file over *_coverage.slcp.
            if path.name.endswith("_coverage.slcp"):
                continue
            candidates.append(path)

    gcov_yml = discover_gcov_yml(explicit_slcp, source_root, build_dir)
    yml_projects = set(load_gcov_yml_projects(gcov_yml).keys()) if gcov_yml else set()

    gcov_candidates: list[Path] = []
    for path in candidates:
        project_key = _normalize_project_key(project_name_from_slcp(path))
        stem_key = _normalize_project_key(path.stem)
        if yml_projects and (project_key in yml_projects or stem_key in yml_projects):
            gcov_candidates.append(path)
            continue
        try:
            text = path.read_text(encoding="utf-8")
        except OSError:
            continue
        if "gcov_coverage:" in text:
            gcov_candidates.append(path)

    if not gcov_candidates:
        return None

    if len(gcov_candidates) == 1:
        return gcov_candidates[0]

    match_keys: set[str] = set()
    if build_dir is not None:
        match_keys.add(_normalize_project_key(build_dir.name))
        # Default layout: <slcp-dir>/out/<project>_coverage
        if build_dir.parent.name.lower() == "out":
            match_keys.add(_normalize_project_key(build_dir.name))

    matches: list[Path] = []
    for path in gcov_candidates:
        path_keys = {
            _normalize_project_key(path.stem),
            _normalize_project_key(project_name_from_slcp(path)),
        }
        if match_keys & path_keys:
            matches.append(path)

    if len(matches) == 1:
        return matches[0]

    listed = ", ".join(str(path) for path in gcov_candidates[:12])
    if len(gcov_candidates) > 12:
        listed += f", ... ({len(gcov_candidates)} total)"
    hint = (
        f"Matched build dir {build_dir!s} to {len(matches)} projects."
        if build_dir is not None
        else "No --build-dir name available to disambiguate."
    )
    raise SystemExit(
        "Multiple Unity test projects with gcov filters were found; refusing to "
        f"pick alphabetically. {hint} Pass --slcp/--project to select report filters. "
        f"Candidates: {listed}"
    )


def append_missing_tokens(value: str, required_tokens: tuple[str, ...]) -> str:
    tokens = value.split()
    for token in required_tokens:
        if token not in tokens:
            tokens.append(token)
    return " ".join(tokens)


def is_top_level_yaml_key(line: str) -> bool:
    return bool(line.strip()) and not line.startswith((" ", "\t", "-")) and ":" in line


def find_top_level_block(lines: list[str], key: str) -> tuple[int, int] | None:
    start = None
    for index, line in enumerate(lines):
        if re.match(rf"^{re.escape(key)}:\s*(#.*)?$", line):
            start = index
            break
    if start is None:
        return None

    end = len(lines)
    for index in range(start + 1, len(lines)):
        if is_top_level_yaml_key(lines[index]):
            end = index
            break
    return start, end


def _unquote_yaml_scalar(value: str) -> str:
    value = value.strip()
    if len(value) >= 2 and value[0] == value[-1] and value[0] in "'\"":
        value = value[1:-1]
    # YAML double-quoted strings use \\ for a single backslash in the pattern.
    return value.replace("\\\\", "\\")


def gcov_entry_to_regex(entry: str) -> str:
    """
    Convert a gcov.yml / legacy SLCP gcov_coverage entry to a GCC/gcovr regex.

    Plain filenames (e.g. sl_si91x_adc.c) become .*<escaped-name>$ so path
    prefixes still match. Entries that already look like regexes are kept.
    Bare tokens without regex metacharacters (e.g. test_) become .*token.*.
    """
    entry = entry.strip()
    if not entry:
        return entry
    if re.fullmatch(r"[\w.-]+\.(c|h|cc|cpp|hpp|S)", entry, re.IGNORECASE):
        return f".*{re.escape(entry)}$"
    if re.search(r"[.*+?^${}()|[\]\\]", entry):
        return entry
    return f".*{re.escape(entry)}.*"


def _filters_from_raw_lists(include_raw: list[str], exclude_raw: list[str]) -> GcovCoverageFilters:
    return GcovCoverageFilters(
        include=[gcov_entry_to_regex(item) for item in include_raw if item.strip()],
        exclude=[gcov_entry_to_regex(item) for item in exclude_raw if item.strip()],
    )


def load_gcov_yml_projects(gcov_yml: Path | None) -> dict[str, GcovCoverageFilters]:
    """
    Parse automation_unit_test/gcov.yml into project_name -> filters.

    Expected shape:
      projects:
        - project_name: test_adc
          include:
            - sl_si91x_adc.c
          exclude:
            - adc_test_main.c
    """
    if gcov_yml is None or not gcov_yml.is_file():
        return {}

    lines = gcov_yml.read_text(encoding="utf-8").splitlines()
    projects: dict[str, GcovCoverageFilters] = {}
    in_projects = False
    current_name: str | None = None
    current_include: list[str] = []
    current_exclude: list[str] = []
    current_list: list[str] | None = None

    def commit() -> None:
        nonlocal current_name, current_include, current_exclude, current_list
        if current_name:
            projects[_normalize_project_key(current_name)] = _filters_from_raw_lists(
                current_include, current_exclude
            )
        current_name = None
        current_include = []
        current_exclude = []
        current_list = None

    for line in lines:
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if re.match(r"^projects:\s*(#.*)?$", stripped):
            in_projects = True
            continue
        if not in_projects:
            continue
        if is_top_level_yaml_key(line) and not stripped.startswith("-"):
            # Another top-level key ends the projects block.
            break

        project_match = re.match(r"^-\s+project_name:\s*(.+)$", stripped)
        if project_match:
            commit()
            current_name = _unquote_yaml_scalar(project_match.group(1))
            continue

        if current_name is None:
            continue

        if stripped in ("include:", "exclude:") or stripped.startswith(
            ("include:", "exclude:")
        ):
            key, _, rest = stripped.partition(":")
            current_list = current_include if key == "include" else current_exclude
            rest = rest.strip()
            if rest == "[]":
                current_list.clear()
                current_list = None
            elif rest.startswith("[") and rest.endswith("]"):
                inner = rest[1:-1].strip()
                current_list.clear()
                if inner:
                    for part in inner.split(","):
                        item = _unquote_yaml_scalar(part)
                        if item:
                            current_list.append(item)
                current_list = None
            continue

        if current_list is not None and stripped.startswith("- "):
            item = _unquote_yaml_scalar(stripped[2:])
            if item:
                current_list.append(item)

    commit()
    return projects


def parse_gcov_coverage_from_slcp_block(slcp_path: Path) -> GcovCoverageFilters:
    """Legacy: read optional inline gcov_coverage metadata from an .slcp file."""
    lines = slcp_path.read_text(encoding="utf-8").splitlines()
    block = find_top_level_block(lines, "gcov_coverage")
    if block is None:
        return GcovCoverageFilters(include=[], exclude=[])

    start, end = block
    include: list[str] = []
    exclude: list[str] = []
    current: list[str] | None = None

    for line in lines[start + 1 : end]:
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if stripped == "include:" or stripped.startswith("include:"):
            current = include
            continue
        if stripped == "exclude:" or stripped.startswith("exclude:"):
            current = exclude
            continue
        if current is None:
            continue
        if stripped.startswith("- "):
            pattern = _unquote_yaml_scalar(stripped[2:])
            if pattern:
                current.append(pattern)

    return _filters_from_raw_lists(include, exclude)


def parse_gcov_coverage_from_slcp(slcp_path: Path) -> GcovCoverageFilters:
    """
    Resolve gcov filters for a Unity test project.

    Prefers automation_unit_test/gcov.yml keyed by project_name / .slcp stem.
    Falls back to a legacy inline gcov_coverage block in the .slcp.
    """
    project_keys = {
        _normalize_project_key(project_name_from_slcp(slcp_path)),
        _normalize_project_key(slcp_path.stem),
    }
    gcov_yml = discover_gcov_yml(slcp_path, slcp_path.parent, None)
    projects = load_gcov_yml_projects(gcov_yml)
    for key in project_keys:
        if key in projects:
            return projects[key]
    return parse_gcov_coverage_from_slcp_block(slcp_path)


def gcov_profile_filter_flags(filters: GcovCoverageFilters) -> tuple[str, ...]:
    """Build GCC -fprofile-filter-files / -fprofile-exclude-files flags."""
    flags: list[str] = []

    def makefile_safe(pattern: str) -> str:
        # GNU make expands $X / $; in CFLAGS. Double dollars so the compiler sees $.
        return pattern.replace("$", "$$")

    if filters.include:
        # Quote so Make does not treat ';' as a recipe command separator.
        joined = ";".join(makefile_safe(p) for p in filters.include)
        flags.append(f'-fprofile-filter-files="{joined}"')
    if filters.exclude:
        joined = ";".join(makefile_safe(p) for p in filters.exclude)
        flags.append(f'-fprofile-exclude-files="{joined}"')
    return tuple(flags)


def strip_top_level_yaml_block(text: str, key: str) -> str:
    """Remove a top-level YAML block so SLC does not see Python-only metadata."""
    lines = text.splitlines()
    block = find_top_level_block(lines, key)
    if block is None:
        return text if text.endswith("\n") else text + "\n"
    start, end = block
    del lines[start:end]
    # Drop a blank line left behind at the former block boundary.
    if start < len(lines) and not lines[start].strip():
        del lines[start]
    elif start > 0 and start <= len(lines) and not lines[start - 1].strip():
        # Keep one blank line if present before the next key; nothing else to do.
        pass
    return "\n".join(lines) + "\n"


def ensure_yaml_list_item(text: str, key: str, item: str) -> str:
    if item in text:
        return text

    lines = text.splitlines()
    block = find_top_level_block(lines, key)
    if block is None:
        if lines and lines[-1].strip():
            lines.append("")
        lines.extend([f"{key}:", item])
        return "\n".join(lines) + "\n"

    _, end = block
    lines.insert(end, item)
    return "\n".join(lines) + "\n"


def ensure_toolchain_option(text: str, option: str, required_tokens: tuple[str, ...]) -> str:
    lines = text.splitlines()
    block = find_top_level_block(lines, "toolchain_settings")
    if block is None:
        if lines and lines[-1].strip():
            lines.append("")
        lines.extend(
            [
                "toolchain_settings:",
                f"  - option: {option}",
                f"    value: {' '.join(required_tokens)}",
            ]
        )
        return "\n".join(lines) + "\n"

    start, end = block
    option_line = f"  - option: {option}"
    for index in range(start + 1, end):
        if lines[index].strip() == option_line.strip():
            value_index = None
            for candidate in range(index + 1, end):
                stripped = lines[candidate].strip()
                if stripped.startswith("- option:"):
                    break
                if stripped.startswith("value:"):
                    value_index = candidate
                    break

            if value_index is None:
                lines.insert(index + 1, f"    value: {' '.join(required_tokens)}")
            else:
                prefix, value = lines[value_index].split("value:", 1)
                lines[value_index] = f"{prefix}value: {append_missing_tokens(value.strip(), required_tokens)}"
            return "\n".join(lines) + "\n"

    lines.insert(end, f"    value: {' '.join(required_tokens)}")
    lines.insert(end, f"  - option: {option}")
    return "\n".join(lines) + "\n"


def read_gsdk_version(gsdk_root: Path) -> str | None:
    slcs_path = gsdk_root / "simplicity_sdk.slcs"
    if not slcs_path.is_file():
        return None
    match = re.search(
        r"^sdk_version:\s*([^\s#]+)",
        slcs_path.read_text(encoding="utf-8"),
        re.MULTILINE,
    )
    if not match:
        return None
    return match.group(1).strip().strip("'\"")


def align_slcp_sdk_version(project_text: str, sdk_version: str) -> str:
    """Rewrite the top-level sdk.version so the coverage SLCP matches the active GSDK."""
    lines = project_text.splitlines()
    in_sdk_block = False
    sdk_indent: int | None = None
    for index, line in enumerate(lines):
        stripped = line.lstrip()
        indent = len(line) - len(stripped)
        if re.match(r"^sdk:\s*$", stripped):
            in_sdk_block = True
            sdk_indent = indent
            continue
        if not in_sdk_block:
            continue
        if stripped and sdk_indent is not None and indent <= sdk_indent:
            break
        if re.match(r"^version:\s*", stripped):
            prefix, _ = line.split("version:", 1)
            lines[index] = f"{prefix}version: {sdk_version}"
            return "\n".join(lines) + "\n"
    return project_text if project_text.endswith("\n") else project_text + "\n"


def align_extension_sdk_version(wiseconnect_root: Path, sdk_version: str) -> None:
    """Ensure wiseconnect.slce declares compatibility with the active GSDK version."""
    slce_path = wiseconnect_root / "wiseconnect.slce"
    if not slce_path.is_file():
        return
    original = slce_path.read_text(encoding="utf-8")
    updated = align_slcp_sdk_version(original, sdk_version)
    if updated != original:
        slce_path.write_text(updated, encoding="utf-8")
        print(f"[INFO] Aligned extension SDK version in {slce_path} to {sdk_version}")


def make_coverage_slcp(original_slcp: Path, build_dir: Path, gsdk_root: Path | None = None) -> Path:
    filters = parse_gcov_coverage_from_slcp(original_slcp)
    project_text = original_slcp.read_text(encoding="utf-8")
    # Strip any legacy Python-only metadata so SLC generate does not see unknown keys.
    project_text = strip_top_level_yaml_block(project_text, "gcov_coverage")
    if gsdk_root is not None:
        gsdk_version = read_gsdk_version(gsdk_root)
        if gsdk_version:
            project_text = align_slcp_sdk_version(project_text, gsdk_version)
            print(f"[INFO] Aligned coverage SLCP SDK version to {gsdk_version}")

    compiler_flags = GCOV_COMPILER_FLAGS + gcov_profile_filter_flags(filters)
    if filters.has_filters:
        print(f"[INFO] Applying gcov.yml filters include={filters.include} exclude={filters.exclude}")
        for flag in compiler_flags[len(GCOV_COMPILER_FLAGS) :]:
            print(f"[INFO] Compiler coverage filter: {flag}")

    project_text = ensure_toolchain_option(project_text, "gcc_compiler_option", compiler_flags)
    project_text = ensure_toolchain_option(project_text, "gcc_linker_option", GCOV_LINKER_FLAGS)
    project_text = ensure_yaml_list_item(project_text, "define", f"  - name: {ENABLE_TEST_COVERAGE_DEFINE}")
    project_text = ensure_yaml_list_item(project_text, "component", f"  - id: {UNITY_GCOV_COMPONENT}")

    build_dir.mkdir(parents=True, exist_ok=True)
    coverage_slcp = original_slcp.with_name(f"{original_slcp.stem}_coverage.slcp")
    coverage_slcp.write_text(project_text, encoding="utf-8")
    print(f"[INFO] Wrote coverage SLC project: {coverage_slcp}")
    return coverage_slcp


def expand_with_arguments(with_arguments: list[str]) -> list[str]:
    expanded: list[str] = []
    for item in with_arguments:
        expanded.extend(part.strip() for part in item.split(",") if part.strip())
    return expanded


def run_command(command: list[str], description: str, cwd: Path | None = None) -> None:
    printable = subprocess.list2cmdline([str(part) for part in command])
    print(f"[INFO] {description}: {printable}")

    if os.name == "nt":
        completed = subprocess.run(
            printable,
            cwd=cwd,
            text=True,
            capture_output=True,
            shell=True,
            check=False,
        )
    else:
        completed = subprocess.run(
            [str(part) for part in command],
            cwd=cwd,
            text=True,
            capture_output=True,
            check=False,
        )

    if completed.stdout:
        print(completed.stdout, end="")
    if completed.stderr:
        print(completed.stderr, end="", file=sys.stderr)
    if completed.returncode != 0:
        raise SystemExit(f"{description} failed with exit code {completed.returncode}")


def is_si91x_radio_board(board: str | None) -> bool:
    if not board:
        return False
    return bool(re.match(r"^brd43\d{2}[a-z]?$", board.strip().lower()))


def resolve_with_components(args: argparse.Namespace) -> list[str]:
    """Build the SLC --with list, ensuring radio boards also get a mainboard."""
    with_values: list[str] = []
    if args.board:
        with_values.append(args.board.strip())
    with_values.extend(expand_with_arguments(args.with_components))

    # Deduplicate while preserving order.
    seen: set[str] = set()
    unique: list[str] = []
    for item in with_values:
        key = item.lower()
        if key in seen:
            continue
        seen.add(key)
        unique.append(item)

    mainboard = (args.mainboard or "").strip()
    if (
        mainboard
        and is_si91x_radio_board(args.board)
        and mainboard.lower() not in seen
        and not any(is_si91x_radio_board(item) and item.lower() == mainboard.lower() for item in unique)
    ):
        # Radio boards require hardware_board_mainboard (typically brd4002a).
        unique.append(mainboard)
        print(f"[INFO] Auto-adding mainboard '{mainboard}' for radio board '{args.board}'")

    # Memory config is often recommended but not auto-selected under --force.
    if is_si91x_radio_board(args.board) and "si91x_mem_config_1" not in {item.lower() for item in unique}:
        unique.append("si91x_mem_config_1")
        print("[INFO] Auto-adding 'si91x_mem_config_1' for SiWx91x board generation")

    return unique


def resolve_without_components(args: argparse.Namespace) -> list[str]:
    without_values = expand_with_arguments(args.without_components)
    if is_si91x_radio_board(args.board) and "opn_config" not in {item.lower() for item in without_values}:
        without_values.append("opn_config")
        print("[INFO] Auto-excluding 'opn_config' so generation uses board config instead of OPN")
    return without_values


def board_config_dir(wiseconnect_root: Path, board: str) -> Path:
    return (
        wiseconnect_root
        / "components"
        / "board"
        / "silabs"
        / "config"
        / board.lower()
    )


def apply_board_config_overrides(build_dir: Path, wiseconnect_root: Path, board: str | None) -> None:
    """
    When SLC cannot resolve wiseconnect3_sdk by id, brdXXXX_config overrides fail and the
    chip OPN RTE_Device_917.h is left in place. Copy the selected board's config headers
    into the generated project so builds are not OPN/SoC stubs.
    """
    if not board or not is_si91x_radio_board(board):
        return

    candidates = [
        board_config_dir(wiseconnect_root, board),
        board_config_dir(wiseconnect_root / "extension" / "wiseconnect", board),
    ]
    # Also try sibling wiseconnect roots commonly used in local checkouts.
    for parent in wiseconnect_root.parents:
        candidates.append(board_config_dir(parent / "extension" / "wiseconnect", board))
        candidates.append(board_config_dir(parent / "output" / "wiseconnect", board))
        if parent.name.lower() in {"wiseconnect", "wiseconnect_1"}:
            candidates.append(board_config_dir(parent, board))
            break

    board_dir = next((path for path in candidates if path.is_dir()), None)
    if board_dir is None:
        print(f"[WARN] Board config directory not found for {board}")
        return

    config_dir = build_dir / "config"
    config_dir.mkdir(parents=True, exist_ok=True)

    copied = 0
    for src in board_dir.glob("*.h"):
        shutil.copy2(src, config_dir / src.name)
        copied += 1

    common_config = board_dir.parent / "common_config"
    for name in (
        "sl_si91x_adc_init_channel_1_config.h",
        "sl_si91x_adc_init_channel_2_config.h",
        "sl_si91x_adc_common_config.h",
    ):
        src = common_config / name
        if src.is_file():
            shutil.copy2(src, config_dir / name)
            copied += 1

    rte = config_dir / "RTE_Device_917.h"
    if rte.is_file() and "OPN or SoC project" in rte.read_text(encoding="utf-8", errors="ignore"):
        print(
            f"[WARN] {rte} still looks like an OPN stub after copy; "
            f"check that {board_dir / 'RTE_Device_917.h'} exists"
        )
    else:
        print(f"[INFO] Applied {copied} board config file(s) from {board_dir} -> {config_dir}")


def run_slc_setup(args: argparse.Namespace) -> None:
    if args.skip_slc_setup:
        return

    run_command(
        [
            args.slc_tool,
            "configuration",
            "--sdk",
            str(args.sdk_root),
        ],
        "Configuring SLC SDK",
    )
    run_command(
        [
            args.slc_tool,
            "signature",
            "trust",
            "--sdk",
            str(args.sdk_root),
        ],
        "Trusting SLC SDK signature",
    )

    for sdk_extension in args.sdk_extensions:
        # Prefer extension-path trust (registers the extension under the SDK).
        trust_cmd = [
            args.slc_tool,
            "signature",
            "trust",
            "--sdk",
            str(args.sdk_root),
            "--reload-sdk",
            "--development-trust",
            f"--extension-path={sdk_extension}",
        ]
        try:
            run_command(trust_cmd, "Trusting SLC SDK extension by path")
        except SystemExit:
            # Fall back for older SLC or external extension layouts.
            run_command(
                [
                    args.slc_tool,
                    "signature",
                    "trust",
                    "--sdk",
                    str(args.sdk_root),
                    "--sdk-extensions",
                    str(sdk_extension),
                ],
                "Trusting SLC SDK extension signature",
            )


def slc_generate_command(args: argparse.Namespace, coverage_slcp: Path, build_dir: Path) -> list[str]:
    command = [
        args.slc_tool,
        "generate",
        "--reload-sdk",
    ]
    if args.force:
        command.append("--force")
    command.extend(
        [
            "-np",
            "-cp",
            "-p",
            str(coverage_slcp),
            "-d",
            str(build_dir),
            "--sdk",
            str(args.sdk_root),
            "--toolchain=toolchain_gcc",
            "--output-type=makefile",
        ]
    )

    if args.sdk_package_path:
        package_paths = (
            args.sdk_package_path
        )
        command.append("--sdk-package-path=" + ",".join(str(path.resolve()) for path in package_paths))
    elif args.sdk_extensions:
        # Use --sdk-extensions=path form; space-separated form is less reliable on Windows.
        command.append("--sdk-extensions=" + ",".join(str(path) for path in args.sdk_extensions))

    with_values = resolve_with_components(args)
    if with_values:
        command.extend(["--with", ",".join(with_values)])

    without_values = resolve_without_components(args)
    if without_values:
        command.extend(["--without", ",".join(without_values)])

    return command


def find_makefile(build_dir: Path, project_name: str) -> Path:
    expected = build_dir / f"{project_name}.Makefile"
    if expected.exists():
        return expected

    matches = sorted(build_dir.glob("*.Makefile"))
    if len(matches) == 1:
        return matches[0]
    if not matches:
        raise SystemExit(f"No generated Makefile found in {build_dir}")
    raise SystemExit(f"Multiple Makefiles found in {build_dir}; pass a more specific --build-dir or clean it first.")


def generate_and_build_project(args: argparse.Namespace, slcp_path: Path, build_dir: Path) -> GeneratedProject:
    project_name = project_name_from_slcp(slcp_path)
    coverage_slcp = slcp_path

    if not args.skip_generate:
        run_slc_setup(args)
        gsdk_version = read_gsdk_version(args.gsdk_root)
        if gsdk_version:
            for extension_root in args.sdk_extensions:
                align_extension_sdk_version(extension_root, gsdk_version)
            align_extension_sdk_version(args.wiseconnect_root, gsdk_version)
        if build_dir.exists():
            print(f"[INFO] Cleaning previous generate output: {build_dir}")
            shutil.rmtree(build_dir)
        coverage_slcp = make_coverage_slcp(slcp_path, build_dir, gsdk_root=args.gsdk_root)
        run_command(slc_generate_command(args, coverage_slcp, build_dir), "Generating SLC coverage project")
        # Board config overrides often fail when SLC cannot resolve wiseconnect3_sdk by id;
        # apply the selected board's headers so the project is not left as OPN/SoC stubs.
        apply_board_config_overrides(
            build_dir,
            args.sdk_extensions[0] if args.sdk_extensions else args.wiseconnect_root,
            args.board,
        )
        if not args.keep_coverage_slcp:
            coverage_slcp.unlink(missing_ok=True)
            print(f"[INFO] Removed temporary coverage SLC project: {coverage_slcp}")

    makefile_path = find_makefile(build_dir, project_name)

    if not args.skip_build:
        run_command(
            [
                args.make_tool,
                f"-j{args.jobs}",
                "-C",
                str(build_dir),
                "-f",
                makefile_path.name,
            ],
            "Building SLC coverage project",
        )

    return GeneratedProject(
        slcp_path=slcp_path,
        coverage_slcp_path=coverage_slcp,
        build_dir=build_dir,
        project_name=project_name,
        makefile_path=makefile_path,
    )


def find_flash_image(build_dir: Path) -> Path:
    for extension in FLASH_IMAGE_EXTENSIONS:
        matches = sorted(build_dir.rglob(f"*{extension}"))
        if matches:
            image = matches[0]
            if len(matches) > 1:
                print(f"[INFO] Multiple {extension} images found; using {image}")
            return image
    raise SystemExit(
        f"No flash image found under {build_dir}. "
        f"Expected one of: {', '.join(FLASH_IMAGE_EXTENSIONS)}"
    )


def run_flash_command(args: argparse.Namespace, generated_project: GeneratedProject | None) -> None:
    if not args.flash_command and not args.flash and not args.flash_image:
        return

    if generated_project is None:
        build_dir = args.build_dir.resolve()
        project_name = build_dir.name
        slcp_path = Path("")
    else:
        build_dir = generated_project.build_dir
        project_name = generated_project.project_name
        slcp_path = generated_project.slcp_path

    if args.flash_command:
        command = args.flash_command.format(
            build_dir=build_dir,
            project=project_name,
            slcp=slcp_path,
        )
        print(f"[INFO] Flash command: {command}")
        completed = subprocess.run(command, shell=True, text=True, capture_output=True, check=False)
        if completed.stdout:
            print(completed.stdout, end="")
        if completed.stderr:
            print(completed.stderr, end="", file=sys.stderr)
        if completed.returncode != 0:
            raise SystemExit(f"Flash command failed with exit code {completed.returncode}")
        return

    ensure_tool_exists(args.commander_tool)
    flash_image = args.flash_image.resolve() if args.flash_image else find_flash_image(build_dir)
    run_command(
        [
            args.commander_tool,
            "flash",
            str(flash_image),
            *args.commander_arg,
        ],
        "Flashing built coverage image",
    )


def capture_serial_text(
    args: argparse.Namespace,
    on_port_open: Callable[[], None] | None = None,
) -> bytes:
    """Open the serial port, optionally flash/run work, then wait for coverage markers.

    When *on_port_open* is provided (typically flash), it runs in a background thread
    immediately after the port is open so ``{{coverage begin;...}}`` emitted during
    or right after flash/reset is not missed.
    """
    try:
        import serial  # type: ignore
    except ImportError as exc:
        raise SystemExit("pyserial is required for --port mode. Install it with: pip install pyserial") from exc

    port = serial.Serial(args.port, args.baud, timeout=0.1)
    print(f"[INFO] Listening on {args.port} @ {args.baud} baud")
    print("[INFO] Waiting for coverage stream...")

    start_time = time.monotonic()
    last_data_time = start_time
    coverage_started = False
    coverage_ended = False
    buffer = bytearray()
    background_error: list[BaseException] = []
    background_thread: threading.Thread | None = None

    if on_port_open is not None:

        def _run_on_port_open() -> None:
            try:
                on_port_open()
            except BaseException as exc:  # noqa: BLE001 - surface in capture loop
                background_error.append(exc)

        background_thread = threading.Thread(
            target=_run_on_port_open,
            name="gcov-flash-after-serial-open",
            daemon=True,
        )
        background_thread.start()
        print("[INFO] Serial port open; starting flash while watching for '{{coverage begin;...}}'")

    try:
        while True:
            if background_error:
                raise SystemExit(f"Flash/setup after serial open failed: {background_error[0]}") from background_error[0]

            chunk = port.read(4096)
            now = time.monotonic()

            if chunk:
                buffer.extend(chunk)
                last_data_time = now

                if not coverage_started and b"{{coverage begin;" in buffer:
                    coverage_started = True
                    print("[INFO] Coverage stream detected")

                if coverage_started and b"{{coverage end}}" in buffer:
                    coverage_ended = True

            if not coverage_started:
                if now - start_time > args.capture_timeout:
                    raise SystemExit(
                        f"Timed out after {args.capture_timeout}s waiting for '{{coverage begin;...}}' on serial."
                    )
                continue

            if coverage_ended and (now - last_data_time) >= args.post_end_wait:
                print("[INFO] Coverage stream completed")
                break

            if (now - last_data_time) >= args.idle_timeout:
                if coverage_ended:
                    break
                raise SystemExit(
                    f"Serial capture went idle for {args.idle_timeout}s before '{{coverage end}}' was received."
                )
    finally:
        if background_thread is not None and background_thread.is_alive():
            background_thread.join(timeout=max(args.capture_timeout, 30.0))
        port.close()

    if background_error:
        raise SystemExit(f"Flash/setup after serial open failed: {background_error[0]}") from background_error[0]

    return bytes(buffer)


def read_capture_text(input_log: Path) -> bytes:
    if not input_log.exists():
        raise SystemExit(f"Input log file not found: {input_log}")
    return input_log.read_bytes()


def decode_capture_text(raw_capture: bytes) -> str:
    return raw_capture.decode("latin1", errors="replace")


def extract_coverage_blocks(serial_text: str) -> list[CoverageBlock]:
    starts = list(COVERAGE_BEGIN_RE.finditer(serial_text))
    if not starts:
        raise SystemExit("No coverage blocks were found in the serial capture.")

    final_end = serial_text.find(COVERAGE_END, starts[0].end())
    if final_end == -1:
        raise SystemExit("Coverage start marker was found, but '{{coverage end}}' was missing.")

    blocks: list[CoverageBlock] = []
    for index, match in enumerate(starts):
        data_start = match.end()
        data_end = starts[index + 1].start() if index + 1 < len(starts) else final_end
        blocks.append(CoverageBlock(gcda_name=match.group(1).strip(), payload_text=serial_text[data_start:data_end]))

    return blocks


def decode_payload(payload_text: str) -> bytes:
    byte_tokens = HEX_BYTE_RE.findall(payload_text)
    if not byte_tokens:
        raise ValueError("No escaped hex bytes were found inside a coverage block.")
    return bytes(int(token, 16) for token in byte_tokens)


def strip_drive_or_root(path_text: str) -> str:
    normalized = path_text.replace("\\", "/").lstrip("/")
    if len(normalized) >= 2 and normalized[1] == ":":
        normalized = normalized[2:].lstrip("/")
    return normalized


def resolve_gcda_path(build_dir: Path, gcda_name: str) -> Path:
    raw = gcda_name.strip().replace("\\", "/")
    candidate = Path(raw)

    search_candidates: list[Path] = []
    if candidate.is_absolute():
        search_candidates.append(candidate)
    else:
        search_candidates.append(build_dir / candidate)
        search_candidates.append(build_dir / strip_drive_or_root(raw))

    for path in search_candidates:
        gcno_path = path.with_suffix(".gcno")
        if gcno_path.exists():
            return path

    gcno_name = Path(raw).with_suffix(".gcno").name
    matches = list(build_dir.rglob(gcno_name))
    if matches:
        return matches[0].with_suffix(".gcda")

    return build_dir / Path(raw).name


def clean_previous_coverage(build_dir: Path, keep_gcov_files: bool) -> None:
    if not build_dir.is_dir():
        return
    for gcda_path in build_dir.rglob("*.gcda"):
        gcda_path.unlink(missing_ok=True)
    if not keep_gcov_files:
        for gcov_path in build_dir.rglob("*.gcov"):
            gcov_path.unlink(missing_ok=True)


def write_gcda_files(build_dir: Path, blocks: list[CoverageBlock]) -> list[Path]:
    written_paths: list[Path] = []

    for block in blocks:
        data = decode_payload(block.payload_text)
        gcda_path = resolve_gcda_path(build_dir, block.gcda_name)
        gcda_path.parent.mkdir(parents=True, exist_ok=True)
        gcda_path.write_bytes(data)
        written_paths.append(gcda_path)
        print(f"[INFO] Wrote {gcda_path}")

    return written_paths


def run_gcov(gcda_paths: list[Path], gcov_tool: str) -> None:
    # Remove stale .gcov next to targets so gcovr does not reuse empty Runs:0 files.
    for gcda_path in gcda_paths:
        for stale in gcda_path.parent.glob("*.gcov"):
            stale.unlink(missing_ok=True)

    seen: set[Path] = set()
    for gcda_path in gcda_paths:
        object_candidate = gcda_path.with_suffix(".o")
        gcno_candidate = gcda_path.with_suffix(".gcno")

        if object_candidate.exists():
            target = object_candidate
        elif gcno_candidate.exists():
            target = gcno_candidate
        else:
            raise SystemExit(f"Could not find matching .o or .gcno for {gcda_path}")

        if target in seen:
            continue
        seen.add(target)

        print(f"[INFO] Running gcov for {target}")
        result = subprocess.run(
            [gcov_tool, target.name],
            cwd=target.parent,
            text=True,
            capture_output=True,
            check=False,
        )
        if result.returncode != 0:
            raise SystemExit(
                f"gcov failed for {target}\nSTDOUT:\n{result.stdout}\nSTDERR:\n{result.stderr}"
            )


def run_gcovr(
    build_dir: Path,
    source_root: Path,
    report_root: Path,
    gcovr_tool: str,
    gcov_tool: str,
    html_title: str,
    excludes: list[str],
    sonarqube_report: Path | None,
    gcov_ignore_parse_errors: str | None,
    gcov_suspicious_hits_threshold: int | None,
    includes: list[str] | None = None,
) -> CoverageReports:
    coverage_out = report_root / "coverage_out"
    coverage_out.mkdir(parents=True, exist_ok=True)

    html_path = coverage_out / "coverage.html"
    xml_path = coverage_out / "coverage.xml"
    sonarqube_path = sonarqube_report.resolve() if sonarqube_report else coverage_out / "sonarqube.xml"

    # gcovr on Windows fails to spawn gcov when the path uses backslashes.
    gcov_executable = gcov_tool.replace("\\", "/") if Path(gcov_tool).is_file() else gcov_tool

    # Drop stale/empty .gcov stubs (e.g. from running gcov in the object dir without sources).
    for stale in build_dir.rglob("*.gcov"):
        stale.unlink(missing_ok=True)

    command = [
        gcovr_tool,
        str(build_dir),
        "--root",
        str(source_root),
        "--object-directory",
        str(build_dir),
        "--gcov-executable",
        gcov_executable,
        "--html-details",
        str(html_path),
        "--html-title",
        html_title,
        "--xml",
        str(xml_path),
        "--sonarqube",
        str(sonarqube_path),
    ]

    if gcov_ignore_parse_errors:
        command.extend(["--gcov-ignore-parse-errors", gcov_ignore_parse_errors])

    if gcov_suspicious_hits_threshold is not None:
        command.extend(["--gcov-suspicious-hits-threshold", str(gcov_suspicious_hits_threshold)])

    for include in includes or []:
        command.extend(["--filter", include])

    for exclude in excludes:
        command.extend(["--exclude", exclude])

    print("[INFO] Running gcovr to generate HTML report")
    result = subprocess.run(command, text=True, capture_output=True, check=False)
    if result.returncode != 0:
        raise SystemExit(
            f"gcovr failed\nSTDOUT:\n{result.stdout}\nSTDERR:\n{result.stderr}"
        )

    return CoverageReports(
        html_path=html_path,
        xml_path=xml_path,
        sonarqube_path=sonarqube_path,
    )


WINDOWS_MAX_SOURCE_PATH = 240
# Extra path length reserved for sources copied under the coverage project
# (SDK tree + deep component nests + long filenames). Not tied to any one file.
_MAX_RELATIVE_SOURCE_PATH_LEN = 180


def estimated_max_source_path_length(build_dir: Path) -> int:
    """Estimate longest absolute source path under build_dir on Windows."""
    build_len = len(str(build_dir.resolve()).replace("\\", "/"))
    if build_dir.is_dir():
        longest_rel = 0
        for pattern in ("*.c", "*.h", "*.S", "*.cpp", "*.cc"):
            for path in build_dir.rglob(pattern):
                try:
                    rel_len = len(path.relative_to(build_dir).as_posix()) + 1
                except ValueError:
                    continue
                if rel_len > longest_rel:
                    longest_rel = rel_len
        if longest_rel:
            return build_len + longest_rel
    return build_len + _MAX_RELATIVE_SOURCE_PATH_LEN


def default_coverage_build_dir(slcp_path: Path, project_name: str) -> Path:
    """
    Prefer <slcp-dir>/out/<project>_coverage, but on Windows that nest is often longer
    than MAX_PATH once wiseconnect sources are copied, which makes arm-none-eabi-gcc
    report 'No such file or directory' for files that exist. Fall back to C:/wc_cov/...
    """
    nested = (slcp_path.parent / "out" / f"{project_name}_coverage").resolve()
    if os.name == "nt" and estimated_max_source_path_length(nested) > WINDOWS_MAX_SOURCE_PATH:
        short = Path("C:/wc_cov") / f"{project_name}_coverage"
        print(
            f"[INFO] Default build path would exceed Windows MAX_PATH "
            f"(~{estimated_max_source_path_length(nested)} chars); using {short}"
        )
        return short
    return nested


def ensure_build_dir_path_budget(build_dir: Path) -> None:
    estimated = estimated_max_source_path_length(build_dir)
    if os.name == "nt" and estimated > WINDOWS_MAX_SOURCE_PATH:
        print(
            f"[WARN] Build dir may exceed Windows MAX_PATH (~{estimated} chars): {build_dir}\n"
            f"       Prefer a short --build-dir such as C:/wc_cov/{build_dir.name}"
        )


def main() -> int:
    args = parse_args()

    # Explicit --slcp/--project drives SLC generate/build. Filter metadata may also
    # come from an auto-discovered .slcp when using a Studio flash/capture workflow.
    generate_slcp_path = resolve_slcp_path(args)
    if generate_slcp_path and not generate_slcp_path.exists():
        raise SystemExit(f"SLC project was not found: {generate_slcp_path}")

    if args.build_dir:
        build_dir = args.build_dir.resolve()
        ensure_build_dir_path_budget(build_dir)
    elif generate_slcp_path:
        project_name = project_name_from_slcp(generate_slcp_path)
        build_dir = default_coverage_build_dir(generate_slcp_path, project_name)
    else:
        raise SystemExit("--build-dir is required when --slcp/--project is not used")

    # Copied coverage projects keep sources under --build-dir; rooting gcovr at GSDK
    # alone filters everything out and produces an empty HTML report.
    source_root = args.source_root.resolve() if args.source_root is not None else build_dir
    report_root = (
        args.report_root.resolve()
        if args.report_root
        else default_report_root(build_dir, slcp_path=generate_slcp_path)
    )
    report_root.mkdir(parents=True, exist_ok=True)
    print(f"[INFO] Build directory: {build_dir}")
    print(f"[INFO] gcovr source root: {source_root}")
    print(f"[INFO] Coverage report root: {report_root}")

    filter_slcp_path = discover_gcov_filter_slcp(
        explicit_slcp=generate_slcp_path,
        source_root=source_root if args.source_root is not None else None,
        build_dir=build_dir,
    )
    if filter_slcp_path is not None and generate_slcp_path is None:
        print(f"[INFO] Using project {filter_slcp_path.name} for gcov.yml filter lookup")

    generated_project: GeneratedProject | None = None
    if generate_slcp_path:
        if not args.skip_generate:
            ensure_tool_exists(args.slc_tool)
        if not args.skip_build:
            ensure_tool_exists(args.make_tool)
        generated_project = generate_and_build_project(args, generate_slcp_path, build_dir)
        build_dir = generated_project.build_dir

    if args.build_only:
        print(f"[INFO] Build-only requested. Build directory: {build_dir}")
        return 0

    ensure_tool_exists(args.gcov_tool)
    ensure_tool_exists(args.gcovr_tool)

    if args.clean_gcda:
        print(f"[INFO] Cleaning old .gcda files under {build_dir}")
        clean_previous_coverage(build_dir, keep_gcov_files=args.keep_gcov_files)

    will_flash = bool(args.flash_command or args.flash or args.flash_image)

    if args.port:
        # Open serial first, then flash so coverage begin during/after reset is captured.
        on_port_open = (
            (lambda: run_flash_command(args, generated_project)) if will_flash else None
        )
        raw_capture = capture_serial_text(args, on_port_open=on_port_open)
    else:
        if will_flash:
            run_flash_command(args, generated_project)
        raw_capture = read_capture_text(args.input_log.resolve())

    # SLC generate into --build-dir can wipe <build-dir>/coverage; recreate before write.
    if not args.report_root:
        report_root = default_report_root(build_dir, slcp_path=generate_slcp_path)
    report_root.mkdir(parents=True, exist_ok=True)

    serial_log_path = report_root / "serial_capture.txt"
    serial_log_path.write_bytes(raw_capture)
    print(f"[INFO] Saved serial capture to {serial_log_path}")

    serial_text = decode_capture_text(raw_capture)
    blocks = extract_coverage_blocks(serial_text)
    print(f"[INFO] Found {len(blocks)} coverage block(s)")

    write_gcda_files(build_dir, blocks)
    # Let gcovr invoke gcov with correct working directories for copied sources.

    slcp_filters = (
        parse_gcov_coverage_from_slcp(filter_slcp_path)
        if filter_slcp_path is not None
        else GcovCoverageFilters(include=[], exclude=[])
    )
    gcovr_excludes = list(dict.fromkeys([*slcp_filters.exclude, *args.gcovr_exclude]))
    if slcp_filters.has_filters:
        print(
            f"[INFO] gcovr filters from gcov.yml include={slcp_filters.include} "
            f"exclude={gcovr_excludes}"
        )

    reports = run_gcovr(
        build_dir=build_dir,
        source_root=source_root,
        report_root=report_root,
        gcovr_tool=args.gcovr_tool,
        gcov_tool=args.gcov_tool,
        html_title=args.html_title,
        excludes=gcovr_excludes,
        sonarqube_report=args.sonarqube_report,
        gcov_ignore_parse_errors=args.gcov_ignore_parse_errors,
        gcov_suspicious_hits_threshold=args.gcov_suspicious_hits_threshold,
        includes=slcp_filters.include,
    )

    print(f"[INFO] HTML report created: {reports.html_path}")
    print(f"[INFO] Cobertura XML report created: {reports.xml_path}")
    print(f"[INFO] SonarQube XML report created: {reports.sonarqube_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
