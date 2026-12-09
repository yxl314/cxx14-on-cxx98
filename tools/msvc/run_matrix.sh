#!/usr/bin/env bash
# =============================================================================
# run_matrix.sh -- Linux-side orchestrator for the MSVC 19.51 x64/x86 matrix.
#
# Mirrors the current working tree in the **standard module layout**
# (include/, src/libs.cpp, third_party/googletest, tests/unit|integration)
# plus tools/msvc/*.bat to the Windows host over ssh, runs run_one.bat once per
# requested architecture, fetches the raw result files back, then
# normalizes/aggregates everything with analyze.py.
#
# Nothing is "passed" here: a test that fails to compile is written to
# build_results.txt as COMPILE_FAIL and is never counted as a pass.
#
# Usage:
#   tools/msvc/run_matrix.sh [options]
#
# Options:
#   --arch LIST        architectures to run; default "x64 x86"
#                      (accepts "both", "x64", "x86", "x64,x86", "x86 x64")
#   --out DIR          local result dir (default: tools/msvc/out/<timestamp>)
#   --filter REGEX     only run tests whose file base name matches REGEX
#                      (grep -E; useful for harness smoke testing)
#   --timeout N        per-test run timeout in seconds (default: 300)
#   --ssh HOST         ssh alias of the Windows host (default: win11)
#   --remote-root DIR  remote work dir
#                      (default: D:\Program Files\msys2\tmp\cxx14-msvc-harness)
#   --vcvarsall PATH   vcvarsall.bat path on the Windows host
#   --label TEXT       free-form label written to summary/top_errors (default: empty)
#   --strict           exit 2 unless every test compiles, links and passes
#   --selftest         do not run the real suite: run a synthetic 3-test matrix
#                      (pass / rc!=0 / infinite-loop) against a stub libs.cpp to
#                      prove compile+link+run+timeout works on both arches
#   --dry-run          print the planned arches/tests/lock/commands and exit 0
#                      without staging, ssh, scp or running anything
#   --keep-remote      do not delete the remote work tree at the end
#   -h, --help         show this help
#
# Serial guarantee (task-26 B2): one MSVC matrix at a time on this host, guarded
# by a machine lock file (/tmp/cxx14-matrix-<ssh>-msvc.lock) via flock (mkdir
# fallback); archs run one after another; run_one.bat compiles/links/runs one
# test at a time (single cmd.exe process, no parallel test jobs). Lock/arch/test
# timestamps are written to run_matrix.log as serial-execution evidence.
#
# Environment: MSVC_SSH, MSVC_REMOTE_ROOT, MSVC_VCVARSALL, MSVC_RUN_TIMEOUT,
#              MSVC_LABEL (free-form label written to the summary)
#
# Exit codes:
#   0 = matrix completed for every requested arch and result files exist
#   1 = harness/transport problem (missing results, ssh failure, ...)
#   2 = --strict gate failed (some test did not compile/link/pass)
#
# Test layers (nothing is skipped): every selected test is still compiled,
# linked and run. The layer only records HOW the TU is built and keeps evidence
# classes apart:
#   native           no POSIX headers in the test source: the library under test
#                    runs its own Win32 backend. Only this layer can count as
#                    MSVC public-module matrix evidence (public_matrix_pass).
#   win32-emulation  test source includes <pthread.h>/<sys/time.h>/<unistd.h>,
#                    so the TU is compiled against tests/msvc (test-only
#                    Win32 POSIX shim, NOT an equivalent implementation). Its
#                    PASS is reported separately and never counts as a POSIX or
#                    public-matrix pass.
# The classification is written into tests/manifest.txt as `path|layer` and is
# derived from the test source itself (not an allowlist, not a skip list).
#
# Result files written below --out:
#   build_results.txt   merged per-test build status, both arches
#   run_results.txt     merged per-test run status, both arches
#   summary             per-arch counters split by layer (native / win32-emulation),
#                       top error codes, consistency data, public_matrix_pass
#   top_errors.txt      top error codes / source files / (file,code) pairs
#   win32_emulation.txt every win32-emulation row with build+run status; these
#                       PASSes are NOT POSIX/public-matrix evidence
#   failed_logs/<arch>/ UTF-8 decoded copies of every failing log
#   <arch>/             raw fetched per-arch result dir (build/run results,
#                       summary.txt, logs/, bin/, obj/, tmp/)
#   <arch>.remote.log   stdout/stderr of the remote run_one.bat invocation
# =============================================================================
set -euo pipefail

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
REPO_ROOT=$(cd -- "$SCRIPT_DIR/../.." && pwd)

