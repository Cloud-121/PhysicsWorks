#!/bin/bash
# Back-to-back 24/7 loop for worker D (audio engine, light).
# Stop cleanly with: touch /root/stormworks-re/worker-D/STOP
set -u
source /root/.re-tools-env
cd /root/stormworks-re/worker-D
while true; do
  if [ -f STOP ]; then
    echo "[$(date -u +%FT%TZ)] STOP file found, exiting loop." >> loop.log
    break
  fi
  echo "[$(date -u +%FT%TZ)] cycle start" >> loop.log
  opencode run --dir /root/stormworks-re/worker-D -m zen/beam-contributor --auto \
    "Read FOCUS.md in this directory, then PROGRESS-D.md if it exists, then continue the investigation per FOCUS.md and the shared ../GOAL.md. Append a new dated session to PROGRESS-D.md before you finish." \
    >> run.log 2>&1
  echo "[$(date -u +%FT%TZ)] cycle end (exit $?)" >> loop.log
  sleep 30
done
