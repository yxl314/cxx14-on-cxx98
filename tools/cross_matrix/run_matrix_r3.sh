#!/bin/bash
# run_matrix4.sh —— 单机 16 组矩阵驱动（单机最多 4 组并发；机间独立；机内组目录隔离）
#
# 用法: run_matrix4.sh <alias> <python> [tree] [runner]
#   alias  : centos6 | centos7 | ubuntu16 | ubuntu26（hostname 不可靠：三台都叫 vivi）
#   python : 跑 runner 的 python（centos6 必须 /usr/local/bin/python3.11 或 python3.11）
#   tree   : 默认 $HOME/cxx14-matrix/tree
#   runner : 默认 $HOME/cxx14-matrix/run_group_matrix.py（oracle 口径补丁版）
#
# 并行口径（规则 7 v1.4）：每台机器最多 4 路并发 —— 本脚本并发跑 4 个**组**，
# 每组独立 out/json/fail-log/stdout（$WORK/$tag 与 $RES/$tag.*），互不覆盖；
# 组内 runner 仍单进程串行编译+运行。机器级 flock 锁保证同机只有一个矩阵进程。
# 老 VM 内存不足时：先看 available<1500MB 降 2 路；若实测 OOM（rc=137/日志 Killed）
# 再降 2 路并重排该组，降级会写进 matrix-<alias>.log（不得静默降级）。
# 证据：results/<alias>/{<tag>.json,<tag>.fail.log,<tag>.stdout.log,matrix-<alias>.log,matrix-<alias>.tsv}
set -u
ALIAS="${1:?alias required}"; PY="${2:-python3}"
BASE="${MATRIX_BASE:-$HOME/cxx14-matrix-r3}"
TREE="${3:-$BASE/tree}"
RUNNER="${4:-$TREE/tools/cross_matrix/run_group.py}"
PAR="${MATRIX_PAR:-4}"; MIN_PAR=2
MEM_FLOOR_MB="${MATRIX_MEM_FLOOR_MB:-1500}"
RES="$BASE/results/$ALIAS"; WORK="$BASE/work"
LOG="$RES/matrix-$ALIAS.log"; TSV="$RES/matrix-$ALIAS.tsv"
mkdir -p "$RES" "$WORK" "$BASE/locks"
exec 9> "$BASE/locks/$ALIAS.lock"
if ! flock -w 21600 9; then echo "[$(date -u +%FT%TZ)] LOCK-TIMEOUT alias=$ALIAS" | tee -a "$LOG"; exit 75; fi
: > "$LOG"
echo -e "tag\thost\tcxx\topt\tflags\tpass\tfail\tskip\ttotal\telapsed_s\twall_s\tout_mb\tstdref_cxx" > "$TSV"

# /proc/meminfo 解析（不依赖 free -m 的列格式/本地化：centos6 无 available 列，
# ubuntu26 中文 locale 标签不是 "Mem:"，直接解析内核接口最稳）
free_mb() {
  # 老内核(2.6.32/centos6)无 MemAvailable：用 MemFree+Buffers+Cached 近似可回收量
  awk 'BEGIN{a=0;f=0;b=0;c=0}
       /^MemAvailable:/{a=int($2/1024)}
       /^MemFree:/{f=int($2/1024)}
       /^Buffers:/{b=int($2/1024)}
       /^Cached:/{c=int($2/1024)}
       END{if (a>0) print a; else print f+b+c}' /proc/meminfo
}
avail_disk() { df -m "$HOME" | tail -1 | awk '{print $4}'; }

MY_GROUPS=()
for cxx in g++ clang++; do
  cc=clang; [ "$cxx" = "g++" ] && cc=gcc
  for bits in 64 32; do
    extra=""; [ "$bits" = 32 ] && extra="-m32"
    for opt in Debug O1 O2 O3; do
      MY_GROUPS+=("$cxx|$bits|$opt|$ALIAS-$cc${bits}-${opt}|$extra")
    done
  done
done
N=${#MY_GROUPS[@]}
# 可选过滤（仅冒烟/排障用；不设置时 = 全量 16 组）
if [ -n "${MATRIX_CXXS:-}${MATRIX_BITS:-}${MATRIX_OPTS:-}" ]; then
  MY_FILTERED=()
  for spec in "${MY_GROUPS[@]}"; do
    IFS='|' read -r fcxx fbits fopt ftag fextra <<< "$spec"
    keep=1
    if [ -n "${MATRIX_CXXS:-}" ]; then case " $MATRIX_CXXS " in *" $fcxx "*) ;; *) keep=0;; esac; fi
    if [ -n "${MATRIX_BITS:-}" ]; then case " $MATRIX_BITS " in *" $fbits "*) ;; *) keep=0;; esac; fi
    if [ -n "${MATRIX_OPTS:-}" ]; then case " $MATRIX_OPTS " in *" $fopt "*) ;; *) keep=0;; esac; fi
    [ "$keep" = 1 ] && MY_FILTERED+=("$spec")
  done
  MY_GROUPS=("${MY_FILTERED[@]}")
  echo "FILTER: cxxs='${MATRIX_CXXS:-}' bits='${MATRIX_BITS:-}' opts='${MATRIX_OPTS:-}' -> groups=${#MY_GROUPS[@]}"
