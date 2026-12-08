#!/usr/bin/env bash
# =============================================================================
# run_win11.sh —— Windows (win11, MSVC) 矩阵执行器（Ninja + vcvars 版）
#
# 用法：./run_win11.sh <label> <config> <arch> [额外 cmake 参数...]
#   config : Debug | Release | RelWithDebInfo | MinSizeRel | O1 | O2 | O3
#            （O1/O2/O3 映射为 Release + 对应 /O 旗标；MSVC 无 /O3，O3→/O2）
#   arch   : x64 | Win32
#
# 前提（lead 已探测）：cmake 4.5.1 + ninja 1.13.2 + MSVC 14.51（VS2022 安装在
# D:\Program Files\Microsoft Visual Studio，非默认路径故不能用 VS 生成器）；
# 用 vcvars64/vcvars32 + Ninja 调用。传输：git archive | ssh tar。
#
# 实现要点（task-48 修复）：configure/build/ctest 分成独立 ssh 调用，避免
# cmd 复合命令里 %ERRORLEVEL% 在解析期展开导致 rc 恒 0；build 用 -j 2 控负载；
# ctest 加 --output-on-failure 以便失败项最小复现；结果同时落
#   _matrix/results/win11-<config>-<arch>.txt
#   _matrix/logs/win11-<label>.{cfg,build,ctest}.log
# =============================================================================
set -uo pipefail

LABEL="${1:?label}"; REQ_CONFIG="${2:?config}"; ARCH="${3:?arch}"; shift 3 || true
EXTRA="$*"

REPO="${CXX14_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
OUT="$REPO/_matrix/results"; LOG="$REPO/_matrix/logs"
mkdir -p "$OUT" "$LOG"

SSH="ssh -F $HOME/.ssh/config -o BatchMode=yes -o ConnectTimeout=10 -o ServerAliveInterval=20 win11"
# 并发度：win11 实测 20 logical processors；默认 -j2 保守，可用 CXX14_WIN_JOBS 提高
JOBS="${CXX14_WIN_JOBS:-2}"
WIN_HOME=$($SSH "echo %USERPROFILE%" 2>/dev/null | tr -d '\r' | tail -1)
WIN_BASE="${CXX14_WIN_BASE:-$WIN_HOME\\cxx14-matrix}"
# 唯一 DST：被杀掉的旧 ssh 会话可能在远端残留 cmake/ninja，复用同名目录会
# 出现 cfg.log/build 被占用（"file is being used by another process"）。
# 每次调用用唯一后缀，彻底隔离残留进程。
RUN_TAG="${CXX14_WIN_RUN_TAG:-$$}"
DST="$WIN_BASE\\$LABEL-$RUN_TAG"
VCVARS="D:\\Program Files\\Microsoft Visual Studio\\VC\\Auxiliary\\Build"

case "$ARCH" in
  x64)   VCVARS_BAT="vcvars64.bat" ;;
  Win32) VCVARS_BAT="vcvars32.bat" ;;
  *) echo "未知 arch: $ARCH（x64|Win32）" >&2; exit 2 ;;
esac

case "$REQ_CONFIG" in
  Debug)          CONFIG=Debug;          OPTFLAGS="" ;;
  Release)        CONFIG=Release;        OPTFLAGS="" ;;
  RelWithDebInfo) CONFIG=RelWithDebInfo; OPTFLAGS="" ;;
  MinSizeRel)     CONFIG=MinSizeRel;     OPTFLAGS="" ;;
  O1)             CONFIG=Release;        OPTFLAGS="/O1" ;;
  O2)             CONFIG=Release;        OPTFLAGS="/O2" ;;
  O3)             CONFIG=Release;        OPTFLAGS="/O2" ;;  # MSVC 无 /O3，/O2 即最高
  *) echo "未知 config: $REQ_CONFIG" >&2; exit 2 ;;
esac

RESULT_TXT="$OUT/win11-$REQ_CONFIG-$ARCH.txt"
SNAP_REF="${CXX14_WIN_SNAP_REF:-HEAD}"
SNAP_HEAD=$(git -C "$REPO" rev-parse --short "$SNAP_REF" 2>/dev/null || echo "?")
echo "[matrix-win] $LABEL: config=$REQ_CONFIG arch=$ARCH dst=$DST"

$SSH "if not exist \"$DST\" mkdir \"$DST\"" >/dev/null 2>&1 || true

