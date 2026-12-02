#!/usr/bin/env bash
set -e

# ============================================================
# Compton-camera 3D source-position simulation campaign
#
# Modes:
#   trainval     Regular 3D grid, split by complete source point
#   test_interp  Unseen source coordinates inside training volume
#   test_extra   Unseen source coordinates outside training volume
#   all          Run all three campaigns
#
# Usage:
#   DRY_RUN=1 jobs/ihep/submit_source_scan_3d.sh trainval
#   jobs/ihep/submit_source_scan_3d.sh trainval
#   jobs/ihep/submit_source_scan_3d.sh test_interp
#   jobs/ihep/submit_source_scan_3d.sh test_extra
#   jobs/ihep/submit_source_scan_3d.sh all
#
# Optional environment variables:
#   NP=5
#   MEMORY=3000
#   WALLTIME=mid
#   ENDPOINT_MODE=8
#   DRY_RUN=0
#
# ENDPOINT_MODE:
#   8  = compact eight-endpoint scan
#   16 = full 4 x 4 endpoint grid
# ============================================================


# ============================================================
# 1. Command-line mode
# ============================================================

REQUESTED_MODE="${1:-}"

case "$REQUESTED_MODE" in
    trainval|test_interp|test_extra|all)
        ;;
    *)
        echo "Usage: $0 {trainval|test_interp|test_extra|all}" >&2
        exit 1
        ;;
esac


# ============================================================
# 2. Main configuration
# ============================================================

JOB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
SIMU_DIR=$(cd -- "${JOB_DIR}/../.." && pwd)
PROJECT_BASE="${PROJECT_BASE:-/lustrefs/atlas/higgs/hgg/shenqp/compton}"
TEMPLATE="${TEMPLATE:-${SIMU_DIR}/macros/support/templates/point_source_scan.mac.in}"
SUBMIT_SCRIPT="${SUBMIT_SCRIPT:-${JOB_DIR}/run_job.sh}"

NP="${NP:-5}"
MEMORY="${MEMORY:-3000}"
WALLTIME="${WALLTIME:-mid}"
ENDPOINT_MODE="${ENDPOINT_MODE:-8}"
DRY_RUN="${DRY_RUN:-0}"

ENDPOINT_Z="0.0"

# Keep new output separate from the archived campaign logs.
MAC_LOG_DIR="${CAMPAIGN_DIR:-${SIMU_DIR}/run/campaigns/hep_conf2026/source_scan}"


# ============================================================
# 3. Input validation
# ============================================================

if [[ ! -f "$TEMPLATE" ]]; then
    echo "Error: macro template does not exist:"
    echo "  $TEMPLATE"
    exit 1
fi

if [[ ! -f "$SUBMIT_SCRIPT" ]]; then
    echo "Error: submission wrapper does not exist:"
    echo "  $SUBMIT_SCRIPT"
    exit 1
fi

if [[ "$ENDPOINT_MODE" != "8" && "$ENDPOINT_MODE" != "16" ]]; then
    echo "Error: ENDPOINT_MODE must be 8 or 16."
    exit 1
fi

if [[ "$DRY_RUN" != "0" && "$DRY_RUN" != "1" ]]; then
    echo "Error: DRY_RUN must be 0 or 1."
    exit 1
fi


# ============================================================
# 4. Endpoint definitions
#
# Both training and test datasets use exactly the same
# endpoints. Therefore, the test campaigns isolate source-
# position generalization rather than endpoint generalization.
# ============================================================

if [[ "$ENDPOINT_MODE" == "8" ]]; then

    # Compact shifted-grid endpoint pattern
    ENDPOINTS=(
        "-18.75 -18.75"
        "-6.25  -18.75"
        "6.25   -18.75"
        "18.75  -6.25"
        "18.75   18.75"
        "6.25    18.75"
        "-6.25   18.75"
        "-18.75   6.25"
    )

else

    # Full 4 x 4 endpoint grid
    ENDPOINTS=()

    ENDPOINT_COORDINATES=(
        "-18.75"
        "-6.25"
        "6.25"
        "18.75"
    )

    for endpoint_x in "${ENDPOINT_COORDINATES[@]}"; do
        for endpoint_y in "${ENDPOINT_COORDINATES[@]}"; do
            ENDPOINTS+=("${endpoint_x} ${endpoint_y}")
        done
    done
fi


# ============================================================
# 5. Training and validation source grid
#
# Total:
#   5 x 5 x 4 = 100 source positions
#
# Complete source positions are assigned to either training
# or validation. Events from one source point are never split
# between training and validation.
# ============================================================

TRAINVAL_SOURCE_X_VALUES=(
    "-10.0"
    "-5.0"
    "0.0"
    "5.0"
    "10.0"
)

