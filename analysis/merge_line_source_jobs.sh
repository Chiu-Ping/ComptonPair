#!/usr/bin/env bash
set -euo pipefail

DATASET_DIR="${DATASET_DIR:-/lustrefs/atlas/higgs/hgg/shenqp/compton/MCDatasets/HEP_CONF2026_Datasets/Dataset_LineSource_1m_diag}"

# OUTPUT_TESTDIR="${DATASET_DIR}/PreliminaryStudy"
OUTPUT_TESTDIR="${OUTPUT_TESTDIR:-${DATASET_DIR}/PreliminaryStudy_TestSets}"
MERGED_DIR="${OUTPUT_TESTDIR}/HitsOneMeV"

# ============================================================
# Choose which submitted jobs to merge
#
# FIRST_JOB=0, LAST_JOB=10  -> merge job_0000 ... job_0010
# FIRST_JOB=0, LAST_JOB=40  -> merge job_0000 ... job_0040
# ============================================================

FIRST_JOB=${1:?Usage: $0 FIRST_JOB LAST_JOB}
LAST_JOB=${2:?Missing LAST_JOB}

mkdir -p "${MERGED_DIR}"

# Remove only previous merged symlinks and previous merged truth CSV.
find "${MERGED_DIR}" -maxdepth 1 -type l \
    \( -name 'compton_electrons_jobID*_event_*.txt' \
    -o -name 'interactions_jobID*_event_*.txt' \
    -o -name 'optical_photons_jobID*_event_*.txt' \) -delete
rm -f "${OUTPUT_TESTDIR}/truth_combined_all_jobs.csv"

first_truth=true
n_jobs_merged=0
n_truth_events=0

for job_index in $(seq "${FIRST_JOB}" "${LAST_JOB}"); do

    job_name=$(printf "job_%04d" "${job_index}")
    job_id=$(printf "%04d" "${job_index}")

    job_dir="${DATASET_DIR}/${job_name}"
    if [[ -d "${job_dir}/HitsOneMeV" ]]; then
        job_dir="${job_dir}/HitsOneMeV"
    fi
    truth_file="${job_dir}/truth_combined.csv"

    if [[ ! -d "${job_dir}" ]]; then
        echo "Skipping ${job_name}: job directory does not exist."
        continue
    fi

    if [[ ! -f "${truth_file}" ]]; then
        echo "Skipping ${job_name}: truth_combined.csv not found."
        continue
    fi

    echo "Merging ${job_name} ..."

    # --------------------------------------------------------
    # Create uniquely named symbolic links for event files
    #
    # Example:
    #   compton_electrons_event_5.txt
    #   -> compton_electrons_jobID0000_event_5.txt
    # --------------------------------------------------------
    for file in \
        "${job_dir}"/compton_electrons_event_*.txt \
        "${job_dir}"/interactions_event_*.txt \
        "${job_dir}"/optical_photons_event_*.txt
    do
        [[ -f "${file}" ]] || continue

        filename="$(basename "${file}")"
        merged_name="${filename/_event_/_jobID${job_id}_event_}"

        ln -sfn "${file}" "${MERGED_DIR}/${merged_name}"
    done

    # --------------------------------------------------------
    # Merge truth CSVs with unique event identity
    #
    # Added columns:
    #   jobID
    #   global_event_id = jobID0000_event_5
    # --------------------------------------------------------
    if ${first_truth}; then
        head -n 1 "${truth_file}" | \
            sed 's/^/jobID,global_event_id,/' \
            > "${OUTPUT_TESTDIR}/truth_combined_all_jobs.csv"

        first_truth=false
    fi

    n_this_job=$(($(wc -l < "${truth_file}") - 1))
    n_truth_events=$((n_truth_events + n_this_job))

    tail -n +2 "${truth_file}" | \
        awk -F',' -v job_id="${job_id}" \
        '{print job_id ",jobID" job_id "_event_" $1 "," $0}' \
        >> "${OUTPUT_TESTDIR}/truth_combined_all_jobs.csv"

    n_jobs_merged=$((n_jobs_merged + 1))
done

echo
echo "============================================================"
echo "Merge complete."
echo "============================================================"
echo "Requested job range : job_$(printf "%04d" "${FIRST_JOB}") to job_$(printf "%04d" "${LAST_JOB}")"
echo "Merged jobs         : ${n_jobs_merged}"
echo "Merged truth events : ${n_truth_events}"
echo
echo "Merged event files:"
echo "  ${MERGED_DIR}"
echo
echo "Merged truth CSV:"
echo "  ${OUTPUT_TESTDIR}/truth_combined_all_jobs.csv"
echo
echo "Optical-photon files:"
find "${MERGED_DIR}" -maxdepth 1 -name "optical_photons_jobID*_event_*.txt" | wc -l
echo "Compton-electron files:"
find "${MERGED_DIR}" -maxdepth 1 -name "compton_electrons_jobID*_event_*.txt" | wc -l
echo "Interaction files:"
find "${MERGED_DIR}" -maxdepth 1 -name "interactions_jobID*_event_*.txt" | wc -l