SSH_HOST=${MSVC_SSH:-win11}
REMOTE_ROOT=${MSVC_REMOTE_ROOT:-'D:\Program Files\msys2\tmp\cxx14-msvc-harness'}
VCVARSALL=${MSVC_VCVARSALL:-'D:\Program Files\Microsoft Visual Studio\VC\Tools\MSVC\14.51.36231\..\..\..\Auxiliary\Build\vcvarsall.bat'}
RUN_TIMEOUT=${MSVC_RUN_TIMEOUT:-300}
LABEL=${MSVC_LABEL:-}
LOCK_FILE=${MSVC_LOCK_FILE:-/tmp/cxx14-matrix-${SSH_HOST:-win11}-msvc.lock}
LOCK_TIMEOUT=${MSVC_LOCK_TIMEOUT:-21600}
# 测试范围（task-27）：MSVC 矩阵只跑 18 个公开模块口径下的 gtest 运行时用例
# （tests/unit/<模块>/ 与 tests/integration/<模块>/；伞头映射目录 unit/cxx14）。
# 不含 integration/composite、unit/numeric、unit/smoke、跨模块探针与工具门禁；
# C++14 差分用例（*_cxx14_diff_test.cpp）仍由开发机 C++14 构建覆盖。
#
# 计数口径（当前树）：本矩阵 staged 的公开 C++98 运行时用例共 86 个
# = native 76 + win32-emulation 10。emulation 由 test_layer() 动态统计并写入
# tests/manifest.txt，其 PASS 单列、不计入 public_matrix_pass（native 口径）。
# CMake/CTest 的公开目标是 93 个（native 83 + win32-emulation 10，多出的 7 个
# native 是 C++14 差分用例，不进本矩阵），两者不是同一口径，勿混用。
CANONICAL_TESTS=86
PUBLIC_TEST_DIRS='algorithm|atomic|bitset|chrono|concurrency|container|error|functional|iterator|memory|move|smart_ptr|tuple|typeindex|type_traits|utility|variadic|cxx14'

ARCH_LIST="x64 x86"
OUT=""
FILTER=""
STRICT=0
KEEP_REMOTE=0
SELFTEST=0
DRY_RUN=0
TIMEOUT_SET=0
LOCK_MODE=""
LOCKED=0

die() { printf '[run_matrix] ERROR: %s\n' "$*" >&2; exit 1; }
log() { printf '\n=== %s | %s ===\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*"; }

usage() {
  awk 'NR > 1 { if ($0 ~ /^#/) { sub(/^# ?/, ""); if ($0 !~ /^=+$/) print } else { exit } }' "${BASH_SOURCE[0]}"
  exit 0
}

while [ $# -gt 0 ]; do
  case "$1" in
    --arch)        ARCH_LIST=${2:?--arch needs a value}; shift 2 ;;
    --arch=*)      ARCH_LIST=${1#*=}; shift ;;
    --out)         OUT=${2:?--out needs a value}; shift 2 ;;
    --out=*)       OUT=${1#*=}; shift ;;
    --filter)      FILTER=${2:?--filter needs a value}; shift 2 ;;
    --filter=*)    FILTER=${1#*=}; shift ;;
    --timeout)     RUN_TIMEOUT=${2:?--timeout needs a value}; TIMEOUT_SET=1; shift 2 ;;
    --timeout=*)   RUN_TIMEOUT=${1#*=}; TIMEOUT_SET=1; shift ;;
    --ssh)         SSH_HOST=${2:?--ssh needs a value}; shift 2 ;;
    --ssh=*)       SSH_HOST=${1#*=}; shift ;;
    --remote-root) REMOTE_ROOT=${2:?--remote-root needs a value}; shift 2 ;;
    --remote-root=*) REMOTE_ROOT=${1#*=}; shift ;;
    --vcvarsall)   VCVARSALL=${2:?--vcvarsall needs a value}; shift 2 ;;
    --vcvarsall=*) VCVARSALL=${1#*=}; shift ;;
    --label)       LABEL=${2:?--label needs a value}; shift 2 ;;
    --label=*)     LABEL=${1#*=}; shift ;;
    --strict)      STRICT=1; shift ;;
    --selftest)    SELFTEST=1; shift ;;
    --dry-run)     DRY_RUN=1; shift ;;
    --keep-remote) KEEP_REMOTE=1; shift ;;
    -h|--help)     usage ;;
    *)             die "unknown option: $1 (see --help)" ;;
  esac