fi
N=${#MY_GROUPS[@]}

# [PURE98-PATHS] 测试树按布局事实定位（新布局 <tree>/tests；旧布局 <tree>/src/tests）
TREE_TESTS="$TREE/tests"
[ -d "$TREE_TESTS/unit" ] || TREE_TESTS="$TREE/src/tests"
echo "[$(date -u +%FT%TZ)] MATRIX-START alias=$ALIAS host=$(hostname) py=$PY tree=$TREE runner=$RUNNER" >> "$LOG"
echo "MATRIX-START alias=$ALIAS groups=$N par=$PAR tree_TU=$(find "$TREE_TESTS" -name '*_test.cpp' 2>/dev/null | wc -l) tree=$TREE"
echo "tree_TU=$(find "$TREE_TESTS" -name '*_test.cpp' 2>/dev/null | wc -l) runner_sha=$(sha256sum "$RUNNER" 2>/dev/null | cut -d' ' -f1)" >> "$LOG"

wall0=$(date +%s)
queue=("${MY_GROUPS[@]}")
par=$PAR; downgrades=0; reruns=0; attempts=0
declare -A ROW_RC

# ---- oracle 参考侧编译器选择（按阶段 1 逐机实测能力表；报告 §3 有证据）----
#   64 位：centos6/7 用 devtoolset-9 g++-9（36/36 可编，跨编译器链接 -static-libstdc++）；
#           ubuntu16/26 用本组同款编译器（ubuntu16 有 2 个 stdref 资产在 g++5.4/clang3.8
#           标准库上编不过 → 逐条 SKIP-ENV）
#   32 位：centos6/7 无 32 位新 libstdc++（devtoolset-9 只有 x86_64），且 g++4.8/clang3.4
#           无完整 C++14 模式（CMake 同口径不注册 oracle）→ --no-stdref（36 条 SKIP-ENV）；
#           ubuntu16/26 用本组同款编译器 -m32（实测可编可链）
stdref_arg() {
  local cxx="$1" bits="$2"
  case "$ALIAS:$bits" in
    centos6:32) echo "--no-stdref" ;;
    centos7:32) echo "--stdref-cxx=/usr/local/bin/g++-9" ;;
    centos6:64|centos7:64) echo "--stdref-cxx=/usr/local/bin/g++-9" ;;
    ubuntu16:*|ubuntu26:*)
      if [ "$cxx" = "clang++" ]; then echo "--stdref-cxx=clang++"; else echo "--stdref-cxx=g++"; fi ;;
    *) echo "" ;;
  esac
}

run_one() {
  local spec="$1"
  local cxx bits opt tag extra
  IFS='|' read -r cxx bits opt tag extra <<< "$spec"
  local out="$WORK/$tag" json="$RES/$tag.json" flog="$RES/$tag.fail.log" slog="$RES/$tag.stdout.log"
  local t0=$(date +%s) avail0=$(free_mb) disk0=$(avail_disk)
  local sref; sref=$(stdref_arg "$cxx" "$bits")
  # 注意：32 位必须用 --extra-flags=-m32（argparse 不接受分隔形式的 -m32）
  if [ -n "$extra" ]; then
    "$PY" "$RUNNER" --repo "$TREE" --cxx "$cxx" --opt "$opt" \
      --extra-flags="$extra" $sref --label "$tag" --out "$out" --json "$json" \
      --fail-log "$flog" > "$slog" 2>&1
  else
    "$PY" "$RUNNER" --repo "$TREE" --cxx "$cxx" --opt "$opt" \
      $sref --label "$tag" --out "$out" --json "$json" \
      --fail-log "$flog" > "$slog" 2>&1
  fi
  local rc=$?
  local t1=$(date +%s) avail1=$(free_mb) disk1=$(avail_disk)
  local outmb=0
  [ -d "$out" ] && outmb=$(du -sm "$out" 2>/dev/null | awk '{print $1}')
  echo -e "$tag\t$(hostname)\t$cxx\t$opt\t$extra\t-\t-\t-\t-\t-\t$((t1-t0))\t${outmb:-0}\t-" > "$RES/.row.$tag"
  echo "$rc $((t1-t0)) ${outmb:-0} $avail0 $avail1 $disk0 $disk1" > "$RES/.meta.$tag"
  rm -rf "$out"
  echo "[$(date -u +%FT%TZ)] GROUP-DONE tag=$tag rc=$rc wall=$((t1-t0))s out_mb=${outmb:-0} avail0=${avail0}MB avail1=${avail1}MB disk0=${disk0}MB disk1=${disk1}MB stdref='$sref'" > "$RES/.grp.$tag.log"
}