TRAINVAL_SOURCE_Y_VALUES=(
    "-10.0"
    "-5.0"
    "0.0"
    "5.0"
    "10.0"
)

TRAINVAL_SOURCE_Z_VALUES=(
    "-40.0"
    "-36.0"
    "-32.0"
    "-28.0"
)


# ============================================================
# 6. Independent interpolation test points
#
# These points are inside the training coordinate range, but
# none of their x, y, or z coordinate values occurs in the
# train/validation grid.
#
# Train/validation x and y:
#   -10, -5, 0, 5, 10
#
# Interpolation-test x and y:
#   -9, -3, 3, 9
#
# Train/validation z:
#   -40, -36, -32, -28
#
# Interpolation-test z:
#   -34, -30
# ============================================================

TEST_INTERPOLATION_POINTS=(
    "-9.0  -9.0  -34.0"
    "-9.0   3.0  -34.0"
    "-3.0  -3.0  -34.0"
    "-3.0   9.0  -34.0"
    "3.0   -9.0  -34.0"
    "3.0    3.0  -34.0"
    "9.0   -3.0  -34.0"
    "9.0    9.0  -34.0"

    "-9.0   9.0  -30.0"
    "-9.0  -3.0  -30.0"
    "-3.0  -9.0  -30.0"
    "-3.0   3.0  -30.0"
    "3.0   -3.0  -30.0"
    "3.0    9.0  -30.0"
    "9.0   -9.0  -30.0"
    "9.0    3.0  -30.0"
)


# ============================================================
# 7. Independent extrapolation test points
#
# These points lie partly outside the training x/y/z volume.
# They test robustness beyond the simulated training region.
#
# The coordinate values are also absent from train/validation.
# ============================================================

TEST_EXTRAPOLATION_POINTS=(
    "-13.0  -7.0  -42.0"
    "-13.0   7.0  -42.0"
    "-7.0  -13.0  -42.0"
    "-7.0   13.0  -42.0"
    "7.0   -13.0  -42.0"
    "7.0    13.0  -42.0"
    "13.0   -7.0  -42.0"
    "13.0    7.0  -42.0"
)


# ============================================================
# 8. Global campaign variables
#
# These are set separately for each campaign.
# ============================================================

CAMPAIGN_MODE=""
DATASET_NAME=""
OUTPUT_BASE=""
MACRO_DIR=""
LOG_DIR=""
MANIFEST=""

configuration_count=0
submitted_count=0
train_count=0
valid_count=0
test_count=0


# ============================================================
# 9. Helper: convert coordinate to a filename-safe tag
#
# Examples:
#   -18.75 -> m18p75
#     5.0  -> p5p0
#     0.0  -> p0p0
# ============================================================

coordinate_tag()
{
    local value="$1"
    local sign

    if [[ "$value" == -* ]]; then
        sign="m"
        value="${value#-}"
    else
        sign="p"
    fi

    value="${value//./p}"

    printf "%s%s" "$sign" "$value"
}


# ============================================================
# 10. Helper: configure campaign directories
# ============================================================

prepare_campaign()
{
    local mode="$1"

    CAMPAIGN_MODE="$mode"

    case "$mode" in
        trainval)
            DATASET_NAME="Dataset_SourceScan3D_TrainVal"
            ;;

        test_interp)
            DATASET_NAME="Dataset_SourceScan3D_TestInterpolation"
            ;;

        test_extra)
            DATASET_NAME="Dataset_SourceScan3D_TestExtrapolation"
            ;;

        *)
            echo "Internal error: unsupported campaign mode: $mode"
            exit 1
            ;;
    esac

    OUTPUT_BASE="${PROJECT_BASE}/MCDatasets/HEP_CONF2026_Datasets/${DATASET_NAME}"
    MACRO_DIR="${MAC_LOG_DIR}/generated_macros_${mode}"
    LOG_DIR="${MAC_LOG_DIR}/logs_${mode}"
    MANIFEST="${MAC_LOG_DIR}/source_scan_manifest_${mode}.csv"

    mkdir -p "$OUTPUT_BASE"
    mkdir -p "$MACRO_DIR"
    mkdir -p "$LOG_DIR"

    echo \
"campaign,split,source_id,source_x,source_y,source_z,endpoint_id,endpoint_x,endpoint_y,endpoint_z,configuration,output_directory,macro_file" \
    > "$MANIFEST"

    configuration_count=0
    submitted_count=0
    train_count=0
    valid_count=0
    test_count=0
}