done

# ---- normalize / validate parameters ----------------------------------------
ARCH_LIST=${ARCH_LIST//,/ }
read -r -a ARCHES <<< "$ARCH_LIST"
[ "${#ARCHES[@]}" -gt 0 ] || die "no architecture selected"
for a in "${ARCHES[@]}"; do
  case "$a" in
    x64|x86) ;;
    *) die "unsupported arch '$a' (expected x64 or x86)" ;;
  esac
done
case "$RUN_TIMEOUT" in
  ''|*[!0-9]*) die "invalid --timeout '$RUN_TIMEOUT' (expected a positive integer)" ;;
esac
[ "$RUN_TIMEOUT" -gt 0 ] || die "--timeout must be > 0"
if [ "$SELFTEST" -eq 1 ]; then
  # the synthetic hang test must not stall the self-check for the full matrix timeout
  if [ "$TIMEOUT_SET" -eq 0 ]; then RUN_TIMEOUT=5; fi
  if [ -z "$LABEL" ]; then LABEL=harness-selftest; fi
fi

for tool in ssh tar python3 git; do
  command -v "$tool" >/dev/null 2>&1 || die "required tool not found: $tool"
done
[ -f "$REPO_ROOT/include/cxx14/cxx14.hpp" ] || die "not a cxx14_on_cxx98 tree: $REPO_ROOT"
[ -f "$REPO_ROOT/src/libs.cpp" ] || die "missing $REPO_ROOT/src/libs.cpp"
[ -d "$REPO_ROOT/tests" ] || die "missing $REPO_ROOT/tests"
[ -d "$REPO_ROOT/third_party/googletest" ] || die "missing $REPO_ROOT/third_party/googletest（vendored gtest）"

# ---- 公开模块测试发现：dry-run 与正式 staging 共用同一规则，避免计数漂移 ----
# 只选 18 个公开模块目录（含伞头映射目录 unit/cxx14），排除 C++14 差分用例；
# 与 PUBLIC_TEST_DIRS / CANONICAL_TESTS 口径一致。
select_public_tests() {
  find "$REPO_ROOT/tests/unit" "$REPO_ROOT/tests/integration" \
    -type f -name '*_test.cpp' ! -name '*_cxx14_diff_test.cpp' 2>/dev/null \
    | sed "s#^$REPO_ROOT/tests/##" \
    | grep -E "^(unit|integration)/($PUBLIC_TEST_DIRS)/" \
    | LC_ALL=C sort
}

# 测试层分类（与 CMakeLists.txt 的 cxx14_test_uses_win32_emulation、以及
# run_one.bat 的 manifest 第二列同一口径）：测试源码自身 include 了
# <pthread.h>/<sys/time.h>/<unistd.h>，MSVC 上就只能靠 tests/msvc 的测试
# 专用 POSIX 兼容层编译。分类只决定证据类别，不跳过任何用例、不是放行名单。
test_layer() {
  local f=$1
  local dir
  dir=$(dirname "$f")
  local posix_re='^[[:space:]]*#[[:space:]]*include[[:space:]]*<(pthread|sys/time|unistd)\.h>'
  # 1) 测试源码自身 include POSIX 头（历史口径）
  if grep -Eq "$posix_re" "$REPO_ROOT/tests/$f"; then
    printf 'win32-emulation\n'
    return
  fi
  # 2) task-131：测试直接引用的支持资产（oracle/** 与同目录 *.hpp/*.inc，均由 staging
  #    镜像）也参与层判定——helper 头 include <pthread.h> 时，该测试同样需要
  #    tests/msvc 测试专用 POSIX 兼容层，否则会出现 C1083: pthread.h。
  #    注意按「测试实际引用的文件」判定（oracle 目录是模块级共享的，不能一键全模块判）。
  local _h _base
  while IFS= read -r -d '' _h; do
    _base=$(basename "$_h")
    if ! grep -Fq "\"$_base\"" "$REPO_ROOT/tests/$f" && \
       ! grep -Fq "<$_base>" "$REPO_ROOT/tests/$f"; then
      continue
    fi
    if grep -Eq "$posix_re" "$_h"; then
      printf 'win32-emulation\n'
      return
    fi
  done < <(find "$REPO_ROOT/tests/$dir" -maxdepth 2 -type f \
             \( -name '*.hpp' -o -name '*.inc' \) -print0 2>/dev/null)
  printf 'native\n'
}