while [ "${#queue[@]}" -gt 0 ]; do
  # --- 内存预检：可用内存过低先降 2 路（写日志，不静默）---
  avail=$(free_mb)
  if [ "$par" -gt "$MIN_PAR" ] && [ "${avail:-0}" -lt "$MEM_FLOOR_MB" ]; then
    echo "[$(date -u +%FT%TZ)] PAR-DOWNGRADE alias=$ALIAS from=$par to=$MIN_PAR reason=avail=${avail}MB<${MEM_FLOOR_MB}MB" >> "$LOG"
    par=$MIN_PAR; downgrades=$((downgrades+1))
  fi
  k=$par; [ "${#queue[@]}" -lt "$k" ] && k=${#queue[@]}
  wave=("${queue[@]:0:$k}"); queue=("${queue[@]:$k}")
  attempts=$((attempts+k))
  echo "[$(date -u +%FT%TZ)] WAVE-START n=$k par=$par avail=${avail}MB disk=$(avail_disk)MB tags=[${wave[*]}]" >> "$LOG"
  pids=()
  for spec in "${wave[@]}"; do
    run_one "$spec" & pids+=($!)
  done
  for pid in "${pids[@]}"; do wait "$pid"; done
  # --- OOM 检测：rc>=128 且 stdout 无正常 RESULT 行 → 重排该组并降 2 路 ---
  oom_tags=()
  for spec in "${wave[@]}"; do
    tag=$(echo "$spec" | cut -d'|' -f4)
    rc=$(awk '{print $1}' "$RES/.meta.$tag" 2>/dev/null)
    { [ "${rc:-0}" -ge 128 ] || grep -qE 'Killed|Cannot allocate memory|out of memory' "$RES/$tag.stdout.log" 2>/dev/null; } && oom_tags+=("$spec")
  done
  # 按 wave 顺序合并组日志
  for spec in "${wave[@]}"; do
    tag=$(echo "$spec" | cut -d'|' -f4)
    [ -f "$RES/.grp.$tag.log" ] && cat "$RES/.grp.$tag.log" >> "$LOG"
    [ -f "$RES/.grp.$tag.log" ] && cat "$RES/.grp.$tag.log"
  done
  echo "[$(date -u +%FT%TZ)] WAVE-DONE n=$k avail=$(free_mb)MB" >> "$LOG"
  if [ "${#oom_tags[@]}" -gt 0 ]; then
    echo "[$(date -u +%FT%TZ)] OOM-DETECTED alias=$ALIAS tags=[${oom_tags[*]}] action='降 2 路并重排这些组'" >> "$LOG"
    par=$MIN_PAR; downgrades=$((downgrades+1)); reruns=$((reruns+${#oom_tags[@]}))
    queue+=("${oom_tags[@]}")
    for spec in "${oom_tags[@]}"; do tag=$(echo "$spec" | cut -d'|' -f4); rm -f "$RES/.row.$tag"; done
  fi
  # 安全阀：重排超过 6 次仍 OOM 就停止（如实记录，不伪造）
  if [ "$reruns" -gt 6 ]; then
    echo "[$(date -u +%FT%TZ)] ABORT alias=$ALIAS reruns=$reruns 仍 OOM；未执行组=${#queue[@]}" >> "$LOG"
    break
  fi
done
wall1=$(date +%s)

# ---- 汇总 TSV：从 JSON 解析（runner 失败时 JSON 可能缺失 → 该格记 NOT-RUN） ----
"$PY" - "$RES" "$TSV" <<'PYEOF'
import json, os, sys
res, tsv = sys.argv[1], sys.argv[2]
rows = []
for fn in sorted(os.listdir(res)):
    if not fn.endswith('.json'):
        continue
    tag = fn[:-5]
    try:
        with open(os.path.join(res, fn)) as fp:
            j = json.load(fp)
    except Exception:
        rows.append([tag, '?', '?', '?', '?', '-', '-', '-', '-', '-', 'LOAD-FAIL', '-', '-'])
        continue
    bits = '32' if '-m32' in j.get('flags', []) else '64'
    rows.append([tag, j.get('host', '?'), j.get('cxx', '?'), j.get('opt', '?'),
                 ' '.join(j.get('flags', [])), j.get('pass', 0), j.get('fail', 0),
                 j.get('skip', 0), j.get('total', 0), j.get('elapsed', 0),
                 j.get('elapsed', 0), '-', j.get('stdref_cxx') or 'NONE'])
rows.sort(key=lambda r: r[0])
with open(tsv, 'w') as fp:
    for r in rows:
        fp.write('\t'.join(str(x) for x in r) + '\n')
PYEOF

ngroups=$(wc -l < "$TSV")
echo "----------------------------------------------------------------" | tee -a "$LOG"
echo "MATRIX-SUMMARY alias=$ALIAS tsv_rows=$ngroups expected=$N wall=$((wall1-wall0))s par_final=$par downgrades=$downgrades reruns=$reruns attempts=$attempts disk_avail=$(avail_disk)MB" | tee -a "$LOG"
echo "=== matrix-<alias>.tsv ===" | tee -a "$LOG"
cat "$TSV" | tee -a "$LOG"
echo "[$(date -u +%FT%TZ)] MATRIX-DONE alias=$ALIAS wall=$((wall1-wall0))s" >> "$LOG"
