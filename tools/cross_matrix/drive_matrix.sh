#!/bin/bash
# ============================================================================
# drive_matrix.sh —— 跨系统矩阵驱动（Linux 侧编排；串行锁 + 串行测试）
#
# 做法：把当前工作树按**新布局**（include/ tests/ third_party/ src/ +
# tools/cross_matrix/run_group.py）打包同步到各目标机，在目标机上用
# run_group.py 逐组（编译器 × 64/32 × Debug/O1/O2/O3）编译并运行当前树公开
# 模块的 C++98 gtest 运行时用例（实际数量以 run_group.py 当次发现为准：
# 当前树 319 = 310 native + 9 win32-emulation；历史 MSVC 86 口径已过期，
# 跨系统 Linux/macOS/MinGW 一律不得写死用例数）。
#
# 串行保证（task-26 B2 硬性要求）：
#   * 每台机器一个锁文件（本机在 <CXX14_MATRIX_WORK>/locks/<host>.lock；远程在
#     该机持久盘 root 旁的 <root>.<host>.lock，均由 host_lock_file 统一生成），
#     执行整台机器的矩阵前用 flock 加锁（无 flock 时退化为 mkdir 原子锁），
#     同一台机器同一时间只允许一个矩阵进程；不同机器可以并行；
#   * 每台机器内部逐组串行（for 循环，无 & 并发，也无跨组后台进程）；
#   * run_group.py 自身是单进程编译 + 单进程运行（逐用例串行，无 -jN 测试并发）；
#   * 锁获取/等待/释放与每组开始/结束都打印 UTC 时间戳，作为串行执行证据
#     （证据文件：<results>/serial.log 与各 <host>.log）。
#
# 优化级别（task-26 B3.2）：--opts 默认 "Debug O1 O2 O3"，每组用 run_group.py
# --opt 显式传优化级别并把真实 flags 记录进 JSON。
#
# 用法：
#   tools/cross_matrix/drive_matrix.sh [--only HOSTS] [--opts "Debug O1 O2 O3"]
#       [--jobs N] [--results DIR] [--exclude FILE]
#       [--lock-timeout SEC] [--dry-run] [--help]
#
# 零容忍口径：本编排器**没有任何阶段跳过开关**（历史阶段跳过参数已删除，传入即
# 按未知参数退出 2）。排除项（--exclude / 组表未列）不是放行、不是通过；退出码 0
# 仅表示组表内每个组合都真实执行且 PASS，未执行/被排除的组合不得计入通过证据。
#
#   HOSTS ∈ ubuntu26,ubuntu22,ubuntu16,centos6,macos,win11,honor（逗号分隔）
#   --exclude FILE：P28 预检生成的排除清单（host|label|opt|reason，host 可用 *），
#      被剔除的组合不执行、单独记录到 <results>/exclusions.tsv，不伪造 UNSUPPORTED。
#   --dry-run：只打印各目标机将执行的脚本与组合数，不做 tar/scp/ssh、不跑矩阵。
#
# 工作目录（禁止使用系统临时盘；全部落在持久磁盘）：
#   CXX14_MATRIX_WORK 本机 stage/lock/scripts/results 根，默认
#                    /home/wpx/桌面/tmp/cxx14-matrix-work；
#   HONOR_ROOT        honor 持久工作根，默认 /home/wpx/cxx14-matrix-work。
#   stage tar、本机机器锁、生成脚本、每组中间构建都由这两处派生；不静默回退到
#   系统临时目录。
#
# MSVC cl 19.51 的 x64/x86 矩阵由 tools/msvc/run_matrix.sh 单独驱动（见 README）。
# ============================================================================
set -uo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
ONLY=""
OPTS="${CXX14_MATRIX_OPTS:-Debug O1 O2 O3}"
JOBS="${CXX14_MATRIX_JOBS:-1}"   # 串行运行器：仅作兼容参数，>1 也不会并发
RESULTS=""
DRY_RUN=0
SUMMARIZE_ONLY=0
EXCLUDE_FILE=""
LOCK_TIMEOUT="${CXX14_MATRIX_LOCK_TIMEOUT:-21600}"
# 持久磁盘工作目录（用户禁止系统临时盘）：stage/lock/scripts/results 全部派生于此。
MATRIX_WORK="${CXX14_MATRIX_WORK:-/home/wpx/桌面/tmp/cxx14-matrix-work}"
STAGE_TAR="$MATRIX_WORK/src.tgz"
# [PURE98-PATHS] 源码打包清单：新布局四目录 + 运行器。dry-run 打印同一清单，
# 校验器（validate_matrix_plan.py）据此断言 tar 含 include/tests/third_party/src，
# 防止「只打包 src/ 旧树 → 目标机 TU=0 + ENV-FAIL」回归。
PACKAGE_PATHS="include tests third_party src tools/cross_matrix/run_group.py"
PACKAGE_EXCLUDES="--exclude=third_party/gcc-6.4"
SSH_OPTS="-o BatchMode=yes -o ConnectTimeout=10"
SCP_OPTS="-q -o BatchMode=yes -o ConnectTimeout=10"