# ---- 1) 传输快照 ----
# 快照 = HEAD（已提交的矩阵修复都已在 main；其它 agent 并发改工作树，
# 用工作树 tar 会出现 partial/竞争）。远端目录清理是 best-effort：只清
# build/（可能被其他构建短暂占用），tar 覆盖源码树；失败不阻断。
$SSH "if exist \"$DST\" mkdir \"$DST\" >nul 2>&1 & if exist \"$DST\\build\" rd /s /q \"$DST\\build\" >nul 2>&1" >/dev/null 2>&1 || true
# Windows bsdtar 对非 ASCII 路径（UTF-8 中文文件名）报 "Invalid empty pathname"
# 导致快照解包失败（实测 win11；这些文件只含文档，构建/测试/门禁不读取）。
# 导出时用 pathspec exclude 排除非 ASCII 路径，保证快照可用。
SNAP_EXCLUDES=()
while IFS= read -r -d '' _f; do
  if printf '%s' "$_f" | LC_ALL=C grep -qP '[\x80-\xff]'; then
    SNAP_EXCLUDES+=(":(exclude)$_f")
  fi
done < <(git -C "$REPO" ls-tree -r -z --name-only "$SNAP_REF")
echo "[matrix-win] 排除非 ASCII 路径 ${#SNAP_EXCLUDES[@]} 个（Windows tar 限制）" >> "$LOG/$LABEL.snapshot.log"

if ! git -C "$REPO" archive --format=tar "$SNAP_REF" -- . "${SNAP_EXCLUDES[@]}" \
     | $SSH "cd /d \"$DST\" && tar -xf - && echo TAR_OK" >> "$LOG/$LABEL.snapshot.log" 2>&1; then
  echo "RESULT $LABEL config=$REQ_CONFIG arch=$ARCH rc=1 snapshot=FAIL" | tee "$RESULT_TXT"; exit 1
fi

# ---- 2) configure ----
$SSH "chcp 65001 >nul & cd /d \"$DST\" && call \"$VCVARS\\$VCVARS_BAT\" >nul 2>&1 && cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl -DCMAKE_BUILD_TYPE=$CONFIG -DCMAKE_CXX_FLAGS=\"$OPTFLAGS\" -DCXX14_ENABLE_INFRA_TESTS=ON $EXTRA > cfg.log 2>&1" > "$LOG/$LABEL.cfg.ssh.log" 2>&1
CFG_RC=$?
$SSH "cd /d \"$DST\" && type cfg.log" > "$LOG/$LABEL.cfg.log" 2>/dev/null
if [ $CFG_RC -ne 0 ]; then
  echo "RESULT $LABEL config=$REQ_CONFIG arch=$ARCH rc=1 stage=cfg" | tee "$RESULT_TXT"
  tail -5 "$LOG/$LABEL.cfg.log" | sed 's/^/  /' ; exit 1
fi

# ---- 3) build（-j 2 控负载）----
$SSH "chcp 65001 >nul & cd /d \"$DST\" && call \"$VCVARS\\$VCVARS_BAT\" >nul 2>&1 && cmake --build build -j $JOBS > build.log 2>&1" > "$LOG/$LABEL.build.ssh.log" 2>&1
BUILD_RC=$?
$SSH "cd /d \"$DST\" && type build.log" > "$LOG/$LABEL.build.log" 2>/dev/null
WARNS=$(grep -c "warning C" "$LOG/$LABEL.build.log" 2>/dev/null || true)
if [ $BUILD_RC -ne 0 ]; then
  echo "RESULT $LABEL config=$REQ_CONFIG arch=$ARCH rc=1 stage=build warns=$WARNS" | tee "$RESULT_TXT"
  grep -m 8 "error C" "$LOG/$LABEL.build.log" | sed 's/^/  /' ; exit 1
fi

# ---- 4) ctest 全量 ----
$SSH "chcp 65001 >nul & cd /d \"$DST\" && call \"$VCVARS\\$VCVARS_BAT\" >nul 2>&1 && ctest --test-dir build -j $JOBS --output-on-failure --timeout 180 > ctest.log 2>&1" > "$LOG/$LABEL.ctest.ssh.log" 2>&1
CTEST_RC=$?
$SSH "cd /d \"$DST\" && type ctest.log" > "$LOG/$LABEL.ctest.log" 2>/dev/null

SUMMARY=$(grep -E "tests passed|tests failed" "$LOG/$LABEL.ctest.log" 2>/dev/null | tail -1)
FAILED=$(grep -E "\*\*\*Failed|Not Run" "$LOG/$LABEL.ctest.log" 2>/dev/null | sed 's/^[[:space:]]*//' | head -40)
NFAIL=$(printf '%s\n' "$FAILED" | grep -c . || true)

{
  echo "RESULT $LABEL config=$REQ_CONFIG arch=$ARCH rc=$CTEST_RC warns=$WARNS head=$SNAP_HEAD $SUMMARY"
  if [ "$NFAIL" != "0" ]; then
    echo "FAILED $LABEL ($NFAIL):"
    printf '%s\n' "$FAILED" | sed 's/^/  /'
  fi
} | tee "$RESULT_TXT"
