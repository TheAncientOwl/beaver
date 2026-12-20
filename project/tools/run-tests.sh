#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="${ROOT}/build"
DO_CONFIGURE=false
DO_BUILD=true
LABEL=""
LIST_ONLY=false
TARGETS=()
TEST_NAMES=()

usage() {
    cat <<'EOF'
Usage: project/tools/run-tests.sh [options] [test-name ...]

Build and run CTest tests by exact test name. Multiple names are combined as an OR filter.
With no test names or label, runs every configured CTest test.

Options:
      --no-build          Run tests without building
  -b, --build             Build (default target; default behavior)
  -t, --target <target>   Build a specific target (repeatable)
  -c, --configure         Configure the build directory before running
  -d, --dir <directory>   Build directory (default: <repo>/build)
  -l, --label <label>     Run tests having this CTest label
  -n, --list              List tests instead of running them
  -h, --help              Show this help

Examples:
  project/tools/run-tests.sh BeaverApplicationMathTest.CalculatesPercentage
  project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationMathTest.ZeroTotalReturnsZero
  project/tools/run-tests.sh
  project/tools/run-tests.sh --list
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -b|--build)
            DO_BUILD=true
            shift
            ;;
        --no-build)
            DO_BUILD=false
            shift
            ;;
        -t|--target)
            [[ $# -ge 2 ]] || { echo "Missing target for $1" >&2; exit 2; }
            DO_BUILD=true
            TARGETS+=("$2")
            shift 2
            ;;
        -c|--configure)
            DO_CONFIGURE=true
            shift
            ;;
        -d|--dir)
            [[ $# -ge 2 ]] || { echo "Missing directory for $1" >&2; exit 2; }
            if [[ "$2" = /* ]]; then
                BUILD_DIR="$2"
            else
                BUILD_DIR="${ROOT}/$2"
            fi
            shift 2
            ;;
        -l|--label)
            [[ $# -ge 2 ]] || { echo "Missing label for $1" >&2; exit 2; }
            LABEL="$2"
            shift 2
            ;;
        -n|--list)
            LIST_ONLY=true
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        -*)
            echo "Unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
        *)
            TEST_NAMES+=("$1")
            shift
            ;;
    esac
done

if [[ "$DO_CONFIGURE" == false && ! -f "${BUILD_DIR}/CMakeCache.txt" ]]; then
    DO_CONFIGURE=true
fi

if [[ "$DO_CONFIGURE" == true ]]; then
    if command -v ninja >/dev/null 2>&1; then
        cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Debug
    else
        cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Debug
    fi
fi

if [[ "$DO_BUILD" == true ]]; then
    if [[ ${#TARGETS[@]} -eq 0 ]]; then
        cmake --build "$BUILD_DIR"
    else
        for target in "${TARGETS[@]}"; do
            cmake --build "$BUILD_DIR" --target "$target"
        done
    fi
fi

if [[ "$LIST_ONLY" == true ]]; then
    ctest --test-dir "$BUILD_DIR" -N
    exit 0
fi

CTEST_ARGS=(--test-dir "$BUILD_DIR" --output-on-failure)

if [[ -n "$LABEL" ]]; then
    CTEST_ARGS+=(-L "$LABEL")
fi

if [[ ${#TEST_NAMES[@]} -gt 0 ]]; then
    escape_regex() {
        printf '%s' "$1" | sed 's/[][\\.^$*+?(){}|]/\\&/g'
    }

    REGEX="^("
    for i in "${!TEST_NAMES[@]}"; do
        [[ $i -eq 0 ]] || REGEX+="|"
        REGEX+="$(escape_regex "${TEST_NAMES[$i]}")"
    done
    REGEX+=")$"
    CTEST_ARGS+=(-R "$REGEX")
elif [[ -z "$LABEL" && ${#TARGETS[@]} -gt 0 ]]; then
    REGEX="("
    for i in "${!TARGETS[@]}"; do
        [[ $i -eq 0 ]] || REGEX+="|"
        target="${TARGETS[$i]}"
        if [[ "$target" == "unit_tests__beaver_application" ]]; then
            REGEX+="^Beaver"
        elif [[ "$target" =~ regex_tags__v([0-9]+)_sqlite_storage ]]; then
            REGEX+="Text_RegexTags_V${BASH_REMATCH[1]}_SQLiteStorageTest"
        elif [[ "$target" == test__beaver_logs_plugin__text__regex_tags__v* ]]; then
            target_version="${target##*__v}"
            target_version="${target_version%%_*}"
            REGEX+="Text_RegexTags_V${target_version}_LogsPluginWrapper"
        elif [[ "$target" =~ regex_tags__v([0-9]+) ]]; then
            REGEX+="(Text_RegexTags_V${BASH_REMATCH[1]}|RegexTags_V${BASH_REMATCH[1]}|V${BASH_REMATCH[1]}_)"
        else
            REGEX+="$target"
        fi
    done
    REGEX+=")"
    CTEST_ARGS+=(-R "$REGEX")
fi

ctest "${CTEST_ARGS[@]}"