if [ -z "$OUT" ]; then
  OUT="$REPO_ROOT/tools/msvc/out/$(date +%Y%m%d-%H%M%S)"
fi
OUT=$(mkdir -p -- "$OUT" && cd -- "$OUT" && pwd)
mkdir -p "$OUT"
exec > >(tee -a "$OUT/run_matrix.log") 2>&1

ARCH_STR="${ARCHES[*]}"

GIT_HEAD=$(git -C "$REPO_ROOT" rev-parse --short HEAD 2>/dev/null || echo unknown)
GIT_BRANCH=$(git -C "$REPO_ROOT" rev-parse --abbrev-ref HEAD 2>/dev/null || echo unknown)
GIT_DIRTY=clean
if [ -n "$(git -C "$REPO_ROOT" status --porcelain 2>/dev/null | head -1)" ]; then
  GIT_DIRTY=dirty
fi

log "MSVC matrix: arches=[$ARCH_STR] host=$SSH_HOST rsyncless mirror + remote batch"
printf 'repo        : %s\n' "$REPO_ROOT"
printf 'git         : %s (%s, %s)\n' "$GIT_HEAD" "$GIT_BRANCH" "$GIT_DIRTY"
printf 'remote root : %s:%s\n' "$SSH_HOST" "$REMOTE_ROOT"
printf 'vcvarsall   : %s\n' "$VCVARSALL"
printf 'run timeout : %ss per test\n' "$RUN_TIMEOUT"
printf 'out         : %s\n' "$OUT"

# ---- machine lock: one MSVC matrix run at a time (task-26 B2) ---------------
LOCK_RELEASE_CMD=""
acquire_lock() {
  printf 'LOCK-WAIT file=%s timeout=%ss ts=%s\n' "$LOCK_FILE" "$LOCK_TIMEOUT" "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  if command -v flock >/dev/null 2>&1; then
    exec 9>"$LOCK_FILE"
    if ! flock -w "$LOCK_TIMEOUT" 9; then
      printf 'LOCK-TIMEOUT file=%s ts=%s\n' "$LOCK_FILE" "$(date -u +%Y-%m-%dT%H:%M:%SZ)" >&2
      exit 75
    fi
    LOCK_MODE=flock
    LOCK_RELEASE_CMD="true"
  else
    local waited=0
    while ! mkdir "$LOCK_FILE.d" 2>/dev/null; do
      sleep 5
      waited=$((waited + 5))
      if [ "$waited" -ge "$LOCK_TIMEOUT" ]; then
        printf 'LOCK-TIMEOUT file=%s.d ts=%s\n' "$LOCK_FILE" "$(date -u +%Y-%m-%dT%H:%M:%SZ)" >&2
        exit 75
      fi
    done
    LOCK_MODE=mkdir
    LOCK_RELEASE_CMD="rmdir \"$LOCK_FILE.d\" 2>/dev/null || true"
  fi
  LOCKED=1
  printf 'LOCK-ACQUIRED file=%s mode=%s pid=%s ts=%s\n' "$LOCK_FILE" "$LOCK_MODE" "$$" "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
}
release_lock() {
  if [ "$LOCKED" -eq 1 ]; then
    printf 'LOCK-RELEASE file=%s ts=%s\n' "$LOCK_FILE" "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    eval "$LOCK_RELEASE_CMD" || true
    LOCKED=0
  fi
}

