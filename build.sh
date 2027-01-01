#!/usr/bin/env bash
# Build CHDK for a selected camera, run the host unit tests, and produce the
# release zip (or DISKBOOT.BIN with --fir).
#
# Run from anywhere; this script chdirs to the repository root.
#
# Usage:
#   ./build.sh <platform> [options]
#   ./build.sh --platform <platform> [options]
#
# Options:
#   -p, --platform <cam>     camera platform, e.g. m6
#   -s, --platformsub <fw>   firmware subfolder (optional if only one exists)
#       --no-regen           skip regenerating stubs/code_gen/firmware CRC
#       --fir                build only bin/DISKBOOT.BIN (no release zips)
#   -j, --jobs [N]           parallel jobs (default: nproc)
#   -q, --quiet              log build output, keep test results visible (default)
#   -v, --verbose            stream full build output
#   -h, --help               show this help
#
# Environment overrides:
#   PLATFORM / PLATFORMSUB   default camera and firmware (command line wins)
#   JOBS                     parallel jobs (default: nproc)
#   CAPSTONE_TOOLS_INC       default -I/usr/include/capstone
#   CAPSTONE_TOOLS_LINK      default -lcapstone
#   MAKE                     default make
#   BUILD_LOG                default bin/<platform>-<sub>-build.log

set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR" && pwd)
cd "$ROOT"

PLATFORM=${PLATFORM:-}
PLATFORMSUB=${PLATFORMSUB:-}
JOBS=${JOBS:-}
CAPSTONE_INC=${CAPSTONE_TOOLS_INC:--I/usr/include/capstone}
CAPSTONE_LINK=${CAPSTONE_TOOLS_LINK:--lcapstone}
MAKE=${MAKE:-make}

MODE=firzipsubcomplete
REGEN=1
QUIET=1
SHOW_TIME=0

now_ms() {
    local v
    v=$(date +%s%3N 2>/dev/null)
    case "$v" in
        *[!0-9]*|"") v=$(( $(date +%s) * 1000 )) ;;
    esac
    echo "$v"
}

START_MS=$(now_ms)

print_elapsed() {
    if [ "$SHOW_TIME" -eq 1 ]; then
        local end_ms elapsed_ms
        end_ms=$(now_ms)
        elapsed_ms=$((end_ms - START_MS))
        printf '**** Total time: %d.%03ds\n' $((elapsed_ms / 1000)) $((elapsed_ms % 1000))
    fi
}
trap print_elapsed EXIT

usage() {
    cat <<'EOF'
Usage: ./build.sh <platform> [options]
       ./build.sh --platform <platform> [options]

Build CHDK for the selected camera, run the host tests, then produce the
release zip (or DISKBOOT.BIN with --fir).

Options:
  -p, --platform <cam>     camera platform, e.g. m6
  -s, --platformsub <fw>   firmware subfolder (optional if only one exists)
      --no-regen           skip regenerating stubs/code_gen/firmware CRC
      --fir                build only bin/DISKBOOT.BIN (no release zips)
  -j, --jobs [N]           parallel jobs (default: nproc)
  -q, --quiet              log build output, keep test results visible (default)
  -v, --verbose            stream full build output
  -h, --help               show this help

Environment overrides:
  PLATFORM / PLATFORMSUB   default camera and firmware (command line wins)
  JOBS                     parallel jobs (default: nproc)
  CAPSTONE_TOOLS_INC       default -I/usr/include/capstone
  CAPSTONE_TOOLS_LINK      default -lcapstone
  MAKE                     default make
  BUILD_LOG                default bin/<platform>-<sub>-build.log
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        -p|--platform)
            [ $# -ge 2 ] || { echo "error: $1 requires an argument" >&2; exit 2; }
            PLATFORM=$2
            shift 2
            ;;
        -s|--platformsub|--sub)
            [ $# -ge 2 ] || { echo "error: $1 requires an argument" >&2; exit 2; }
            PLATFORMSUB=$2
            shift 2
            ;;
        --no-regen)
            REGEN=0
            shift
            ;;
        --fir)
            MODE=fir
            shift
            ;;
        -j|--jobs)
            if [ $# -ge 2 ] && [[ $2 =~ ^[0-9]+$ ]]; then
                JOBS=$2
                shift 2
            else
                JOBS=$(nproc 2>/dev/null || echo 1)
                shift
            fi
            ;;
        -q|--quiet)
            QUIET=1
            shift
            ;;
        -v|--verbose)
            QUIET=0
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        -*)
            echo "error: unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
        *)
            if [ -z "$PLATFORM" ]; then
                PLATFORM=$1
            elif [ "$PLATFORM" = "$1" ]; then
                :
            else
                echo "error: multiple platforms specified: $PLATFORM and $1" >&2
                exit 2
            fi
            shift
            ;;
    esac
done

if [ -z "$PLATFORM" ]; then
    echo "error: camera model/platform is required" >&2
    usage >&2
    exit 2
fi

if [ ! -f "platform/$PLATFORM/makefile.inc" ]; then
    echo "error: unknown platform '$PLATFORM' (missing platform/$PLATFORM/makefile.inc)" >&2
    exit 2
fi

