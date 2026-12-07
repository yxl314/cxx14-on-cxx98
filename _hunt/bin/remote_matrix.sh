#!/bin/bash
# usage: remote_matrix.sh <host> <label> <cc> <cxx> <cxxflags> [extra cmake args...]
set -uo pipefail
HOST="$1"; LABEL="$2"; CC="$3"; CXX="$4"; FLAGS="$5"; shift 5 || true
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BIN="$REPO/_hunt/bin"
OUT="$REPO/_hunt/functional/matrix"
DST="cxx14-hunt/$LABEL"
LOG="$REPO/_hunt/functional/logs/$LABEL"
mkdir -p "$OUT" "$(dirname "$LOG")"
"$BIN/ssh" "$HOST" "mkdir -p ~/cxx14-hunt" >/dev/null 2>&1
if ! /usr/bin/rsync -e "$BIN/ssh" -a --delete \
      --exclude .git --exclude 'build*' --exclude '_review' --exclude '_final' \
      --exclude '_fix' --exclude '_matrix' --exclude '_hunt/build-*' \
      --exclude '_hunt/functional/logs' --exclude '*.o' --exclude '*.a' \
      "$REPO/" "$HOST:$DST/" > "$LOG.rsync.log" 2>&1; then
  echo "RESULT $LABEL rc=2 rsync-FAIL"; exit 2
fi
"$BIN/ssh" "$HOST" "cd $DST && TARGET_PATTERN='${TARGET_PATTERN:-functional}' bash _hunt/bin/remote_run.sh '$LABEL' '$CC' '$CXX' '$FLAGS' $*" 2>&1 | tail -6 | tee "$OUT/$LABEL.txt"
