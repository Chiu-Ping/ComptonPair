#!/usr/bin/env bash
set -e

MACRO_FILE="${1:?Usage: $0 /path/to/generated_macro.mac}"
if [[ ! -f "$MACRO_FILE" ]]; then
    printf 'Macro file does not exist: %s\n' "$MACRO_FILE" >&2
    exit 1
fi
if [[ "$MACRO_FILE" != /* ]]; then
    MACRO_FILE="$PWD/$MACRO_FILE"
fi

PROJECT_BASE="${PROJECT_BASE:-/lustrefs/atlas/higgs/hgg/shenqp/compton}"
SITE_DIR="${SIMUCODES_SITE_DIR:-${PROJECT_BASE}/Geant4Simu}"
SIMU_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
if [[ ! -f "${SIMU_DIR}/macros/compton.mac" ]]; then
    # The scheduler may execute a copy of this script outside the package.
    SIMU_DIR="${SITE_DIR}/CompatonPair"
    if [[ ! -d "$SIMU_DIR" ]]; then
        SIMU_DIR="${SITE_DIR}/SimuCodes"
    fi
fi
SIMU_DIR="${SIMUCODES_DIR:-${SIMU_DIR}}"
SIM_EXE="${SIM_EXE:-${SIMU_DIR}/build/CompatonPair}"

cd "$SITE_DIR"
source "${SIMUCODES_SETUP:-./setup.sh}" || exit 1

printf 'Host: %s\nStart time: %s\nMacro: %s\n' "$(hostname)" "$(date)" "$MACRO_FILE"
"$SIM_EXE" "$MACRO_FILE"
printf 'End time: %s\n' "$(date)"