# ---- stage the source tree -------------------------------------------------
STAGE=$(mktemp -d "${TMPDIR:-/tmp}/msvc-harness.XXXXXX")
cleanup() {
  release_lock
  rm -rf -- "$STAGE"
  if [ "$KEEP_REMOTE" -eq 0 ]; then
    ssh -o BatchMode=yes "$SSH_HOST" "if exist \"$REMOTE_ROOT\" rmdir /s /q \"$REMOTE_ROOT\"" >/dev/null 2>&1 || true
  fi
}
trap cleanup EXIT INT TERM

# ---- dry-run: validate parameters and print the plan, touch nothing ---------
if [ "$DRY_RUN" -eq 1 ]; then
  # 与正式 staging 完全同一发现/过滤规则（含 --filter 的 basename 匹配），
  # 避免 dry-run 计数（旧实现用未过滤 find，93）与 CANONICAL_TESTS=86 漂移。
  NUM_DRY=0
  NUM_DRY_EMU=0
  if [ "$SELFTEST" -eq 1 ]; then
    NUM_DRY=3   # 合成自测固定在 staging 里写 3 个 hello_* 用例（均 native）
  elif [ -d "$REPO_ROOT/tests/unit" ]; then
    while IFS= read -r _f; do
      [ -n "$_f" ] || continue
      if [ -z "$FILTER" ] || \
         printf '%s\n' "$(basename "${_f%.cpp}")" | grep -Eq -- "$FILTER"; then
        NUM_DRY=$((NUM_DRY + 1))
        if [ "$(test_layer "$_f")" = win32-emulation ]; then
          NUM_DRY_EMU=$((NUM_DRY_EMU + 1))
        fi
      fi
    done < <(select_public_tests)
  fi
  log "DRY-RUN (no ssh/scp/tar, nothing executed)"
  printf 'archs       : %s\n' "$ARCH_STR"
  printf 'host        : %s\n' "$SSH_HOST"
  printf 'remote root : %s\n' "$REMOTE_ROOT"
  printf 'lock file   : %s (timeout %ss)\n' "$LOCK_FILE" "$LOCK_TIMEOUT"
  printf 'out         : %s\n' "$OUT"
  printf 'tests       : %s (native: %s, win32-emulation: %s)\n' \
    "$NUM_DRY" "$((NUM_DRY - NUM_DRY_EMU))" "$NUM_DRY_EMU"
  for arch in "${ARCHES[@]}"; do
    printf 'planned[%s]: ssh %s "cd /d %s && set VCVARSALL=... && call tools\\msvc\\run_one.bat %s . out %s"\n' \
      "$arch" "$SSH_HOST" "$REMOTE_ROOT" "$arch" "$RUN_TIMEOUT"
  done
  printf 'serial      : machine lock + one arch at a time + run_one.bat per-test loop\n'
  log "DRY-RUN complete"
  exit 0
fi

log "machine lock"
acquire_lock

log "stage source tree"
# [PURE98-PATHS] 目标机根 = 仓库根（run_one.bat 以 <src-root> 为仓库根，
# 需要 include\cxx14\cxx14.hpp、src\libs.cpp、third_party\googletest、tests\）。
mkdir -p "$STAGE/include" "$STAGE/src" "$STAGE/tests" "$STAGE/third_party" "$STAGE/tools/msvc"
for bat in run_one.bat _run_exe.bat; do
  cp -a "$SCRIPT_DIR/$bat" "$STAGE/tools/msvc/$bat"
done

if [ "$SELFTEST" -eq 1 ]; then
  # Synthetic tree: the real headers do not compile on MSVC yet, so the harness
  # itself is proven with a stub library TU and three tiny standalone tests:
  #   hello_pass -> exit 0, hello_rc3 -> exit 3, hello_hang -> infinite loop.
  mkdir -p "$STAGE/include/cxx14"
  printf '/* harness self-test stub umbrella (real portability work is separate) */\n' \
    > "$STAGE/include/cxx14/cxx14.hpp"
  printf 'namespace harness_selftest { int lib_stub = 1; }\n' > "$STAGE/src/libs.cpp"
  printf '#include <cstdio>\nint main() { std::printf("hello pass\\n"); return 0; }\n' \
    > "$STAGE/tests/hello_pass.cpp"
  printf '#include <cstdio>\nint main() { std::printf("hello rc3\\n"); return 3; }\n' \
    > "$STAGE/tests/hello_rc3.cpp"
  printf 'int main() { for (;;) {} }\n' > "$STAGE/tests/hello_hang.cpp"
  printf 'hello_pass|native\nhello_rc3|native\nhello_hang|native\n' > "$STAGE/tests/manifest.txt"
  SELECTED=(hello_pass.cpp hello_rc3.cpp hello_hang.cpp)
  NUM_TESTS=3
  NUM_EMULATION=0
  printf 'SELFTEST: synthetic matrix (3 tests + stub libs.cpp) to verify build/link/run/timeout\n'
