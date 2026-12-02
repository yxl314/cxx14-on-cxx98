#!/bin/bash
# ============================================================================
# drive_matrix.sh —— 跨系统矩阵驱动（Linux 侧编排）
#
# 做法：把当前工作树的 src/ + tools/cross_matrix/run_group.py 打包同步到各目标
# 机，在目标机上用 run_group.py 逐组（编译器 × 64/32）编译并运行 82 个 C++98
# gtest 运行时用例，收集每组 RESULT 行与 JSON 到本地 results 目录。
#
# 用法：
#   tools/cross_matrix/drive_matrix.sh [--only HOSTS] [--jobs N]
#       [--results DIR] [--skip-stage]
#
#   HOSTS ∈ ubuntu26,ubuntu22,ubuntu16,centos6,macos,win11（逗号分隔）
#
# MSVC cl 19.51 的 x64/x86 矩阵由 tools/msvc/run_matrix.sh 单独驱动（见 README）。
# ============================================================================
set -u

HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
ONLY=""
JOBS=2
RESULTS=""
SKIP_STAGE=0
STAGE_TAR="/tmp/cxx14-p7-matrix-src.tgz"

while [ $# -gt 0 ]; do
  case "$1" in
    --only) ONLY="$2"; shift 2 ;;
    --jobs) JOBS="$2"; shift 2 ;;
    --results) RESULTS="$2"; shift 2 ;;
    --skip-stage) SKIP_STAGE=1; shift ;;
    *) echo "unknown arg: $1"; exit 2 ;;
  esac
done
[ -z "$RESULTS" ] && RESULTS="$REPO/tools/cross_matrix/out/$(date +%Y%m%d-%H%M%S)"
mkdir -p "$RESULTS"

want() { [ -z "$ONLY" ] && return 0; case ",$ONLY," in *",$1,"*) return 0 ;; *) return 1 ;; esac; }

# ---------------------------------------------------------------------------
# 组定义：label|cxx|flags（每行一组；Linux/macOS 通用）
# ---------------------------------------------------------------------------
LINUX_GROUPS='gcc64|g++|
clang64|clang++|
gcc32|g++|-m32
clang32|clang++|-m32'
MAC_GROUPS='clang64|/usr/bin/clang++||-lc++abi
gnu-gcc14-64|/usr/local/bin/g++-14|'
WIN_GROUPS='mingw-gcc64|/ucrt64/bin/g++.exe|
mingw-gcc32|/mingw32/bin/g++.exe|
mingw-clang64|/ucrt64/bin/clang++.exe|'

# ---------------------------------------------------------------------------
# 1. 打包源码（不含 .git / build / third_party/gcc-6.4：矩阵只跑运行时测试）
# ---------------------------------------------------------------------------
if [ "$SKIP_STAGE" -eq 0 ]; then
  echo "== 打包源码 -> $STAGE_TAR"
  tar czf "$STAGE_TAR" -C "$REPO" \
      --exclude='src/third_party/gcc-6.4' \
      src tools/cross_matrix/run_group.py || exit 1
fi

# 生成远端执行脚本：$1=style(linux/win) $2=groups $3=远端根 $4=python
emit_script() {
  local style="$1" groups="$2" root="$3" py="$4"
  echo '#!/bin/bash'
  echo 'set -u'
  if [ "$style" = "win" ]; then
    echo 'export PATH=/ucrt64/bin:/mingw32/bin:/usr/bin:/bin'
  fi
  echo "cd '$root' || exit 9"
  echo "mkdir -p '$root/out'"
  while IFS='|' read -r label cxx flags lflags; do
    [ -z "$label" ] && continue
    echo "echo '== GROUP $label'"
    echo "\"$py\" tools/cross_matrix/run_group.py --repo . --cxx '$cxx' --label '$label' --extra-flags='$flags' --link-flags='$lflags' --jobs $JOBS --out /tmp/cxx14-grp-$label --json '$root/out/$label.json' 2>&1 | tee '$root/out/$label.log'"
  done <<< "$groups"
}

