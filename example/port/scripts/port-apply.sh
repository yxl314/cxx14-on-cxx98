#!/usr/bin/env bash
# ===========================================================================
# port-apply.sh —— 基线 → 移植：在临时目录重放 patches/<proj>/*.patch
#
# 用途：证明 example/port/patches/<proj>/ 里的 unified diff 能**从干净基线**
# 可重复应用，并给出可核对的产物清单（文件数 + 树哈希）。
#
# 用法：
#   port-apply.sh <project> [选项]
#
#   <project>            cpp-sort | concurrentqueue
#   --dest DIR           重放目标目录（默认 mktemp -d；存在则必须为空）
#   --patch-dir DIR      patch 目录（默认 <port>/patches/<project>）
#   --baseline DIR       基线目录（默认主工作树 example/<project>）
#   --compare DIR        重放后与 DIR 做逐文件对比（如移植副本），忽略构建产物
#   --strip N            patch 路径剥离层数（默认自动探测：依次尝试 -p1,-p2,-p3,-p0）
#   --force              --dest 已存在且非空时先清空
#   --allow-empty        patch 目录为空时返回 0（默认返回 3，避免静默通过）
#   --keep               保留临时目录（默认成功时删除、失败时保留）
#   --self-test          负向对照：注入坏 patch，验证失败可检出
#   --quiet              只输出结果行（脚本化用）
#
# 退出码：0 成功；1 patch 应用失败；2 用法/环境错误；3 无 patch 且未 --allow-empty
#
# 约束：只读基线（cp 后 applicator 在副本上操作），不修改主仓与移植副本。
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=lib-common.sh
source "${SCRIPT_DIR}/lib-common.sh"

usage() {
	sed -n '2,30p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
	exit "${1:-0}"
}

PROJECT=""
DEST=""
PATCH_DIR=""
BASELINE=""
COMPARE=""
ALLOW_EMPTY=0
KEEP=0
STRIP=""
FORCE=0
SELF_TEST=0
QUIET=0
declare -a EXTRA_EXCLUDES=()

# 默认忽略的构建产物（对比时；按项目区分——cpp-sort 的 build/ 是纯构建输出，
# 而 concurrentqueue 的 build/ 含源码级 makefile，只忽略其中的可执行/中间产物）
declare -a DEFAULT_EXCLUDES=()
project_excludes() {
	case "$1" in
	cpp-sort)
		DEFAULT_EXCLUDES=(
			'.git' 'build/' 'CMakeFiles' 'CMakeCache.txt' 'cmake_install.cmake'
			'CTestTestfile.cmake' 'Testing' 'compile_commands.json' '.ninja_*'
			'CMakeDeps' 'CMakeScratch' 'pkgRedirects' '_deps' 'Catch2-*'
			'RapidCheck-*' '*.o' '*.a' '*.so'
		)
		;;
	concurrentqueue)
		DEFAULT_EXCLUDES=(
			'.git' 'build/bin/' 'build/*.o' 'build/*.d' '*.o' '*.a' '*.so'
			'obj'
		)
		;;
	*) DEFAULT_EXCLUDES=('.git') ;;
	esac
}

while (($#)); do
	case "$1" in
	--dest) DEST=${2:?--dest 需要参数}; shift 2 ;;
	--patch-dir) PATCH_DIR=${2:?--patch-dir 需要参数}; shift 2 ;;
	--baseline) BASELINE=${2:?--baseline 需要参数}; shift 2 ;;
	--compare) COMPARE=${2:?--compare 需要参数}; shift 2 ;;
	--exclude) EXTRA_EXCLUDES+=("${2:?--exclude 需要参数}"); shift 2 ;;
	--strip) STRIP=${2:?--strip 需要参数}; shift 2 ;;
	--allow-empty) ALLOW_EMPTY=1; shift ;;
	--force) FORCE=1; shift ;;
	--keep) KEEP=1; shift ;;
	--self-test) SELF_TEST=1; KEEP=1; shift ;;
	--quiet) QUIET=1; shift ;;
	-h | --help) usage 0 ;;
	-*) echo "未知选项: $1" >&2; usage 2 ;;
	*)
		[[ -z $PROJECT ]] || { echo "只能指定一个项目（多余参数: $1）" >&2; usage 2; }
		PROJECT=$1
		shift
		;;
	esac
done

[[ -n $PROJECT ]] || { echo "缺少 <project> 参数" >&2; usage 2; }
validate_project "$PROJECT"

BASELINE=${BASELINE:-$(baseline_dir "$PROJECT")}
PATCH_DIR=${PATCH_DIR:-${PORT_PATCHES_DIR}/${PROJECT}}
require_dir "$BASELINE"
# patch 目录尚未产出（port 任务未完成）时按 NO_PATCHES 处理，由 --allow-empty 决定
PATCH_DIR_MISSING=0
[[ -d $PATCH_DIR ]] || PATCH_DIR_MISSING=1

mkdir -p "$PORT_LOGS_DIR"
STAMP=$(date '+%Y%m%d-%H%M%S')
LOG_FILE="${PORT_LOGS_DIR}/patch-apply-${PROJECT}-${STAMP}.log"

