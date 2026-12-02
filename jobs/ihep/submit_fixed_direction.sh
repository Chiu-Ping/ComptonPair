#!/bin/bash
set -e

# ============================================================
# Fixed incident-direction test dataset
#
# Source point : (0, 0, -42) mm
# End point    : (-5, -5, -25) mm
# Direction    : along (-5, -5, 17)
#
# Template:
#   macros/support/templates/point_source_scan.mac.in
#
# Statistics:
#   /run/beamOn 100000 in the macro
#   -np 1 -> 100000 total events
# ============================================================

JOB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
SIMU_DIR=$(cd -- "${JOB_DIR}/../.." && pwd)
PROJECT_BASE="${PROJECT_BASE:-/lustrefs/atlas/higgs/hgg/shenqp/compton}"
BASE="${BASE:-${PROJECT_BASE}/MCDatasets/HEP_CONF2026_Datasets}"
TEMPLATE="${SIMU_DIR}/macros/support/templates/point_source_scan.mac.in"
CAMPAIGN_DIR="${CAMPAIGN_DIR:-${SIMU_DIR}/run/campaigns/hep_conf2026/fixed_direction}"

MACRO_DIR="${CAMPAIGN_DIR}/generated_macros"
LOG_DIR="${CAMPAIGN_DIR}/logs"
MANIFEST="${CAMPAIGN_DIR}/manifest.csv"

# name                         source_x source_y source_z endpoint_x endpoint_y endpoint_z
directions=(
#   "src_x0_y0_zm42_to_zm25      0.0      0.0      -42.0    0.0        0.0        -25.0"
  "src_x0_y0_zm42_to_xm5_ym5_zm25      0.0      0.0      -42.0    -5.0        -5.0        -25.0"
)

mkdir -p "$MACRO_DIR" "$LOG_DIR"

echo \
"name,source_x,source_y,source_z,endpoint_x,endpoint_y,endpoint_z,output_directory,macro_file,log_prefix" \
> "$MANIFEST"

for item in "${directions[@]}"; do
    read -r name sx sy sz ex ey ez <<< "$item"

    outdir="${BASE}/Dataset_SourceDirection_Fixed/${name}"
    macro="${MACRO_DIR}/run_${name}.mac"
    logfile="${LOG_DIR}/${name}"

    mkdir -p "$outdir"

    sed \
      -e "s|OUTPUT_PATH_PLACEHOLDER|${outdir}|g" \
      -e "s|SOURCE_X|${sx}|g" \
      -e "s|SOURCE_Y|${sy}|g" \
      -e "s|SOURCE_Z|${sz}|g" \
      -e "s|ENDPOINT_X|${ex}|g" \
      -e "s|ENDPOINT_Y|${ey}|g" \
      -e "s|ENDPOINT_Z|${ez}|g" \
      "$TEMPLATE" > "$macro"

    echo \
"${name},${sx},${sy},${sz},${ex},${ey},${ez},${outdir},${macro},${logfile}" \
    >> "$MANIFEST"

    echo "============================================================"
    echo "Running fixed direction: $name"
    echo "  source   = ($sx, $sy, $sz) mm"
    echo "  endpoint = ($ex, $ey, $ez) mm"
    echo "  output   = $outdir"
    echo "  macro    = $macro"
    echo "  logs     = ${logfile}.out / ${logfile}.err"

    echo "Submitting job for direction: $name"

    hep_sub "$JOB_DIR/run_job.sh" -argu "$macro" -g atlas -mem 3000 -wt mid \
        -o "$logfile.out" -e "$logfile.err" -np 1

    echo ""
done

echo "Manifest written to: $MANIFEST"
