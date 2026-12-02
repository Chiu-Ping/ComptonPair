#!/usr/bin/env bash
set -e

MACRO_FILE="${1:?Usage: $0 /path/to/generated_macro.mac}"
if [[ ! -f "$MACRO_FILE" || "$MACRO_FILE" == *.mac.in ]]; then
    printf 'Pass a rendered simulation macro: %s\n' "$MACRO_FILE" >&2
    exit 1
fi
if [[ "$MACRO_FILE" != /* ]]; then
    MACRO_FILE="$PWD/$MACRO_FILE"
fi
JOB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)

exec hep_sub "$JOB_DIR/run_job.sh" -argu "$MACRO_FILE" -g atlas -mem 3000 -wt mid
