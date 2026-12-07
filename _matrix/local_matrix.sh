#!/usr/bin/env bash
# local_matrix.sh —— task-53 本机剩余配置矩阵（gcc15 O0 / gcc11×3 / clang22×5）
# 用 _matrix/bin/ssh 包装器绕过本机 ssh_config 权限问题；每批 2 个配置并行（控负载）。
set -uo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/.." && pwd)"
export PATH="$HERE/bin:$PATH"
cd "$REPO"
LOG="$HERE/logs/local-progress.log"
: > "$LOG"

run() {
  local label="$1" cc="$2" cxx="$3" opt="$4" arch="$5"
  ./_matrix/run_matrix.sh localhost "$label" "$cc" "$cxx" "$opt" "$arch" >> "$HERE/logs/$label.matrix.log" 2>&1
  echo "done $label rc=$? $(date +%H:%M:%S)" >> "$LOG"
}

run local-gcc15-o0-64 gcc g++ O0 64 &
run local-gcc11-o1-64 gcc-11 g++-11 O1 64 &
wait
run local-gcc11-o3-64 gcc-11 g++-11 O3 64 &
run local-gcc11-o1-32 gcc-11 g++-11 O1 32 &
wait
run local-gcc11-o2-32 gcc-11 g++-11 O2 32 &
run local-gcc11-o3-32 gcc-11 g++-11 O3 32 &
wait
run local-clang22-o0-64 clang clang++ O0 64 &
run local-clang22-o1-64 clang clang++ O1 64 &
wait
run local-clang22-o0-32 clang clang++ O0 32 &
run local-clang22-o1-32 clang clang++ O1 32 &
wait
run local-clang22-o3-32 clang clang++ O3 32
echo "ALL_DONE $(date +%H:%M:%S)" >> "$LOG"
