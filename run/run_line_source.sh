#!/usr/bin/env bash
set -e

if [[ "${1:-}" == --help || "${1:-}" == -h || $# -gt 3 ]]; then
    echo "Usage: $0 [FIRST_JOB [LAST_JOB [EVENTS_PER_JOB]]]"
    if (( $# > 3 )); then exit 1; fi
    exit 0
fi

run_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
first_job=${1:-0}
exec "$run_dir/../jobs/ihep/run_line_source_job.sh" local-range \
    "$first_job" "${2:-$first_job}" "${3:-}"