else
cp -a "$REPO_ROOT/include/." "$STAGE/include/"
cp -a "$REPO_ROOT/src/libs.cpp" "$STAGE/src/libs.cpp"
# vendored GoogleTest 1.8.1（run_one.bat 编译 gtest-all.cc/gtest_main.cc）
if [ -d "$REPO_ROOT/third_party/googletest" ]; then
  cp -a "$REPO_ROOT/third_party/googletest" "$STAGE/third_party/googletest"
fi
# 测试专用兼容层（MSVC 下的 <pthread.h> / <sys/time.h> shim）。run_one.bat 对
# 测试编译加 /I "<src>\tests\msvc"，因此必须随测试一起镜像到 Windows。
if [ -d "$REPO_ROOT/tests/msvc" ]; then
  mkdir -p "$STAGE/tests/msvc"
  cp -a "$REPO_ROOT/tests/msvc/." "$STAGE/tests/msvc/"
fi
mapfile -t ALL_TESTS < <(select_public_tests)
[ "${#ALL_TESTS[@]}" -gt 0 ] || die "no public-module tests/unit|integration tests found"

SELECTED=()
for f in "${ALL_TESTS[@]}"; do
  if [ -n "$FILTER" ]; then
    printf '%s\n' "$(basename "${f%.cpp}")" | grep -Eq -- "$FILTER" || continue
  fi
  SELECTED+=("$f")
done
[ "${#SELECTED[@]}" -gt 0 ] || die "test filter '$FILTER' matched no test"
mapfile -t SELECTED < <(printf '%s\n' "${SELECTED[@]}" | LC_ALL=C sort)

: > "$STAGE/tests/manifest.txt"
NUM_EMULATION=0
for f in "${SELECTED[@]}"; do
  mkdir -p "$STAGE/tests/$(dirname "$f")"
  cp -a "$REPO_ROOT/tests/$f" "$STAGE/tests/$f"
  layer=$(test_layer "$f")
  if [ "$layer" = win32-emulation ]; then
    NUM_EMULATION=$((NUM_EMULATION + 1))
  fi
  # manifest 第二列是层分类：run_one.bat 据此决定是否启用测试专用 POSIX 兼容层，
  # 并给 build/run 结果行打 layer 列。不含 | 的旧格式行仍可用（回退到源码自检）。
  printf '%s|%s\n' "${f%.cpp}" "$layer" >> "$STAGE/tests/manifest.txt"
done