# 目标机配置（P28 预检后按实际工具链调整；未列出的组合不在此处伪造）
UBUNTU26_ONLY_LOCAL="${CXX14_UBUNTU26_LOCAL:-1}"   # 1 = 本机即 Ubuntu 26.04
LINUX_ROOT=/home/wpx/cxx14-p7-matrix
MAC_ROOT=/Users/wpx/cxx14-p7-matrix
WIN_ROOT_UNIX=/c/Users/wpx/p7-matrix
WIN_ROOT_WIN='C:/Users/wpx/p7-matrix'
# honor 真机（P28 预检）：aarch64 / 只允许 2 核；密码登录默认目标见 README。
HONOR_SSH="${HONOR_SSH:-honor@192.168.5.30}"
HONOR_ROOT="${HONOR_ROOT:-/home/wpx/cxx14-matrix-work}"   # honor 持久磁盘构建/结果根，不写仓库
HONOR_PY="${HONOR_PY:-python3}"
HONOR_BUILD_JOBS="${HONOR_BUILD_JOBS:-2}"

LINUX_GROUPS='gcc64|g++|
clang64|clang++|
gcc32|g++|-m32
clang32|clang++|-m32'
MAC_GROUPS='clang64|/usr/bin/clang++||-lc++abi
gnu-gcc14-64|/usr/local/bin/g++-14|'
WIN_GROUPS='mingw-gcc64|/ucrt64/bin/g++.exe|
mingw-gcc32|/mingw32/bin/g++.exe|
mingw-clang64|/ucrt64/bin/clang++.exe|'
# honor 设备（aarch64 仅 64 位、只允许 2 核）：默认只列真实存在的 64 位组；
# 32 位组合按 P28 预检排除清单剔除，不在执行器里伪造 UNSUPPORTED。可用 HONOR_GROUPS 覆盖。
HONOR_GROUPS="${HONOR_GROUPS:-gcc64|g++|
clang64|clang++|}"

usage() {
  awk 'NR > 1 { if ($0 ~ /^#/) { sub(/^# ?/, ""); if ($0 !~ /^=+$/) print } else { exit } }' "$0"
  exit 0
}

while [ $# -gt 0 ]; do
  case "$1" in
    --only)         ONLY="$2"; shift 2 ;;
    --opts)         OPTS="$2"; shift 2 ;;
    --jobs)         JOBS="$2"; shift 2 ;;
    --results)      RESULTS="$2"; shift 2 ;;
    --exclude)      EXCLUDE_FILE="$2"; shift 2 ;;
    --lock-timeout) LOCK_TIMEOUT="$2"; shift 2 ;;
    --dry-run)      DRY_RUN=1; shift ;;
    --summarize-only) SUMMARIZE_ONLY=1; shift ;;
    -h|--help)      usage ;;
    *) echo "unknown arg: $1 (see --help)"; exit 2 ;;
  esac
done

case "$JOBS" in ''|*[!0-9]*) echo "[drive_matrix] ERROR: --jobs 必须是正整数" >&2; exit 2 ;; esac
# --opts 显式空串表示使用默认四档（Debug O1 O2 O3）；正常矩阵请显式传四档或子集。
[ -z "$OPTS" ] && OPTS="Debug O1 O2 O3"
if [ -n "$EXCLUDE_FILE" ] && [ ! -f "$EXCLUDE_FILE" ]; then
  echo "[drive_matrix] ERROR: --exclude 文件不存在：$EXCLUDE_FILE" >&2
  exit 2
fi

