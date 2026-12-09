#!/usr/bin/env bash
# ===========================================================================
# make-patch.sh —— range-v3 0.12.0 → cxx14 移植 patch 生成 + 重放校验
#
# 产物：example/port/patches/range-v3/0001-functional-modules-to-cxx14.patch
#   规格：相对基线（tag 0.12.0 / commit a81477931）的 unified diff，
#        路径带 a/range-v3/ b/range-v3/ 前缀，**在 example/range-v3/ 目录下
#        用 `patch -p2` 重放**。
#
# 基线来源（优先级）：
#   1) 移植副本自带的独立 git clone（`$RV3_SRC/.git`，HEAD = a81477931）：
#      `git archive HEAD` 得到逐字节的 0.12.0 基线（**推荐，可离线复现**）；
#   2) 主仓只读基线 `$MAIN_ROOT/example/range-v3`（若存在）。
#
# 校验：从基线副本应用 patch，再与移植副本逐字节 `diff -r`（排除 .git/build）。
#
# 用法：
#   bash example/port/scripts/range-v3/make-patch.sh            # 生成 + 校验
#   bash example/port/scripts/range-v3/make-patch.sh --no-verify
#
# 环境变量：RV3_SRC / CXX14_INCLUDE 同 build.sh
# ===========================================================================
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=../lib-common.sh
source "${SCRIPT_DIR}/../lib-common.sh"

RV3_SRC="${RV3_SRC:-${WT_ROOT}/example/range-v3}"
PATCH_DIR="${PORT_PATCHES_DIR}/range-v3"
PATCH_FILE="${PATCH_DIR}/0001-functional-modules-to-cxx14.patch"
WORK="${PORT_BUILD_ROOT}/rv3-patchgen"
VERIFY=1
[[ "${1:-}" == "--no-verify" ]] && VERIFY=0

require_dir "$RV3_SRC"
mkdir -p "$PATCH_DIR"
rm -rf "$WORK"
mkdir -p "$WORK/a" "$WORK/b"

log "== range-v3 make-patch"
log "   ported  = $RV3_SRC"
log "   patch   = $PATCH_FILE"
log "   work    = $WORK"

# --- 1) 基线树 --------------------------------------------------------------
if [[ -d "$RV3_SRC/.git" ]] && git -C "$RV3_SRC" rev-parse --verify -q HEAD >/dev/null; then
	BASE_COMMIT=$(git -C "$RV3_SRC" rev-parse --short HEAD)
	log "   基线来源 = $RV3_SRC/.git @ ${BASE_COMMIT}（git archive HEAD）"
	git -C "$RV3_SRC" archive HEAD | tar -x -C "$WORK/a"
	# git archive 展开到当前目录，需整理成 a/range-v3/
	mkdir -p "$WORK/a/range-v3"
	( cd "$WORK/a" && for f in *; do [[ $f == range-v3 ]] || mv "$f" range-v3/; done )
elif [[ -d "${MAIN_ROOT}/example/range-v3/include" ]]; then
	log "   基线来源 = ${MAIN_ROOT}/example/range-v3（主仓只读基线）"
	mkdir -p "$WORK/a/range-v3"
	rsync -a --exclude=.git --exclude=build "${MAIN_ROOT}/example/range-v3/" "$WORK/a/range-v3/"
else
	die "找不到基线：$RV3_SRC/.git 与 ${MAIN_ROOT}/example/range-v3 都不存在"
fi

# --- 2) 移植树（排除 .git / build）-----------------------------------------
mkdir -p "$WORK/b/range-v3"
rsync -a --exclude=.git --exclude=build --exclude=CMakeFiles "$RV3_SRC/" "$WORK/b/range-v3/"

# --- 3) diff（a/range-v3 vs b/range-v3）------------------------------------
# 只对 include/ 树做 diff（range-v3 是 header-only 库，移植面就是库头；
# 基线 clone 里还有 .vscode/.gitmodules 等移植副本不需要的文件，排除掉）
set +e
( cd "$WORK" && diff -ruN a/range-v3/include b/range-v3/include \
	| sed -E 's/^(---|\+\+\+) ([^\t]+)\t.*$/\1 \2/' > "$PATCH_FILE" )
RC=$?
set -e
if ((RC > 1)); then
	die "diff 失败（rc=$RC）"
fi
FILES=$(grep -cE '^diff -ruN ' "$PATCH_FILE" || true)
ADDED=$(grep -cE '^\+' "$PATCH_FILE" || true)
REMOVED=$(grep -cE '^-' "$PATCH_FILE" || true)
LINES=$(wc -l <"$PATCH_FILE")
log "   patch: ${FILES} 文件, +${ADDED}/-${REMOVED}（含 diff 头行）, ${LINES} 行"

# --- 4) 重放校验 ------------------------------------------------------------
if ((VERIFY)); then
	log "== 重放校验：从基线应用 patch -p2 后逐字节比对"
	cp -a "$WORK/a" "$WORK/c"
	if ! ( cd "$WORK/c/range-v3" && patch -p2 --quiet < "$PATCH_FILE" ); then
		die "patch -p2 重放失败"
	fi
	if diff -r -q "$WORK/c/range-v3/include" "$RV3_SRC/include"; then
		log "   PASS：重放结果与移植副本逐字节一致"
	else
		die "重构结果与移植副本不一致"
	fi
	# 幂等重放（已应用后再 -p2 应全部 skipped）
	if ( cd "$WORK/c/range-v3" && patch -p2 --dry-run --quiet < "$PATCH_FILE" >/dev/null 2>&1 ); then
		log "   注意：二次 dry-run 仍报告可应用（预期应 skipped）"
	fi
fi

log "== done：$PATCH_FILE"