# ============================================================
# 11. Helper: train/validation split
#
# Approximately 20% of source positions are assigned to
# validation using their grid indices.
#
# Important exceptions:
#
#   (0, 0, -28) mm:
#       kept in training because the previous A1/A2/B/C/D
#       samples use this source position.
#
#   (5, 5, -28) mm:
#       kept in training because Dataset E uses this position.
#
#   (10, 10, -28) mm:
#       explicitly moved to validation to retain approximately
#       the intended validation fraction.
# ============================================================

get_trainval_split()
{
    local source_x="$1"
    local source_y="$2"
    local source_z="$3"
    local ix="$4"
    local iy="$5"
    local iz="$6"

    if [[ "$source_x" == "0.0" &&
          "$source_y" == "0.0" &&
          "$source_z" == "-28.0" ]]; then
        echo "train"
        return
    fi

    if [[ "$source_x" == "5.0" &&
          "$source_y" == "5.0" &&
          "$source_z" == "-28.0" ]]; then
        echo "train"
        return
    fi

    if [[ "$source_x" == "10.0" &&
          "$source_y" == "10.0" &&
          "$source_z" == "-28.0" ]]; then
        echo "valid"
        return
    fi

    local split_code
    split_code=$(( (ix + 2 * iy + 3 * iz) % 5 ))

    if [[ "$split_code" -eq 0 ]]; then
        echo "valid"
    else
        echo "train"
    fi
}


# ============================================================
# 12. Helper: generate one macro and submit one configuration
# ============================================================

submit_configuration()
{
    local split="$1"

    local source_x="$2"
    local source_y="$3"
    local source_z="$4"

    local endpoint_x="$5"
    local endpoint_y="$6"
    local endpoint_z="$7"

    local source_x_tag
    local source_y_tag
    local source_z_tag

    local endpoint_x_tag
    local endpoint_y_tag
    local endpoint_z_tag

    source_x_tag="$(coordinate_tag "$source_x")"
    source_y_tag="$(coordinate_tag "$source_y")"
    source_z_tag="$(coordinate_tag "$source_z")"

    endpoint_x_tag="$(coordinate_tag "$endpoint_x")"
    endpoint_y_tag="$(coordinate_tag "$endpoint_y")"
    endpoint_z_tag="$(coordinate_tag "$endpoint_z")"

    local source_id
    local endpoint_id
    local configuration

    source_id="src_x${source_x_tag}_y${source_y_tag}_z${source_z_tag}"
    endpoint_id="end_x${endpoint_x_tag}_y${endpoint_y_tag}_z${endpoint_z_tag}"

    configuration="${source_id}__${endpoint_id}"

    local outdir
    local macro
    local logfile

    outdir="${OUTPUT_BASE}/${split}/${source_id}/${endpoint_id}"
    macro="${MACRO_DIR}/run_${configuration}.mac"
    logfile="${LOG_DIR}/${configuration}"

    mkdir -p "$outdir"

    sed \
        -e "s|OUTPUT_PATH_PLACEHOLDER|${outdir}|g" \
        -e "s|SOURCE_X|${source_x}|g" \
        -e "s|SOURCE_Y|${source_y}|g" \
        -e "s|SOURCE_Z|${source_z}|g" \
        -e "s|ENDPOINT_X|${endpoint_x}|g" \
        -e "s|ENDPOINT_Y|${endpoint_y}|g" \
        -e "s|ENDPOINT_Z|${endpoint_z}|g" \
        "$TEMPLATE" > "$macro"

    echo \
"${CAMPAIGN_MODE},${split},${source_id},${source_x},${source_y},${source_z},${endpoint_id},${endpoint_x},${endpoint_y},${endpoint_z},${configuration},${outdir},${macro}" \
    >> "$MANIFEST"

    configuration_count=$((configuration_count + 1))

    case "$split" in
        train)
            train_count=$((train_count + 1))
            ;;
        valid)
            valid_count=$((valid_count + 1))
            ;;
        test_interpolation|test_extrapolation)
            test_count=$((test_count + 1))
            ;;
    esac

    echo "============================================================"
    echo "Campaign      : ${CAMPAIGN_MODE}"
    echo "Split         : ${split}"
    echo "Configuration : ${configuration}"
    echo "Source        : (${source_x}, ${source_y}, ${source_z}) mm"
    echo "Endpoint      : (${endpoint_x}, ${endpoint_y}, ${endpoint_z}) mm"
    echo "Output        : ${outdir}"
    echo "Macro         : ${macro}"
    echo "Log stdout    : ${logfile}.out"
    echo "Log stderr    : ${logfile}.err"
    echo "Subjobs       : ${NP}"

    if [[ "$DRY_RUN" == "1" ]]; then

        echo "DRY_RUN=1: job was not submitted."

    else

        hep_sub "$SUBMIT_SCRIPT" \
            -argu "$macro" \
            -g atlas \
            -mem "$MEMORY" \
            -wt "$WALLTIME" \
            -o "${logfile}.out" \
            -e "${logfile}.err" \
            -np "$NP"

        submitted_count=$((submitted_count + 1))
    fi

    echo ""
}