[ -z "$RESULTS" ] && RESULTS="$MATRIX_WORK/results/$(date +%Y%m%d-%H%M%S)"
mkdir -p "$RESULTS"
PLAN_DIR="$RESULTS/plan"
mkdir -p "$PLAN_DIR"
SERIAL_LOG="$RESULTS/serial.log"
EXCLUSIONS_TSV="$RESULTS/exclusions.tsv"
printf 'host\tlabel\topt\treason\n' > "$EXCLUSIONS_TSV"

want() { [ -z "$ONLY" ] && return 0; case ",$ONLY," in *",$1,"*) return 0 ;; *) return 1 ;; esac; }

host_groups() {
  case "$1" in
    macos) echo "$MAC_GROUPS" ;;
    win11) echo "$WIN_GROUPS" ;;
    honor) echo "$HONOR_GROUPS" ;;
    *)     echo "$LINUX_GROUPS" ;;
  esac
}
host_root() {
  case "$1" in
    ubuntu26) echo "$REPO" ;;
    macos)    echo "$MAC_ROOT" ;;
    win11)    echo "$WIN_ROOT_UNIX" ;;
    honor)    echo "$HONOR_ROOT" ;;
    *)        echo "$LINUX_ROOT" ;;
  esac
}

# 机器锁：本机放持久工作目录；远程放该机持久 root 旁的兄弟文件。
# 远程 root 在同步前会被 rm -rf，所以锁不能放 root 内；兄弟路径不会被清掉。
host_lock_file() {
  case "$1" in
    ubuntu26) echo "$MATRIX_WORK/locks/ubuntu26.lock" ;;
    ubuntu22|ubuntu16|centos6) echo "$LINUX_ROOT.$1.lock" ;;
    macos)    echo "$MAC_ROOT.$1.lock" ;;
    win11)    echo "$WIN_ROOT_UNIX.$1.lock" ;;
    honor)    echo "$HONOR_ROOT.$1.lock" ;;
    *)        echo "$MATRIX_WORK/locks/$1.lock" ;;
  esac
}
host_py() {
  case "$1" in
    centos6) echo /usr/local/bin/python3.11 ;;
    win11)   echo /ucrt64/bin/python3 ;;
    honor)   echo "$HONOR_PY" ;;
    *)       echo python3 ;;
  esac
}
host_style() {
  case "$1" in
    ubuntu26) echo local ;;
    win11)    echo win ;;
    *)        echo remote ;;
  esac
}

# P28 排除清单：host|label|opt|reason；host=* 匹配所有机器
is_excluded() {  # $1=host $2=label $3=opt → 命中则输出 reason 并返回 0
  local host="$1" label="$2" opt="$3"
  [ -z "$EXCLUDE_FILE" ] && return 1
  awk -F'|' -v h="$host" -v l="$label" -v o="$opt" '
    /^[[:space:]]*#/ || NF < 3 { next }
    ($1 == h || $1 == "*") && $2 == l && $3 == o { print $4; found = 1 }
    END { exit(found ? 0 : 1) }
  ' "$EXCLUDE_FILE" | head -n 1
}

# 组 × 优化级别 → "label|opt" 列表；被 P28 排除的组合写入 exclusions.tsv
plan_combos() {  # $1=host
  local host="$1" label cxx flags lflags opt reason
  host_groups "$host" | while IFS='|' read -r label cxx flags lflags; do
    [ -z "$label" ] && continue
    for opt in $OPTS; do
      if reason=$(is_excluded "$host" "$label" "$opt"); then
        printf '%s\t%s\t%s\t%s\n' "$host" "$label" "$opt" "$reason" >> "$EXCLUSIONS_TSV"
      else
        printf '%s\t%s\n' "$label" "$opt"
      fi
    done
  done
}