# 远端同步并执行：$1=ssh host $2=远端根 $3=groups $4=style $5=python $6=结果子目录名
run_host() {
  local host="$1" root="$2" groups="$3" style="$4" py="$5" tag="$6"
  local out="$RESULTS/$tag"
  mkdir -p "$out"
  echo "== [$tag] 同步源码 -> $host:$root"
  if [ "$style" = "win" ]; then
    ssh "$host" '"D:\Program Files\msys2\usr\bin\bash.exe" -lc "rm -rf /c/Users/wpx/p7-matrix && mkdir -p /c/Users/wpx/p7-matrix"' >/dev/null 2>&1
    scp -q "$STAGE_TAR" "$host:C:/Users/wpx/p7-matrix/src.tgz" >/dev/null 2>&1
    ssh "$host" '"D:\Program Files\msys2\usr\bin\bash.exe" -lc "cd /c/Users/wpx/p7-matrix && tar xzf src.tgz && rm -f src.tgz"' >/dev/null 2>&1
  else
    ssh "$host" "rm -rf '$root' && mkdir -p '$root'" >/dev/null 2>&1
    scp -q "$STAGE_TAR" "$host:$root/src.tgz" >/dev/null 2>&1
    ssh "$host" "cd '$root' && tar xzf src.tgz && rm -f src.tgz" >/dev/null 2>&1
  fi
  local script="/tmp/emit-$tag.sh"
  emit_script "$style" "$groups" "$root" "$py" > "$script"
  if [ "$style" = "win" ]; then
    scp -q "$script" "$host:C:/Users/wpx/p7-matrix/run_groups.sh" >/dev/null 2>&1
    ssh "$host" '"D:\Program Files\msys2\usr\bin\bash.exe" -lc "cd /c/Users/wpx/p7-matrix && bash run_groups.sh"' > "$RESULTS/$tag.log" 2>&1
    scp -q -r "$host:C:/Users/wpx/p7-matrix/out" "$out" >/dev/null 2>&1 || true
  else
    scp -q "$script" "$host:$root/run_groups.sh" >/dev/null 2>&1
    ssh "$host" "cd '$root' && bash run_groups.sh" > "$RESULTS/$tag.log" 2>&1
    scp -q -r "$host:$root/out/." "$out/" >/dev/null 2>&1 || true
  fi
  rm -f "$script"
  echo "== [$tag] 完成（日志 $RESULTS/$tag.log）"
}

# 本机（Ubuntu 26.04）直接跑，不走 ssh
run_local() {
  local out="$RESULTS/ubuntu26-local"; mkdir -p "$out"
  while IFS='|' read -r label cxx flags lflags; do
    [ -z "$label" ] && continue
    echo "== GROUP ubuntu26-$label"
    python3 "$REPO/tools/cross_matrix/run_group.py" --repo "$REPO" \
      --cxx "$cxx" --label "ubuntu26-$label" --extra-flags="$flags" --link-flags="$lflags" --jobs "$JOBS" \
      --out "/tmp/cxx14-grp-ubuntu26-$label" --json "$out/ubuntu26-$label.json" \
      2>&1 | tee "$out/ubuntu26-$label.log"
    rm -rf "/tmp/cxx14-grp-ubuntu26-$label"
  done <<< "$LINUX_GROUPS"
}

# ---------------------------------------------------------------------------
# 2. 并行启动
# ---------------------------------------------------------------------------
PIDS=()
TAGS=()

if want ubuntu26; then ( run_local ) > "$RESULTS/ubuntu26-local.console.log" 2>&1 & PIDS+=($!); TAGS+=("ubuntu26-local"); fi
if want ubuntu22; then ( run_host ubuntu22 '/home/wpx/cxx14-p7-matrix' "$LINUX_GROUPS" linux python3 ubuntu22 ) & PIDS+=($!); TAGS+=("ubuntu22"); fi
if want ubuntu16; then ( run_host ubuntu16 '/home/wpx/cxx14-p7-matrix' "$LINUX_GROUPS" linux python3 ubuntu16 ) & PIDS+=($!); TAGS+=("ubuntu16"); fi
if want centos6; then ( run_host centos6 '/home/wpx/cxx14-p7-matrix' "$LINUX_GROUPS" linux /usr/local/bin/python3.11 centos6 ) & PIDS+=($!); TAGS+=("centos6"); fi
if want macos; then ( run_host macos '/Users/wpx/cxx14-p7-matrix' "$MAC_GROUPS" linux python3 macos ) & PIDS+=($!); TAGS+=("macos"); fi
if want win11; then ( run_host win11 '/c/Users/wpx/p7-matrix' "$WIN_GROUPS" win /ucrt64/bin/python3 win11-mingw ) & PIDS+=($!); TAGS+=("win11-mingw"); fi

echo "== 等待 ${#PIDS[@]} 个目标机完成：${TAGS[*]}"
for i in "${!PIDS[@]}"; do
  if wait "${PIDS[$i]}"; then echo "  done: ${TAGS[$i]}"; else echo "  FAILED: ${TAGS[$i]}"; fi
done

# ---------------------------------------------------------------------------
# 3. 汇总
# ---------------------------------------------------------------------------
SUMMARY="$RESULTS/summary.tsv"
printf 'host\tlabel\tpass\tfail\ttotal\twarnings\telapsed\n' > "$SUMMARY"
shopt -s nullglob
for j in "$RESULTS"/*/*.json; do
  python3 - "$j" >> "$SUMMARY" <<'PY'
import json, os, sys
p = sys.argv[1]
host = os.path.basename(os.path.dirname(p))
try:
    d = json.load(open(p))
except Exception:
    print("%s\t%s\tPARSE-FAIL\t-\t-\t-\t-" % (host, os.path.basename(p)))
    sys.exit(0)
print("%s\t%s\t%s\t%s\t%s\t%s\t%s" % (host, d.get("label", "?"),
      d.get("pass", "?"), d.get("fail", "?"), d.get("total", "?"),
      d.get("warnings", "?"), d.get("elapsed", "?")))
PY
done
echo "== 结果目录：$RESULTS"
cat "$SUMMARY"
