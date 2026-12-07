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
# =============================================================================
set -uo pipefail

LABEL="${1:?label}"; REQ_CONFIG="${2:?config}"; ARCH="${3:?arch}"; shift 3 || true
EXTRA="$*"

REPO="${CXX14_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
OUT="$REPO/_matrix/results"; LOG="$REPO/_matrix/logs"
mkdir -p "$OUT" "$LOG"

SSH="ssh -F /home/wpx/.ssh/config -o BatchMode=yes -o ConnectTimeout=15 win11"
WIN_HOME=$($SSH "echo %USERPROFILE%" 2>/dev/null | tr -d '\r' | tail -1)
WIN_BASE="${CXX14_WIN_BASE:-$WIN_HOME\\cxx14-matrix}"
DST="$WIN_BASE\\$LABEL"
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

echo "[matrix-win] $LABEL: config=$REQ_CONFIG arch=$ARCH dst=$DST"

# ---- 传输快照 ----
$SSH "if not exist \"$DST\" mkdir \"$DST\"" >/dev/null 2>&1 || true
if ! git -C "$REPO" archive --format=tar HEAD | $SSH "cd /d \"$DST\" && tar -xf - && echo TAR_OK" >/dev/null 2>&1; then
  echo "[matrix-win] $LABEL: 快照传输 FAIL" | tee "$OUT/$LABEL.txt"; exit 1
fi

# ---- vcvars + Ninja 构建 ----
$SSH "chcp 65001 >nul & cd /d \"$DST\" && \
  call \"$VCVARS\\$VCVARS_BAT\" >nul 2>&1 && \
  cmake -S . -B build -G Ninja \
    -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl \
    -DCMAKE_BUILD_TYPE=$CONFIG -DCMAKE_CXX_FLAGS=\"$OPTFLAGS\" \
    -DCXX14_ENABLE_INFRA_TESTS=ON $EXTRA > cfg.log 2>&1 && \
  cmake --build build -j 4 > build.log 2>&1 && \
  ctest --test-dir build -j 2 > ctest.log 2>&1; \
  echo RC=%ERRORLEVEL%" > "$LOG/$LABEL.rc" 2>&1

RC=$(grep -o 'RC=[0-9]*' "$LOG/$LABEL.rc" | tail -1 | cut -d= -f2)
[ -z "$RC" ] && RC=1
SUMMARY=$($SSH "cd /d \"$DST\" && findstr /C:\"tests passed\" ctest.log" 2>/dev/null | tr -d '\r' | tail -1)
WARNS=$($SSH "cd /d \"$DST\" && findstr /C:\"warning C\" build.log | find /c /v \"\"" 2>/dev/null | tr -d '\r' | tail -1)
echo "RESULT $LABEL rc=$RC config=$REQ_CONFIG arch=$ARCH warns=$WARNS $SUMMARY" | tee "$OUT/$LABEL.txt"