# ---------------------------------------------------------------------------
# 生成目标机执行脚本（含机器锁、串行循环、UTC 时间戳证据）；$1=host $2=outdir
# ---------------------------------------------------------------------------
emit_script() {  # $1=host $2=脚本内结果目录
  local host="$1" outdir="$2" style root py groups lock build_jobs=""
  style=$(host_style "$host")
  root=$(host_root "$host")
  py=$(host_py "$host")
  groups=$(host_groups "$host")
  lock=$(host_lock_file "$host")
  if [ "$host" = "honor" ]; then
    build_jobs="export CMAKE_BUILD_PARALLEL_LEVEL=$HONOR_BUILD_JOBS; export MAKEFLAGS=-j$HONOR_BUILD_JOBS"
  fi

  cat <<'EOS'
#!/bin/bash
# 由 drive_matrix.sh 生成：机器级串行锁 + 组/优化级别串行循环 + UTC 时间戳。
set -uo pipefail
ts() { date -u +%Y-%m-%dT%H:%M:%SZ; }
EOS
  printf 'HOST=%q\n' "$host"
  printf 'ROOT=%q\n' "$root"
  printf 'OUT=%q\n' "$outdir"
  printf 'PY=%q\n' "$py"
  printf 'STYLE=%q\n' "$style"
  printf 'LOCK=%q\n' "$lock"
  printf 'LOCK_TIMEOUT=%q\n' "$LOCK_TIMEOUT"
  printf 'OPTS=%q\n' "$OPTS"
  printf 'JOBS=%q\n' "$JOBS"
  printf '%s\n' "$build_jobs"
  cat <<'EOS'

# ---- 机器级串行锁：flock 优先，无 flock 时用 mkdir 原子锁退化 ----
LOCK_MODE=""
lock_release() {
  if [ "$LOCK_MODE" = "flock" ]; then
    echo "[$(ts)] LOCK-RELEASE host=$HOST lock=$LOCK"
  elif [ "$LOCK_MODE" = "mkdir" ]; then
    rmdir "$LOCK.d" 2>/dev/null || true
    echo "[$(ts)] LOCK-RELEASE host=$HOST lock=$LOCK.d"
  fi
}
trap 'rc=$?; lock_release; exit $rc' EXIT INT TERM
lock_acquire() {
  echo "[$(ts)] LOCK-WAIT host=$HOST lock=$LOCK timeout=${LOCK_TIMEOUT}s"
  mkdir -p "$(dirname "$LOCK")"
  if command -v flock >/dev/null 2>&1; then
    exec 9>"$LOCK"
    if ! flock -w "$LOCK_TIMEOUT" 9; then
      echo "[$(ts)] LOCK-TIMEOUT host=$HOST lock=$LOCK"
      LOCK_MODE=""
      exit 75
    fi
    LOCK_MODE="flock"
  else
    local waited=0
    while ! mkdir "$LOCK.d" 2>/dev/null; do
      sleep 5
      waited=$((waited + 5))
      if [ "$waited" -ge "$LOCK_TIMEOUT" ]; then
        echo "[$(ts)] LOCK-TIMEOUT host=$HOST lock=$LOCK.d"
        LOCK_MODE=""
        exit 75
      fi
    done
    LOCK_MODE="mkdir"
  fi
  echo "[$(ts)] LOCK-ACQUIRED host=$HOST lock=$LOCK mode=$LOCK_MODE pid=$$"
}

if [ "$STYLE" = "win" ]; then
  export PATH=/ucrt64/bin:/mingw32/bin:/usr/bin:/bin
fi
cd "$ROOT" || { echo "[$(ts)] ERROR cd $ROOT failed"; exit 9; }
GRP_ROOT="$OUT/.work"
mkdir -p "$OUT" "$GRP_ROOT"
echo "[$(ts)] HOST-START host=$HOST root=$ROOT python=$PY opts=[$OPTS] grp_root=$GRP_ROOT"
lock_acquire

FAIL=0
TOTAL=0
while IFS='|' read -r label cxx flags lflags; do
  [ -z "$label" ] && continue
  for opt in $OPTS; do
    TOTAL=$((TOTAL + 1))
    tag="$HOST-$label-$opt"
    echo "[$(ts)] GROUP-START host=$HOST label=$tag opt=$opt cxx=$cxx flags=$flags link_flags=$lflags"
    grc=0
    "$PY" "$ROOT/tools/cross_matrix/run_group.py" --repo "$ROOT" --cxx "$cxx" \
      --label "$tag" --opt "$opt" --extra-flags="$flags" --link-flags="$lflags" \
      --jobs "$JOBS" --out "$GRP_ROOT/$tag" \
      --json "$OUT/$tag.json" --fail-log "$OUT/$tag.fail.log" \
      2>&1 | tee "$OUT/$tag.log"
    grc=${PIPESTATUS[0]}
    echo "[$(ts)] GROUP-END host=$HOST label=$tag opt=$opt rc=$grc"
    [ "$grc" -eq 0 ] || FAIL=1
    rm -rf "$GRP_ROOT/$tag"
  done
done <<'GEOF'
EOS
  printf '%s\n' "$groups"
  cat <<'EOS'
GEOF

echo "[$(ts)] HOST-DONE host=$HOST combos=$TOTAL fail=$FAIL"
lock_release
LOCK_MODE=""
exit $FAIL
EOS
}