# ============================================================
# 13. Helper: submit all endpoints for one source position
# ============================================================

submit_source_position()
{
    local split="$1"
    local source_x="$2"
    local source_y="$3"
    local source_z="$4"

    local endpoint_item
    local endpoint_x
    local endpoint_y

    for endpoint_item in "${ENDPOINTS[@]}"; do

        read -r endpoint_x endpoint_y <<< "$endpoint_item"

        submit_configuration \
            "$split" \
            "$source_x" \
            "$source_y" \
            "$source_z" \
            "$endpoint_x" \
            "$endpoint_y" \
            "$ENDPOINT_Z"
    done
}


# ============================================================
# 14. Helper: print campaign summary
# ============================================================

print_summary()
{
    echo "============================================================"
    echo "Campaign completed"
    echo "============================================================"
    echo "Campaign mode           : ${CAMPAIGN_MODE}"
    echo "Dataset name            : ${DATASET_NAME}"
    echo "Output base             : ${OUTPUT_BASE}"
    echo "Endpoint mode           : ${ENDPOINT_MODE}"
    echo "Endpoints/source        : ${#ENDPOINTS[@]}"
    echo "Total configurations    : ${configuration_count}"
    echo "Training configurations : ${train_count}"
    echo "Validation configurations: ${valid_count}"
    echo "Test configurations     : ${test_count}"
    echo "Submitted configurations: ${submitted_count}"
    echo "Subjobs/configuration   : ${NP}"
    echo "Macro directory         : ${MACRO_DIR}"
    echo "Log directory           : ${LOG_DIR}"
    echo "Manifest                : ${MANIFEST}"

    if [[ "$DRY_RUN" == "1" ]]; then
        echo "Status                  : dry run; no jobs submitted"
    fi

    echo ""
}


# ============================================================
# 15. Train/validation campaign
# ============================================================

run_trainval_campaign()
{
    prepare_campaign "trainval"

    local ix
    local iy
    local iz

    local source_x
    local source_y
    local source_z
    local split

    for ix in "${!TRAINVAL_SOURCE_X_VALUES[@]}"; do

        source_x="${TRAINVAL_SOURCE_X_VALUES[$ix]}"

        for iy in "${!TRAINVAL_SOURCE_Y_VALUES[@]}"; do

            source_y="${TRAINVAL_SOURCE_Y_VALUES[$iy]}"

            for iz in "${!TRAINVAL_SOURCE_Z_VALUES[@]}"; do

                source_z="${TRAINVAL_SOURCE_Z_VALUES[$iz]}"

                split="$(
                    get_trainval_split \
                        "$source_x" \
                        "$source_y" \
                        "$source_z" \
                        "$ix" \
                        "$iy" \
                        "$iz"
                )"

                submit_source_position \
                    "$split" \
                    "$source_x" \
                    "$source_y" \
                    "$source_z"
            done
        done
    done

    print_summary
}


# ============================================================
# 16. Interpolation-test campaign
# ============================================================

run_interpolation_test_campaign()
{
    prepare_campaign "test_interp"

    local source_item
    local source_x
    local source_y
    local source_z

    for source_item in "${TEST_INTERPOLATION_POINTS[@]}"; do

        read -r source_x source_y source_z <<< "$source_item"

        submit_source_position \
            "test_interpolation" \
            "$source_x" \
            "$source_y" \
            "$source_z"
    done

    print_summary
}


# ============================================================
# 17. Extrapolation-test campaign
# ============================================================

run_extrapolation_test_campaign()
{
    prepare_campaign "test_extra"

    local source_item
    local source_x
    local source_y
    local source_z

    for source_item in "${TEST_EXTRAPOLATION_POINTS[@]}"; do

        read -r source_x source_y source_z <<< "$source_item"

        submit_source_position \
            "test_extrapolation" \
            "$source_x" \
            "$source_y" \
            "$source_z"
    done

    print_summary
}


# ============================================================
# 18. Main execution
# ============================================================

case "$REQUESTED_MODE" in

    trainval)
        run_trainval_campaign
        ;;

    test_interp)
        run_interpolation_test_campaign
        ;;

    test_extra)
        run_extrapolation_test_campaign
        ;;

    all)
        run_trainval_campaign
        run_interpolation_test_campaign
        run_extrapolation_test_campaign
        ;;

esac