# ---- task-131: 测试支持资产 staging（oracle/** 与同目录辅助头）---------
# 旧实现只镜像 manifest 选中的 *_test.cpp；测试 include 的 oracle 资产
#   tests/unit/<模块>/oracle/**: *_cases.hpp / *_util.hpp / *.inc / *_stdref.cpp
# 以及同目录辅助头在 Windows 侧缺失 → C1083（task-127 的 5×2，task-126 全量
# 矩阵同因）。这里对每个「入选测试所在目录」补镜像除 *_test.cpp 外的全部测试
# 资产；manifest 仍只决定编译哪些 TU（未入选的测试文件不会被编译）。
declare -A _staged_asset_dirs=()
for _f in "${SELECTED[@]}"; do
  _d=$(dirname "$_f")
  if [ -n "${_staged_asset_dirs[$_d]:-}" ]; then continue; fi
  _staged_asset_dirs[$_d]=1
  [ -d "$REPO_ROOT/tests/$_d" ] || continue
  if [ -d "$REPO_ROOT/tests/$_d/oracle" ]; then
    mkdir -p "$STAGE/tests/$_d/oracle"
    while IFS= read -r -d '' _rel; do
      _rel=${_rel#./}
      mkdir -p "$STAGE/tests/$_d/oracle/$(dirname "$_rel")"
      cp -a "$REPO_ROOT/tests/$_d/oracle/$_rel" \
            "$STAGE/tests/$_d/oracle/$_rel"
    done < <(cd "$REPO_ROOT/tests/$_d/oracle" && find . -type f -print0)
  fi
  while IFS= read -r -d '' _asset; do
    cp -a "$_asset" "$STAGE/tests/$_d/$(basename "$_asset")"
  done < <(find "$REPO_ROOT/tests/$_d" -maxdepth 1 -type f ! -name '*_test.cpp' -print0)
done

NUM_TESTS=${#SELECTED[@]}
if [ -z "$FILTER" ] && [ "$NUM_TESTS" -ne "$CANONICAL_TESTS" ]; then
  printf '[run_matrix] NOTE: canonical matrix is %s tests, current tree has %s\n' \
    "$CANONICAL_TESTS" "$NUM_TESTS"
fi
fi  # end !SELFTEST staging branch
printf 'tests staged: %s' "$NUM_TESTS"
if [ -n "$FILTER" ]; then printf ' (filter: %s)' "$FILTER"; fi
printf ' (native: %s, win32-emulation: %s)' \
  "$((NUM_TESTS - NUM_EMULATION))" "$NUM_EMULATION"
printf '\n'
if [ "$NUM_EMULATION" -gt 0 ]; then
  printf '[run_matrix] NOTE: %s 个用例使用 tests/msvc 测试专用 POSIX 兼容层（win32-emulation），\n' "$NUM_EMULATION"
  printf '  它们照常编译/运行，但 PASS 单列在 win32_emulation.txt，不计入 public_matrix_pass\n'
fi

# ---- mirror to the Windows host -------------------------------------------
log "mirror to $SSH_HOST:$REMOTE_ROOT"
if ! ssh -o BatchMode=yes "$SSH_HOST" "if exist \"$REMOTE_ROOT\" rmdir /s /q \"$REMOTE_ROOT\""; then
  die "failed to clean remote root on $SSH_HOST"
fi
if ! ssh -o BatchMode=yes "$SSH_HOST" "mkdir \"$REMOTE_ROOT\""; then
  die "failed to create remote root on $SSH_HOST"
fi
if ! tar -C "$STAGE" -cf - include src tests third_party tools | ssh -o BatchMode=yes "$SSH_HOST" "tar -xf - -C \"$REMOTE_ROOT\""; then
  die "failed to mirror source tree to $SSH_HOST:$REMOTE_ROOT"
fi
echo "mirrored: include/ src/(libs.cpp) tests/ third_party/googletest/ tools/msvc/*.bat（新布局仓库根）"

# ---- run one architecture at a time ---------------------------------------
HARNESS_OK=1
for arch in "${ARCHES[@]}"; do
  log "[$arch] run_one.bat on $SSH_HOST"
  remote_cmd="cd /d \"$REMOTE_ROOT\" && set \"VCVARSALL=$VCVARSALL\" && set \"MSVC_NO_GTEST=$([ "$SELFTEST" -eq 1 ] && echo 1 || echo 0)\" && call tools\\msvc\\run_one.bat $arch . out $RUN_TIMEOUT"
  set +e
  ssh -o BatchMode=yes "$SSH_HOST" "$remote_cmd" > "$OUT/$arch.remote.log" 2>&1
  rc=$?
  set -e
  if [ "$rc" -ne 0 ]; then
    printf '[%s] HARNESS ERROR: remote run_one.bat exited %s (see %s)\n' "$arch" "$rc" "$OUT/$arch.remote.log"
    tail -n 20 "$OUT/$arch.remote.log" || true
    HARNESS_OK=0
  else
    printf '[%s] remote run_one.bat completed\n' "$arch"
  fi

  set +e
  # 只拉回结果/日志，不拉 obj/bin/tmp/run（体积大且本机 /tmp 有限）
  ssh -o BatchMode=yes "$SSH_HOST" "cd /d \"$REMOTE_ROOT\\out\" && tar -cf - --exclude=$arch/obj --exclude=$arch/bin --exclude=$arch/tmp --exclude=$arch/run $arch" 2>/dev/null | tar -xf - -C "$OUT"
  fetch_rc=$?
  set -e
  if [ ! -f "$OUT/$arch/build_results.txt" ] || [ ! -f "$OUT/$arch/run_results.txt" ]; then
    printf '[%s] HARNESS ERROR: result files missing after fetch (fetch rc=%s)\n' "$arch" "$fetch_rc"
    HARNESS_OK=0
  else
    printf '[%s] fetched %s lines build / %s lines run results\n' \
      "$arch" "$(($(wc -l < "$OUT/$arch/build_results.txt") - 1))" \
      "$(($(wc -l < "$OUT/$arch/run_results.txt") - 1))"
  fi
done

# ---- normalize + aggregate ------------------------------------------------
log "analyze results"
ANALYZE_ARGS=(--out "$OUT" --arches "$ARCH_STR" --expected "$NUM_TESTS"
              --expected-emulation "$NUM_EMULATION" --canonical "$CANONICAL_TESTS"
              --top 10
              --commit "$GIT_HEAD" --branch "$GIT_BRANCH" --dirty "$GIT_DIRTY"
              --label "$LABEL")
ANALYZE_RC=0
if [ "$STRICT" -eq 1 ]; then
  python3 "$SCRIPT_DIR/analyze.py" "${ANALYZE_ARGS[@]}" --strict || ANALYZE_RC=$?
else
  python3 "$SCRIPT_DIR/analyze.py" "${ANALYZE_ARGS[@]}" || ANALYZE_RC=$?
fi

if [ "$SELFTEST" -eq 1 ]; then
  log "selftest assertions"
  SELFTEST_PROBLEMS=()
  for arch in "${ARCHES[@]}"; do
    afile="$OUT/$arch/summary.txt"
    if [ ! -f "$afile" ]; then
      SELFTEST_PROBLEMS+=("$arch: summary.txt missing")
      continue
    fi
    for expect in \
      "result=complete" "libs_compile_rc=0" "libs_compile_status=OK" \
      "tests_total=3" "tests_native=3" "tests_win32_emulation=0" \
      "compile_pass=3" "compile_fail=0" \
      "link_ok=3" "link_fail=0" "link_skip=0" \
      "run_pass=1" "run_fail=1" "run_timeout=1" \
      "public_matrix_pass=1" "cl_arch=$arch"; do
      if ! tr -d '\r' < "$afile" | grep -qx -- "$expect"; then
        SELFTEST_PROBLEMS+=("$arch: expected '$expect' in summary.txt")
      fi
    done
  done
  if [ "${#SELFTEST_PROBLEMS[@]}" -ne 0 ]; then
    printf '[run_matrix] SELFTEST FAILED:\n'
    printf '  %s\n' "${SELFTEST_PROBLEMS[@]}"
    HARNESS_OK=0
  else
    printf '[run_matrix] SELFTEST PASSED: x64 and x86 each compiled+linked 3 exes and\n'
    printf '  observed PASS(rc=0), FAIL(rc=3) and TIMEOUT(kill) exactly as expected\n'
  fi
fi

printf '\n[run_matrix] result files in %s:\n' "$OUT"
ls -1 "$OUT" | sed 's/^/  /'

if [ "$ANALYZE_RC" -ne 0 ]; then
  if [ "$ANALYZE_RC" -eq 3 ]; then
    printf '\n[run_matrix] STRICT GATE FAILED: at least one test did not compile/link/pass\n'
    exit 2
  fi
  HARNESS_OK=0
fi
if [ "$HARNESS_OK" -ne 1 ]; then
  printf '\n[run_matrix] HARNESS INCOMPLETE: see errors above\n'
  exit 1
fi
printf '\n[run_matrix] done: matrix completed for [%s]; compile failures are results, not passes\n' "$ARCH_STR"
if [ "$NUM_EMULATION" -gt 0 ]; then
  printf '[run_matrix] layer split: native=%s win32-emulation=%s; emulation PASS 在 win32_emulation.txt 单列，\n' \
    "$((NUM_TESTS - NUM_EMULATION))" "$NUM_EMULATION"
  printf '  不计入 public_matrix_pass，也不得写成 POSIX/公开矩阵通过\n'
fi
