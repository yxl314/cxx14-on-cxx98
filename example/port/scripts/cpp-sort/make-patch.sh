#!/usr/bin/env bash
# =============================================================================
# 生成 cpp-sort 移植 patch（相对只读基线的 unified diff，a/ b/ 规范化，patch -p1 可重放）
#
# 基线（只读）：主仓 example/cpp-sort @ tag 1.17.3
#                commit 54a0587bb87d5345a94b207479ee8e5e026d9966
# 移植副本   ：本 worktree example/cpp-sort（从基线拷贝后修改）
#
# 用法： scripts/cpp-sort/make-patch.sh [输出路径]
#   默认输出 -> example/port/patches/cpp-sort/0001-internal-std-to-cxx14.patch
# 重放（在移植树 example/ 目录下，先把基线拷贝成 cpp-sort/）：
#   cd example && patch -p1 < port/patches/cpp-sort/0001-internal-std-to-cxx14.patch
# 注意：build/、build-*/ 等构建目录被排除；基线本身 gitignore，不入库。
# =============================================================================
set -u -o pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PORT_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
EXAMPLE_DIR="$(cd "${PORT_ROOT}/.." && pwd)"
WT_ROOT="$(cd "${EXAMPLE_DIR}/.." && pwd)"
MAIN_REPO="${MAIN_REPO:-$(cd "${WT_ROOT}/../.." && pwd)}"   # 主仓 cxx14-on-cxx98

BASE="${BASE:-${MAIN_REPO}/example/cpp-sort}"
PORT="${PORT:-${EXAMPLE_DIR}/cpp-sort}"
OUT="${1:-${PORT_ROOT}/patches/cpp-sort/0001-internal-std-to-cxx14.patch}"

if [ ! -d "${BASE}/include/cpp-sort" ]; then
    echo "ERROR: 基线不存在: ${BASE}/include/cpp-sort" >&2
    echo "       提示: BASE=<主仓>/example/cpp-sort scripts/cpp-sort/make-patch.sh" >&2
    exit 1
fi

mkdir -p "$(dirname "${OUT}")"
echo "== make-patch =="
echo "   base = ${BASE}"
echo "   port = ${PORT}"
echo "   out  = ${OUT}"

diff -ruN \
    --exclude=build --exclude='build-*' --exclude=.git \
    --exclude=CMakeCache.txt --exclude=CMakeFiles \
    "${BASE}" "${PORT}" \
  | sed -e "s|^--- ${BASE}/|--- a/cpp-sort/|" \
        -e "s|^+++ ${PORT}/|+++ b/cpp-sort/|" \
        -e "s|^diff .* ${BASE}/\([^ ]*\) ${PORT}/\([^ ]*\)|diff -ruN a/cpp-sort/\1 b/cpp-sort/\2|" \
  > "${OUT}"

# 兜底：统一任何残留的绝对路径前缀
sed -i -e "s|${BASE}/|a/cpp-sort/|g" -e "s|${PORT}/|b/cpp-sort/|g" "${OUT}"

FILES=$(grep -c '^--- ' "${OUT}" || true)
ADDS=$(grep -c '^+[^+]' "${OUT}" || true)
DELS=$(grep -c '^-[^-]' "${OUT}" || true)
echo "   patched files = ${FILES}"
echo "   added lines   = ${ADDS}"
echo "   removed lines = ${DELS}"
echo "   size          = $(wc -l < "${OUT}") lines"