# ---------------------------------------------------------------------------
# 执行一台机器：$1=host
# ---------------------------------------------------------------------------
run_host() {  # $1=host
  local host="$1" style root script log rc outdir remote_root ssh_host
  style=$(host_style "$host")
  root=$(host_root "$host")
  mkdir -p "$MATRIX_WORK/scripts"
  script="$MATRIX_WORK/scripts/$host.sh"
  log="$RESULTS/$host.log"
  ssh_host="$host"
  [ "$host" = "honor" ] && ssh_host="$HONOR_SSH"
  if [ "$style" != "local" ]; then
    local probe="true"
    [ "$style" = "win" ] && probe="cmd /c exit 0"
    if ! ssh $SSH_OPTS "$ssh_host" "$probe" >/dev/null 2>&1; then
      echo "== [$host] ERROR: ssh 不可达（$ssh_host），跳过该机器"
      return 1
    fi
  fi

  if [ "$style" = "local" ]; then
    outdir="$RESULTS/$host"
    mkdir -p "$outdir"
    emit_script "$host" "$outdir" > "$script"
    echo "== [$host] 本机执行（机器锁 + 串行组合）"
    echo "[$(date -u +%Y-%m-%dT%H:%M:%SZ)] host=$host LAUNCH local script=$script log=$log" | tee -a "$SERIAL_LOG"
    bash "$script" > "$log" 2>&1
    rc=$?
    echo "[$(date -u +%Y-%m-%dT%H:%M:%SZ)] host=$host DONE local rc=$rc" | tee -a "$SERIAL_LOG"
  elif [ "$style" = "win" ]; then
    outdir="$root/out"
    emit_script "$host" "$outdir" > "$script"
    echo "== [$host] 同步源码 -> win11（msys2 bash）"
    ssh $SSH_OPTS "$ssh_host" '"D:\Program Files\msys2\usr\bin\bash.exe" -lc "rm -rf /c/Users/wpx/p7-matrix && mkdir -p /c/Users/wpx/p7-matrix"' >/dev/null 2>&1
    scp $SCP_OPTS "$STAGE_TAR" "$ssh_host:C:/Users/wpx/p7-matrix/src.tgz" >/dev/null 2>&1
    ssh $SSH_OPTS "$ssh_host" '"D:\Program Files\msys2\usr\bin\bash.exe" -lc "cd /c/Users/wpx/p7-matrix && tar xzf src.tgz && rm -f src.tgz"' >/dev/null 2>&1
    scp $SCP_OPTS "$script" "$ssh_host:C:/Users/wpx/p7-matrix/run_groups.sh" >/dev/null 2>&1
    echo "[$(date -u +%Y-%m-%dT%H:%M:%SZ)] host=$host LAUNCH remote log=$log" | tee -a "$SERIAL_LOG"
    ssh $SSH_OPTS "$ssh_host" '"D:\Program Files\msys2\usr\bin\bash.exe" -lc "cd /c/Users/wpx/p7-matrix && bash run_groups.sh"' > "$log" 2>&1
    rc=$?
    echo "[$(date -u +%Y-%m-%dT%H:%M:%SZ)] host=$host DONE remote rc=$rc" | tee -a "$SERIAL_LOG"
    mkdir -p "$RESULTS/$host"
    scp $SCP_OPTS -r "$ssh_host:$WIN_ROOT_WIN/out/." "$RESULTS/$host/" >/dev/null 2>&1 || true
  else
    remote_root="$root"
    outdir="$remote_root/out"
    emit_script "$host" "$outdir" > "$script"
    echo "== [$host] 同步源码 -> $host:$remote_root"
    ssh $SSH_OPTS "$ssh_host" "rm -rf '$remote_root' && mkdir -p '$remote_root'" >/dev/null 2>&1
    scp $SCP_OPTS "$STAGE_TAR" "$ssh_host:$remote_root/src.tgz" >/dev/null 2>&1
    ssh $SSH_OPTS "$ssh_host" "cd '$remote_root' && tar xzf src.tgz && rm -f src.tgz" >/dev/null 2>&1
    scp $SCP_OPTS "$script" "$ssh_host:$remote_root/run_groups.sh" >/dev/null 2>&1
    echo "[$(date -u +%Y-%m-%dT%H:%M:%SZ)] host=$host LAUNCH remote log=$log" | tee -a "$SERIAL_LOG"
    ssh $SSH_OPTS "$ssh_host" "cd '$remote_root' && bash run_groups.sh" > "$log" 2>&1
    rc=$?
    echo "[$(date -u +%Y-%m-%dT%H:%M:%SZ)] host=$host DONE remote rc=$rc" | tee -a "$SERIAL_LOG"
    mkdir -p "$RESULTS/$host"
    scp $SCP_OPTS -r "$ssh_host:$remote_root/out/." "$RESULTS/$host/" >/dev/null 2>&1 || true
  fi
  rm -f "$script"
  return "$rc"
}

