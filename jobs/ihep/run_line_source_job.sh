#!/usr/bin/env bash
set -eo pipefail

# ============================================================
# Line-source simulation launcher
#
# Usage:
#   ./run_line_source_job.sh local  JOB_INDEX [N_EVENTS] [N_THREADS]
#   ./run_line_source_job.sh batch  JOB_INDEX [N_EVENTS] [N_THREADS]
#   ./run_line_source_job.sh submit JOB_INDEX [N_EVENTS] [N_THREADS]
#
#   ./run_line_source_job.sh {local-range|submit-range} FIRST_JOB LAST_JOB \
#       [N_EVENTS] [N_THREADS]
#
# Examples:
#   ./run_line_source_job.sh local 0 100
#   ./run_line_source_job.sh local-range 0 9
#   ./run_line_source_job.sh batch 0 10000 20
#   ./run_line_source_job.sh submit-range 0 19
# ============================================================

JOB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
SIMU_DIR=$(cd -- "${JOB_DIR}/../.." && pwd)
PROJECT_BASE="${PROJECT_BASE:-/lustrefs/atlas/higgs/hgg/shenqp/compton}"
SITE_DIR="${SIMUCODES_SITE_DIR:-${PROJECT_BASE}/Geant4Simu}"
SIM_EXE="${SIM_EXE:-${SIMU_DIR}/build/CompatonPair}"
TEMPLATE="${SIMU_DIR}/macros/support/templates/line_source.mac.in"
WORKER_SCRIPT="${JOB_DIR}/run_job.sh"

DEFAULT_EVENTS=10000

MODE="${1:-}"

usage() {
    cat << EOF
Usage:
  $0 local  JOB_INDEX [N_EVENTS] [N_THREADS]
  $0 batch  JOB_INDEX [N_EVENTS] [N_THREADS]
  $0 submit JOB_INDEX [N_EVENTS] [N_THREADS]

  $0 {local-range|submit-range} FIRST_JOB LAST_JOB [N_EVENTS] [N_THREADS]

Defaults: 10000 events per job, 1 local worker or 20 cluster workers.
EOF
}

parse_job_index() {
    # Keep the larger of the two derived seeds within signed 64-bit arithmetic.
    if [[ "$1" =~ ^0*([0-9]{1,15})$ ]] &&
       (( 10#${BASH_REMATCH[1]} <= (9223372036854775807 - 2000003) / 20000 )); then
        printf '%d\n' "$((10#${BASH_REMATCH[1]}))"
    else
        echo "ERROR: Invalid job index '$1'. Use a nonnegative index whose seeds fit in a signed 64-bit integer." >&2
        return 1
    fi
}

case "$MODE" in
    local|local-range)
        DEFAULT_THREADS=1
        DATA_BASE="${DATA_BASE:-${SIMU_DIR}/run/data}"
        DATASET_NAME="${DATASET_NAME:-compton_line_source}"
        ;;
    batch|submit|submit-range)
        DEFAULT_THREADS=20
        DATA_BASE="${DATA_BASE:-${PROJECT_BASE}/MCDatasets/HEP_CONF2026_Datasets}"
        DATASET_NAME="${DATASET_NAME:-Dataset_LineSource_1m_diag}"
        CAMPAIGN_DIR="${CAMPAIGN_DIR:-${SIMU_DIR}/run/campaigns/hep_conf2026}"
        ;;
    *)
        usage >&2
        exit 1
        ;;
esac

if [[ "$MODE" == *-range ]]; then
    FIRST_JOB=$(parse_job_index "${2:?Missing FIRST_JOB}")
    LAST_JOB=$(parse_job_index "${3:?Missing LAST_JOB}")
    N_EVENTS="${4:-$DEFAULT_EVENTS}"
    N_THREADS="${5:-$DEFAULT_THREADS}"

    if (( FIRST_JOB > LAST_JOB )); then
        echo "ERROR: FIRST_JOB must not exceed LAST_JOB."
        exit 1
    fi

    SCRIPT_SELF="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/$(basename "${BASH_SOURCE[0]}")"

    echo "============================================================"
    echo "Line-source job range (${MODE%-range})"
    echo "============================================================"
    echo "Jobs       : ${FIRST_JOB} to ${LAST_JOB}"
    echo "Events/job : ${N_EVENTS}"
    echo "Threads/job: ${N_THREADS}"
    echo "Total jobs : $((LAST_JOB - FIRST_JOB + 1))"
    echo "============================================================"

    for (( JOB_INDEX=FIRST_JOB; JOB_INDEX<=LAST_JOB; JOB_INDEX++ )); do
        "${SCRIPT_SELF}" "${MODE%-range}" "${JOB_INDEX}" "${N_EVENTS}" "${N_THREADS}"
    done

    echo
    echo "Finished ${MODE} for jobs ${FIRST_JOB} through ${LAST_JOB}."
    exit 0
fi

# ============================================================
# Single-job configuration
# ============================================================

JOB_INDEX=$(parse_job_index "${2:?Missing JOB_INDEX}")
N_EVENTS="${3:-$DEFAULT_EVENTS}"
N_THREADS="${4:-$DEFAULT_THREADS}"
if [[ ! "$N_EVENTS" =~ ^[1-9][0-9]*$ || ! "$N_THREADS" =~ ^[1-9][0-9]*$ ]]; then
    echo "ERROR: N_EVENTS and N_THREADS must be positive integers." >&2
    exit 1
fi

JOB_TAG=$(printf "job_%04d" "${JOB_INDEX}")

