#!/usr/bin/env bash
# Export the names each Ghidra worker gave functions in its REA checkpoint into
# <work>/symbols/GHIDRA-<X>.txt, for scripts/symbols.py to merge into ghidra/symbols.txt.
# A checkpoint is re-exported only when it, or PhysicsWorksExport.java, changed since the
# last export. Checkpoints are copied first and only read; nothing in them is modified.
#
# Usage: scripts/export_checkpoints.sh [work_dir]     (default /root/stormworks-re)
# Needs GHIDRA_INSTALL_DIR (and JAVA_HOME if Ghidra needs it); /root/.re-tools-env sets both.
set -uo pipefail

WORK=${1:-${PHYSICSWORKS_WORK:-/root/stormworks-re}}
REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
EXPORTER="$REPO/ghidra/scripts/PhysicsWorksExport.java"
if [ -z "${GHIDRA_INSTALL_DIR:-}" ] && [ -f /root/.re-tools-env ]; then
	# shellcheck disable=SC1091
	source /root/.re-tools-env
fi
HEADLESS="${GHIDRA_INSTALL_DIR:?set GHIDRA_INSTALL_DIR}/support/analyzeHeadless"
# Ghidra rejects project paths that contain a component starting with '.', so no dot dirs.
SCRATCH="$WORK/pw-export"
mkdir -p "$WORK/symbols" "$SCRATCH"

status=0
for json in "$WORK"/ghidra-checkpoint-*/*/current.json; do
	[ -f "$json" ] || continue
	letter=$(basename "$(dirname "$(dirname "$json")")")
	letter=${letter##*-}
	gzf_name=$(sed -n 's/.*"file"[[:space:]]*:[[:space:]]*"\([^"]*\)".*/\1/p' "$json")
	gzf="$(dirname "$json")/$gzf_name"
	out="$WORK/symbols/GHIDRA-$letter.txt"
	if [ -z "$gzf_name" ] || [ ! -f "$gzf" ]; then
		echo "export_checkpoints: $letter: no checkpoint file named in $json" >&2
		continue
	fi
	if [ -f "$out" ] && [ "$out" -nt "$gzf" ] && [ "$out" -nt "$EXPORTER" ]; then
		echo "export_checkpoints: $letter: up to date"
		continue
	fi
	copy="$SCRATCH/ckpt-$letter.gzf"
	if ! cp -f "$gzf" "$copy"; then
		echo "export_checkpoints: $letter: could not copy $gzf" >&2
		status=1
		continue
	fi
	mkdir -p "$SCRATCH/proj-$letter"
	if GHIDRA_HEADLESS_MAXMEM=${GHIDRA_HEADLESS_MAXMEM:-6G} "$HEADLESS" "$SCRATCH/proj-$letter" \
		"export$letter" -import "$copy" -overwrite -noanalysis -scriptPath "$REPO/ghidra/scripts" \
		-postScript PhysicsWorksExport.java "$out.tmp" -deleteProject \
		> "$SCRATCH/export-$letter.log" 2>&1 && grep -q '^# sha256: ' "$out.tmp" 2>/dev/null; then
		mv -f "$out.tmp" "$out"
		echo "export_checkpoints: $letter: $(grep -c '^0x' "$out") names exported"
	else
		echo "export_checkpoints: $letter: export failed, see $SCRATCH/export-$letter.log" >&2
		status=1
	fi
	: > "$copy"  # free the space, keep the file
done
exit $status
