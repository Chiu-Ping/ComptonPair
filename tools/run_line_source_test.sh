#!/usr/bin/env bash
set -e

SIMU_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
export DATASET_NAME="${DATASET_NAME:-Dataset_LineSource_Test_1m_diag}"

exec "$SIMU_DIR/jobs/ihep/run_line_source_job.sh" local 0 "${1:-}"