# ------- 日志：全部输出同时进日志文件 -------
exec > >(tee -a "$LOG_FILE") 2>&1

log "== port-apply: project=${PROJECT}"
log "   baseline  = ${BASELINE}"
log "   patch-dir = ${PATCH_DIR}"
log "   include   = ${CXX14_INCLUDE}"
log "   main HEAD = $(git -C "$MAIN_ROOT" rev-parse --short HEAD 2>/dev/null || echo '?') $(git -C "$MAIN_ROOT" describe --tags --always 2>/dev/null || true)"
log "   worktree  = ${WT_ROOT} (branch $(git -C "$WT_ROOT" branch --show-current 2>/dev/null || echo '?'))"

shopt -s nullglob
if ((PATCH_DIR_MISSING == 0)); then
	PATCHES=("${PATCH_DIR}"/*.patch)
else
	PATCHES=()
fi
shopt -u nullglob

if ((${#PATCHES[@]} == 0)); then
	log "WARN: ${PATCH_DIR} 下没有 *.patch"
	if ((ALLOW_EMPTY == 0)); then
		log "RESULT: project=${PROJECT} status=NO_PATCHES patches=0"
		exit 3
	fi
fi

# 排序保证应用顺序确定（文件名前缀即顺序）
IFS=$'\n' PATCHES=($(printf '%s\n' "${PATCHES[@]}" | sort))
unset IFS

log "   patches   = ${#PATCHES[@]} 个"
for p in "${PATCHES[@]}"; do
	log "     - $(basename "$p")  sha256=$(sha256sum "$p" | cut -d' ' -f1)"
done

# ------- 准备目标树 -------
if [[ -z $DEST ]]; then
	DEST=$(mktemp -d "${PORT_BUILD_ROOT:-/tmp}/port-apply-${PROJECT}-XXXXXX" 2>/dev/null ||
		mktemp -d "/tmp/port-apply-${PROJECT}-XXXXXX")
elif [[ -e $DEST ]] && [[ -n $(ls -A "$DEST" 2>/dev/null) ]]; then
	if ((FORCE == 1)); then
		log "   --force：清空已存在的 --dest ${DEST}"
		find "$DEST" -mindepth 1 -maxdepth 1 -exec rm -rf {} +
	else
		die "--dest 已存在且非空: $DEST（请先清空、换目录或加 --force）"
	fi
fi
mkdir -p "$DEST"

cleanup() {
	local rc=$?
	if ((KEEP == 0)) && [[ $rc -eq 0 ]] && [[ -n ${DEST:-} ]] && [[ $DEST == "${PORT_BUILD_ROOT:-/tmp}"/port-apply-* || $DEST == /tmp/port-apply-* ]]; then
		rm -rf "$DEST"
	else
		log "   产物目录保留: ${DEST}"
	fi
}
trap cleanup EXIT

log "   拷贝基线 → ${DEST}"
# -a 保留权限/时间戳；排除 .git（基线目录本身不是独立仓库，但防御性排除）
rsync -a --exclude='.git/' "$BASELINE"/ "$DEST"/

tree_manifest() {
	local dir=$1
	(
		cd "$dir" || exit 1
		find . -type f ! -path './.git/*' -print0 |
			sort -z |
			xargs -0 -r sha256sum
	) | sha256sum | cut -d' ' -f1
}
tree_file_count() {
	(cd "$1" && find . -type f ! -path './.git/*' | wc -l | tr -d ' ')
}

BASE_MANIFEST=$(tree_manifest "$DEST")
log "   基线树: files=$(tree_file_count "$DEST") manifest=${BASE_MANIFEST}"

# ------- 应用 patch（先 dry-run，再真实应用；fuzz=0 拒绝模糊匹配） -------
APPLY_FAILED=0
APPLIED=0
for p in "${PATCHES[@]}"; do
	name=$(basename "$p")
	# 自动探测 strip 层数：不同项目 diff 的根不同（a/<proj>/… 或 a/include/…）
	strip_candidates=()
	if [[ -n $STRIP ]]; then
		strip_candidates=("$STRIP")
	else
		strip_candidates=(1 2 3 0)
	fi
	used_strip=""
	for lvl in "${strip_candidates[@]}"; do
		if patch -p"$lvl" -d "$DEST" --dry-run --forward --fuzz=0 \
			--no-backup-if-mismatch -i "$p" >"${DEST}/.dryrun-${name}.log" 2>&1; then
			used_strip=$lvl
			break
		fi
	done
	if [[ -z $used_strip ]]; then
		log "   [FAIL] dry-run ${name}（-p1/-p2/-p3/-p0 均无法干净应用）"
		sed 's/^/        /' "${DEST}/.dryrun-${name}.log" | head -20
		APPLY_FAILED=1
		rm -f "${DEST}/.dryrun-${name}.log"
		break
	fi
	if ! patch -p"$used_strip" -d "$DEST" --forward --fuzz=0 \
		--no-backup-if-mismatch -i "$p" >"${DEST}/.apply-${name}.log" 2>&1; then
		log "   [FAIL] apply ${name} (-p${used_strip})"
		sed 's/^/        /' "${DEST}/.apply-${name}.log" | head -20
		APPLY_FAILED=1
		rm -f "${DEST}/.apply-${name}.log"
		break
	fi
	log "   [ OK ] ${name} (-p${used_strip})  $(grep -cE '^patching file' "${DEST}/.apply-${name}.log" || true) 个文件"
	rm -f "${DEST}/.apply-${name}.log" "${DEST}/.dryrun-${name}.log"
	APPLIED=$((APPLIED + 1))
done

# 残留 .rej/.orig 检查（patch 部分失败的可检出面）
REJECTS=$(cd "$DEST" && find . \( -name '*.rej' -o -name '*.orig' \) -print | head -20)
if [[ -n $REJECTS ]]; then
	log "   [FAIL] 检测到残留 reject/orig 文件:"
	echo "$REJECTS" | sed 's/^/        /'
	APPLY_FAILED=1
fi

if ((APPLY_FAILED != 0)); then
	log "RESULT: project=${PROJECT} status=PATCH_FAILED applied=${APPLIED}/${#PATCHES[@]} dest=${DEST}"
	exit 1
fi

RESULT_MANIFEST=$(tree_manifest "$DEST")
RESULT_FILES=$(tree_file_count "$DEST")
CHANGED=0
if [[ $RESULT_MANIFEST != "$BASE_MANIFEST" ]]; then CHANGED=1; fi
log "   应用后树: files=${RESULT_FILES} manifest=${RESULT_MANIFEST} changed=${CHANGED}"

# ------- 与移植副本对比（可选） -------
COMPARE_STATUS="skipped"
if [[ -n $COMPARE ]]; then
	require_dir "$COMPARE"
	# 只比较「重放树里有、移植副本里也应该有」的文件；用 rsync 的 itemize 找出差异
	DIFF_LOG="${PORT_LOGS_DIR}/patch-apply-${PROJECT}-${STAMP}.diff"
	# 方向：以重放树为源，移植副本为目标，--dry-run 列出会变化的文件
	project_excludes "$PROJECT"
	declare -a RSYNC_EXCLUDES2=()
	for pat in "${DEFAULT_EXCLUDES[@]}" "${EXTRA_EXCLUDES[@]}"; do
		RSYNC_EXCLUDES2+=(--exclude="$pat")
	done
	# -c（checksum）：按内容比较，忽略 patch 重写导致的 mtime 差异
	rsync -rc --dry-run --itemize-changes "${RSYNC_EXCLUDES2[@]}" "$DEST"/ "$COMPARE"/ >"$DIFF_LOG" 2>&1 || true
	# itemize 第 3 列 = checksum 差异列（c），另计删除行；目录行忽略
	CONTENT_DIFF=$(awk 'substr($0,3,1)=="c" || /^\*deleting/ { print }' "$DIFF_LOG" || true)
	if [[ -z $CONTENT_DIFF ]]; then
		COMPARE_STATUS="identical"
		log "   与移植副本对比: 内容一致（忽略构建产物）"
	else
		COMPARE_STATUS="DIFFERS"
		log "   与移植副本对比: 存在差异（$(echo "$CONTENT_DIFF" | wc -l | tr -d ' ') 项），明细见 $(basename "$DIFF_LOG")"
		echo "$CONTENT_DIFF" | head -40 | sed 's/^/        /'
	fi
fi

log "RESULT: project=${PROJECT} status=OK applied=${APPLIED}/${#PATCHES[@]} base_manifest=${BASE_MANIFEST} result_manifest=${RESULT_MANIFEST} files=${RESULT_FILES} compare=${COMPARE_STATUS} dest=${DEST}"

# ------- 负向对照：坏 patch 必须被检出 -------
if ((SELF_TEST == 1)); then
	log "== self-test: 负向对照（坏 patch 必须失败）"
	NEG_DEST=$(mktemp -d "/tmp/port-apply-neg-XXXXXX")
	rsync -a --exclude='.git/' "$BASELINE"/ "$NEG_DEST"/
	BAD_PATCH=$(mktemp "/tmp/port-bad-XXXXXX.patch")
	cat >"$BAD_PATCH" <<'EOF'
--- a/example/port/__self_test_not_exist__.txt
+++ b/example/port/__self_test_not_exist__.txt
@@ -1,2 +1,2 @@
-this line does not exist in any baseline file
+replacement
EOF
	NEG_RC=0
	if patch -p1 -d "$NEG_DEST" --forward --fuzz=0 -i "$BAD_PATCH" >/dev/null 2>&1; then
		NEG_RC=1
	fi
	rm -rf "$NEG_DEST" "$BAD_PATCH"
	if ((NEG_RC == 0)); then
		log "   [ OK ] 坏 patch 被正确拒绝（apply 失败 → 可检出）"
		log "RESULT: project=${PROJECT} status=OK self_test=negative_detected"
	else
		log "   [FAIL] 坏 patch 未被拒绝 —— 失败不可检出！"
		log "RESULT: project=${PROJECT} status=SELF_TEST_FAILED"
		exit 1
	fi
fi

exit 0
