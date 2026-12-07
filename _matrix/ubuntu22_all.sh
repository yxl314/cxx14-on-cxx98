#!/bin/bash
# =============================================================================
# ubuntu22_all.sh —— ubuntu22 全矩阵（16 配置）：先做有界可达性门，再逐配置跑
#
#   gcc 11.4 / clang 14 × {Debug,O1,O2,O3} × {64,32}
#
# 背景：ubuntu22 被并行矩阵占满（load 23–36 / 4 vCPU / 3GB RAM），sshd 会话大量
# banner timeout（TCP 可连、认证后卡死）。本脚本：
#   1) 门：最多 20 次探测（每次 ≤30s，间隔 15s，≈15 分钟）；不可达 → 明确退出 2
#      （INFRA-N/A，非代码失败）；
#   2) 可达：16 配置顺序执行，每配置最多 3 次尝试（传输/构建失败退避 20s），
#      结果落 _matrix/results/ubuntu22-*.txt，日志 _matrix/logs/ubuntu22-all.log。
#
# 用法（冻结快照仓库根）：
#   PATH="$PWD/_matrix/bin:$PATH" CXX14_REPO="$PWD" bash _matrix/ubuntu22_all.sh
# =============================================================================
set -u

REPO="${CXX14_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
LOG="$REPO/_matrix/logs/ubuntu22-all.log"
mkdir -p "$REPO/_matrix/logs" "$REPO/_matrix/results"
SSH_HELPER="$REPO/_matrix/bin/ssh"
[ -x "$SSH_HELPER" ] || { echo "缺少 $SSH_HELPER"; exit 1; }

log() { echo "[$(date +%H:%M:%S)] $*" | tee -a "$LOG"; }

probe_reachable() {
  local i
  for i in $(seq 1 20); do
    if timeout 30 "$SSH_HELPER" -o ConnectTimeout=15 ubuntu22 'echo OK' 2>/dev/null | grep -q OK; then
      return 0
    fi
    sleep 15
  done
  return 1
}

log "=== ubuntu22 16 配置矩阵开始（冻结快照 $(git -C "$REPO" rev-parse --short HEAD 2>/dev/null)）"
if ! probe_reachable; then
  log "GATE=UNREACHABLE：20 次探测（≈15 分钟）内 ssh 全部 banner timeout/超时 → INFRA-N/A"
  echo "INFRA_N_A" > "$REPO/_matrix/results/ubuntu22-GATE.txt"
  exit 2
fi
log "GATE=OK"
rm -f "$REPO/_matrix/results/ubuntu22-GATE.txt"

# 优先级顺序：O2×双编译器×双架构 → O3 → O1 → Debug（sshd 不稳定时先拿到最有代表性配置）
CONFIGS=(
  "gcc O2 64"   "gcc O2 32"   "clang O2 64" "clang O2 32"
  "gcc O3 64"   "gcc O3 32"   "clang O3 64" "clang O3 32"
  "gcc O1 64"   "gcc O1 32"   "clang O1 64" "clang O1 32"
  "gcc Debug 64" "gcc Debug 32" "clang Debug 64" "clang Debug 32"
)

FAILED=()
for cfg in "${CONFIGS[@]}"; do
  set -- $cfg
  cc="$1"; opt="$2"; arch="$3"
  if [ "$cc" = "gcc" ]; then CC=gcc; CXX=g++; else CC=clang; CXX=clang++; fi
  label="ubuntu22-$cc-$opt-$arch"
  log "=== $label 开始"
  done_ok=0
  for attempt in 1 2 3; do
    rm -f "$REPO/_matrix/results/$label.txt"
    if PATH="$REPO/_matrix/bin:$PATH" timeout 3000 bash "$REPO/_matrix/run_matrix.sh" \
         ubuntu22 "$label" "$CC" "$CXX" "$opt" "$arch" >>"$LOG" 2>&1 \
       && grep -q "RESULT" "$REPO/_matrix/results/$label.txt" 2>/dev/null; then
      log "  attempt $attempt: $(cat "$REPO/_matrix/results/$label.txt")"
      done_ok=1
      break
    fi
    log "  attempt $attempt: 失败（见日志），退避 20s"
    sleep 20
    # 传输多次失败说明 sshd 又被饿死：重新过门（最多 5 分钟）
    if ! probe_reachable; then
      log "  门探测失败 → 中止矩阵（已完成的配置结果保留）"
      FAILED+=("$label(aborted)")
      break 2
    fi
  done
  [ "$done_ok" = 1 ] || FAILED+=("$label")
done

log "=== 矩阵结束；FAILED=${FAILED[*]:-无}"
exit 0