OUTPUT_DIR="${DATA_BASE}/${DATASET_NAME}/${JOB_TAG}"
if [[ "$MODE" != local ]]; then
    OUTPUT_DIR="${OUTPUT_DIR}/HitsOneMeV"
fi

if [[ -n "${CAMPAIGN_DIR:-}" ]]; then
    RUN_DIR="${CAMPAIGN_DIR}/${DATASET_NAME}/${JOB_TAG}"
    MACRO_FILE="${RUN_DIR}/macros/line_source_${JOB_TAG}.mac"
    LOG_FILE="${RUN_DIR}/logs/line_source_${JOB_TAG}.log"
else
    RUN_DIR="$OUTPUT_DIR"
    MACRO_FILE="${RUN_DIR}/run.mac"
    LOG_FILE="${RUN_DIR}/run.log"
fi
MACRO_DIR="$(dirname -- "$MACRO_FILE")"
LOG_DIR="$(dirname -- "$LOG_FILE")"
INFO_FILE="${RUN_DIR}/job_info.txt"

# Unique reproducible random seed pair per job.
SEED1=$((1000003 + 10000 * JOB_INDEX))
SEED2=$((2000003 + 20000 * JOB_INDEX))

# ============================================================
# Checks
# ============================================================

[[ -f "${TEMPLATE}" ]] || {
    echo "ERROR: Missing template: ${TEMPLATE}"
    exit 1
}

[[ -x "${SIM_EXE}" ]] || {
    echo "ERROR: Missing executable: ${SIM_EXE}"
    echo "Build with:"
    echo "  ${SIMU_DIR}/tools/build_simulation.sh"
    exit 1
}

if [[ "${MODE}" == "submit" ]]; then
    [[ -x "${WORKER_SCRIPT}" ]] || {
        echo "ERROR: Missing worker script: ${WORKER_SCRIPT}"
        echo "Run: chmod +x ${WORKER_SCRIPT}"
        exit 1
    }

    command -v hep_sub >/dev/null 2>&1 || {
        echo "ERROR: hep_sub was not found in PATH."
        exit 1
    }
fi

# ============================================================
# Generate job-specific Geant4 macro
# ============================================================

if [[ "$MODE" == local ]]; then
    mkdir -p "$(dirname -- "$OUTPUT_DIR")"
    if ! mkdir "$OUTPUT_DIR"; then
        echo "ERROR: Cannot create new output directory $OUTPUT_DIR" >&2
        echo "Choose another job index or set DATASET_NAME for a new local campaign." >&2
        exit 1
    fi
else
    mkdir -p "$OUTPUT_DIR"
fi
mkdir -p "$MACRO_DIR" "$LOG_DIR"

output_replacement=$(printf '%s' "$OUTPUT_DIR" | sed 's/[\&|]/\\&/g')
sed \
    -e "s|OUTPUT_PATH_PLACEHOLDER|${output_replacement}|g" \
    -e "s|RANDOM_SEED1|${SEED1}|g" \
    -e "s|RANDOM_SEED2|${SEED2}|g" \
    -e "s|N_EVENTS_PLACEHOLDER|${N_EVENTS}|g" \
    -e "s|N_THREADS_PLACEHOLDER|${N_THREADS}|g" \
    "${TEMPLATE}" > "${MACRO_FILE}"

cat > "${INFO_FILE}" << EOF
mode=${MODE}
job_index=${JOB_INDEX}
job_tag=${JOB_TAG}
seed1=${SEED1}
seed2=${SEED2}
n_events=${N_EVENTS}
n_threads=${N_THREADS}
macro_file=${MACRO_FILE}
output_dir=${OUTPUT_DIR}
log_file=${LOG_FILE}
EOF

echo "============================================================"
echo "Line-source job: ${JOB_TAG}"
echo "============================================================"
echo "Mode       : ${MODE}"
echo "Events     : ${N_EVENTS}"
echo "Threads    : ${N_THREADS}"
echo "Seeds      : ${SEED1} ${SEED2}"
echo "Macro      : ${MACRO_FILE}"
echo "Output     : ${OUTPUT_DIR}"
echo "============================================================"

grep -E \
    "^/random/setSeeds|^/run/numberOfThreads|^/output/path|^/run/beamOn" \
    "${MACRO_FILE}"

# ============================================================
# Execute or submit
# ============================================================

case "${MODE}" in
    local)
        echo
        echo "Running locally..."
        "${SIM_EXE}" "${MACRO_FILE}" 2>&1 | tee "${LOG_FILE}"
        ;;

    batch)
        echo
        echo "Running directly after setup.sh..."
        cd "${SITE_DIR}"
        source "${SIMUCODES_SETUP:-./setup.sh}" || exit 1
        "${SIM_EXE}" "${MACRO_FILE}" 2>&1 | tee "${LOG_FILE}"
        ;;

    submit)
        echo
        echo "Submitting through hep_sub..."

        SCHED_OUT="${LOG_DIR}/run_job.sh.out"
        SCHED_ERR="${LOG_DIR}/run_job.sh.err"

        hep_sub \
            "${WORKER_SCRIPT}" \
            -argu "${MACRO_FILE}" \
            -g atlas \
            -mem 3000 \
            -wt mid \
            -o "${SCHED_OUT}" \
            -e "${SCHED_ERR}"

        echo "Submitted ${JOB_TAG}."
        echo "Scheduler output base: ${SCHED_OUT}"
        echo "Scheduler error base : ${SCHED_ERR}"
        exit 0
        ;;
esac

echo
echo "Simulation finished."
echo "Files in output directory: $(find "${OUTPUT_DIR}" -maxdepth 1 -type f | wc -l)"