if [ -z "$PLATFORMSUB" ]; then
    SUBS=()
    for sub_mk in platform/"$PLATFORM"/sub/*/makefile.inc; do
        [ -f "$sub_mk" ] || continue
        sub=${sub_mk#platform/"$PLATFORM"/sub/}
        SUBS+=("${sub%/makefile.inc}")
    done
    if [ ${#SUBS[@]} -eq 0 ]; then
        echo "error: no firmware folder found under platform/$PLATFORM/sub" >&2
        exit 2
    elif [ ${#SUBS[@]} -gt 1 ]; then
        echo "error: platform '$PLATFORM' has multiple firmware folders: ${SUBS[*]}" >&2
        echo "       pass --platformsub <fw> or set PLATFORMSUB" >&2
        exit 2
    fi
    PLATFORMSUB=${SUBS[0]}
elif [ ! -f "platform/$PLATFORM/sub/$PLATFORMSUB/makefile.inc" ]; then
    echo "error: firmware '$PLATFORMSUB' not found for platform '$PLATFORM'" >&2
    exit 2
fi

PRIMARY="platform/$PLATFORM/sub/$PLATFORMSUB/PRIMARY.BIN"
LOG_FILE=${BUILD_LOG:-"$ROOT/bin/$PLATFORM-$PLATFORMSUB-build.log"}
if [ -z "$JOBS" ]; then
    JOBS=$(nproc 2>/dev/null || echo 1)
fi

MAKE_ARGS=(
    "PLATFORM=$PLATFORM"
    "PLATFORMSUB=$PLATFORMSUB"
    "OPT_CAPSTONE_TOOLS=1"
    "CAPSTONE_TOOLS_INC=$CAPSTONE_INC"
    "CAPSTONE_TOOLS_LINK=$CAPSTONE_LINK"
)
MAKE_JOB_ARGS=("-j$JOBS")

if [ "$QUIET" -eq 1 ]; then
    mkdir -p "$(dirname "$LOG_FILE")"
    : > "$LOG_FILE"
fi

run_logged() {
    local label=$1
    shift
    echo "**** $label"
    if [ "$QUIET" -eq 1 ]; then
        if ! "$@" >>"$LOG_FILE" 2>&1; then
            echo "error: $label failed (log: $LOG_FILE)" >&2
            tail -n 60 "$LOG_FILE" >&2
            exit 1
        fi
    else
        "$@"
    fi
}

if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
    echo "error: arm-none-eabi-gcc not found in PATH" >&2
    exit 1
fi
if ! command -v qemu-arm >/dev/null 2>&1 && ! command -v qemu-arm-static >/dev/null 2>&1; then
    echo "error: qemu-arm or qemu-arm-static not found in PATH" >&2
    exit 1
fi
SHOW_TIME=1
echo "**** Toolchain: $(arm-none-eabi-gcc --version | head -n1)"
echo "**** Target: $PLATFORM ($PLATFORMSUB), jobs: $JOBS"

if [ "$REGEN" -eq 1 ]; then
    if [ -s "$PRIMARY" ]; then
        run_logged "Regenerating stubs_entry.S and funcs_by_*.csv" \
            "$MAKE" "${MAKE_ARGS[@]}" rebuild-stubs

        run_logged "Regenerating firmware_crc_data.h" \
            "$MAKE" "${MAKE_ARGS[@]}" rebuild-firmware-crc

        run_logged "Regenerating generated firmware code" \
            "$MAKE" "${MAKE_ARGS[@]}" run-code-gen

        run_logged "Regenerating stubs_auto.S" \
            "$MAKE" "${MAKE_ARGS[@]}" rebuild-stubs_auto
    else
        echo "warning: $PRIMARY not found; skipping generated-code regeneration" >&2
        echo "         (using existing generated files)" >&2
    fi
fi

echo "**** Running host unit tests for $PLATFORM ($PLATFORMSUB)"
"$MAKE" "${MAKE_JOB_ARGS[@]}" -C tests PLATFORM="$PLATFORM" PLATFORMSUB="$PLATFORMSUB"

# Clean first, then tell make clean is already done (-o clean) so parallel
# builds do not run the clean and firsub prerequisites concurrently.
if [ "$MODE" = fir ]; then
    run_logged "Cleaning build tree" \
        "$MAKE" "${MAKE_ARGS[@]}" clean
    run_logged "Building DISKBOOT.BIN" \
        "$MAKE" "${MAKE_JOB_ARGS[@]}" "${MAKE_ARGS[@]}" version fir
    ls -l bin/DISKBOOT.BIN
else
    run_logged "Cleaning build tree" \
        "$MAKE" "${MAKE_ARGS[@]}" clean
    run_logged "Building release zips" \
        "$MAKE" "${MAKE_JOB_ARGS[@]}" -o clean "${MAKE_ARGS[@]}" version firzipsubcomplete
    zips=(bin/"$PLATFORM-$PLATFORMSUB"-*.zip)
    if [ -e "${zips[0]}" ]; then
        ls -l "${zips[@]}"
    else
        ls -l bin/*.zip
    fi
fi

if [ "$QUIET" -eq 1 ]; then
    echo "**** Build log: $LOG_FILE"
fi