# ---------------------------------------------------------------------------
# 0. 目标机清单 + 组合计划（P28 排除清单在此一次性应用并记录）
# ---------------------------------------------------------------------------
HOSTS=""
[ "$UBUNTU26_ONLY_LOCAL" = "1" ] && want ubuntu26 && HOSTS="$HOSTS ubuntu26"
for h in ubuntu22 ubuntu16 centos6 macos win11 honor; do
  want "$h" && HOSTS="$HOSTS $h"
done
HOSTS="${HOSTS# }"
[ -z "$HOSTS" ] && { echo "[drive_matrix] ERROR: --only 未匹配任何目标机"; exit 2; }

for h in $HOSTS; do
  plan_combos "$h" > "$PLAN_DIR/$h.tsv"
done
total_combos=$(cat "$PLAN_DIR"/*.tsv | wc -l)
excluded=$(($(wc -l < "$EXCLUSIONS_TSV") - 1))
opt_count=$(echo $OPTS | wc -w)
theoretical=$(( $(echo "$HOSTS" | wc -w) * 4 * opt_count ))   # gcc/clang × 64/32 × opts
unlisted=$((theoretical - total_combos - excluded))
[ "$unlisted" -lt 0 ] && unlisted=0

if [ "$DRY_RUN" -eq 1 ]; then
  echo "== dry-run：opts=[$OPTS] hosts=[$HOSTS] jobs=$JOBS lock_timeout=${LOCK_TIMEOUT}s"
  [ -n "$EXCLUDE_FILE" ] && echo "   exclude=$EXCLUDE_FILE"
  for h in $HOSTS; do
    n=$(wc -l < "$PLAN_DIR/$h.tsv")
    echo "-- [$h] style=$(host_style "$h") root=$(host_root "$h") python=$(host_py "$h") combos=$n"
    sed 's/^/     combo: /' "$PLAN_DIR/$h.tsv"
  done
  echo "== dry-run：理论 $theoretical，组表有效 $total_combos，P28 排除 $excluded，组表未列 $unlisted（未列项=组表未声明的结构性排除，口径见 matrix_plan.json；不在执行器伪造 UNSUPPORTED）"
  echo "== dry-run：源码打包清单（不执行 tar/scp/ssh）"
  echo "   tar czf \$STAGE_TAR -C \$REPO $PACKAGE_EXCLUDES $PACKAGE_PATHS"
  first=$(echo "$HOSTS" | awk '{print $1}')
  echo "== dry-run：$first 将执行的脚本（不执行）"
  echo "----- $first -----"
  emit_script "$first" "$RESULTS/$first"
  echo "----- end -----"
  exit 0
fi

# ---------------------------------------------------------------------------
# 1. 打包源码（不含 .git / build / third_party/gcc-6.4：矩阵只跑运行时测试）
# ---------------------------------------------------------------------------
if [ "$SUMMARIZE_ONLY" -eq 1 ]; then
  echo "== summarize-only：只从已有 JSON 重建 summary（不执行测试）"
  HOST_FAIL=0
else
mkdir -p "$MATRIX_WORK"
echo "== 打包源码 -> $STAGE_TAR"
# shellcheck disable=SC2086  # PACKAGE_PATHS/PACKAGE_EXCLUDES 按空格分词是刻意事实
tar czf "$STAGE_TAR" -C "$REPO" $PACKAGE_EXCLUDES $PACKAGE_PATHS || exit 1

# ---------------------------------------------------------------------------
# 2. 每台机器一个后台进程（机器之间可并行；机器内部由脚本内锁 + 串行循环保证）
# ---------------------------------------------------------------------------
PIDS=()
TAGS=()
for h in $HOSTS; do
  ( run_host "$h" ) > "$RESULTS/$h.console.log" 2>&1 &
  PIDS+=($!)
  TAGS+=("$h")
done

echo "== 等待 ${#PIDS[@]} 个目标机完成：${TAGS[*]}"
HOST_FAIL=0
for i in "${!PIDS[@]}"; do
  if wait "${PIDS[$i]}"; then
    echo "  done: ${TAGS[$i]}"
  else
    echo "  FAILED: ${TAGS[$i]}（见 $RESULTS/${TAGS[$i]}.console.log / ${TAGS[$i]}.log）"
    HOST_FAIL=1
  fi
done

fi

# ---------------------------------------------------------------------------
# 3. 汇总（固定路径：summary.tsv / serial.log / exclusions.tsv / <host>.log）
# ---------------------------------------------------------------------------
SUMMARY="$RESULTS/summary.tsv"
printf 'host\tlabel\topt\tpass\tfail\ttotal\twarnings\telapsed\tstatus\n' > "$SUMMARY"
SUMMARY_FAIL=0
SEEN=0
for h in $HOSTS; do
  while IFS=$'\t' read -r label opt; do
    [ -z "$label" ] && continue
    SEEN=$((SEEN + 1))
    json="$RESULTS/$h-$label-$opt.json"
    if [ ! -f "$json" ]; then
      json="$RESULTS/$h/$h-$label-$opt.json"
    fi
    if [ ! -f "$json" ]; then
      printf '%s\t%s\t%s\t-\t-\t-\t-\t-\tMISSING\n' "$h" "$label" "$opt" >> "$SUMMARY"
      SUMMARY_FAIL=1
      continue
    fi
    python3 - "$json" "$h" "$label" "$opt" >> "$SUMMARY" <<'PY'
import json, sys
p, host, label, opt = sys.argv[1:5]
try:
    d = json.load(open(p))
except Exception:
    print("%s\t%s\t%s\t-\t-\t-\t-\t-\tPARSE-FAIL" % (host, label, opt))
    sys.exit(0)
print("%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s" % (
    host, label, opt, d.get("pass", "?"), d.get("fail", "?"),
    d.get("total", "?"), d.get("warnings", "?"), d.get("elapsed", "?"),
    "PASS" if d.get("fail", 1) == 0 else "FAIL"))
PY
    status=$(tail -n 1 "$SUMMARY" | cut -f9)
    [ "$status" = "PASS" ] || SUMMARY_FAIL=1
  done < "$PLAN_DIR/$h.tsv"
done
[ "$SEEN" -eq "$total_combos" ] || SUMMARY_FAIL=1

# 机器日志必须出现 HOST-DONE（锁获取/释放与组合时间戳证据在 <host>.log）
for h in $HOSTS; do
  if ! grep -q "HOST-DONE host=$h" "$RESULTS/$h.log" 2>/dev/null; then
    echo "  WARN: [$h] 日志缺少 HOST-DONE（可能未启动或锁超时，见 $RESULTS/$h.log）"
    HOST_FAIL=1
  fi
done

echo "== 结果目录：$RESULTS"
echo "== 组合口径：理论 $theoretical，组表有效 $total_combos，P28 排除 $excluded，组表未列 $unlisted（未列项=组表未声明的结构性排除，见 matrix_plan.json）"
echo "== 排除清单：$EXCLUSIONS_TSV（$excluded 项；排除≠放行、未执行≠通过，不得计入通过证据）"
echo "== 串行证据：$SERIAL_LOG 与各 <host>.log 内 LOCK-*/GROUP-START/GROUP-END 时间戳"
cat "$SUMMARY"

echo "== 零容忍：退出码 0 仅表示组表内组合全部真实执行且 PASS；排除/未列项不是通过证据。"
if [ "$HOST_FAIL" -ne 0 ] || [ "$SUMMARY_FAIL" -ne 0 ]; then
  echo "== 矩阵未全部完成：host_fail=$HOST_FAIL summary_fail=$SUMMARY_FAIL" >&2
  exit 1
fi
exit 0
