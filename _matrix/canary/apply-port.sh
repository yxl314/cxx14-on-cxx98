#!/usr/bin/env bash
# ===========================================================================
# _matrix/canary/apply-port.sh —— 基线 → 移植：在临时目录重放 canary 补丁
#
# 从主仓 example/<proj>/（pin 的只读基线，gitignore 不入库）拷贝一份到工作
# 目录，再按文件名顺序应用 patches/<proj>/*.patch（fuzz=0，拒绝模糊匹配），
# 得到与 example/port 验证时一致的移植树。只读基线，不改主仓。
#
# 用法：
#   apply-port.sh <cpp-sort|concurrentqueue> --dest DIR [选项]
#
#   --dest DIR        输出目录（该目录下创建 <proj>/ 子树；必须为空或不存在）
#   --baseline DIR    基线目录（默认 <repo>/example/<proj>）
#   --patch-dir DIR   补丁目录（默认 <canary>/patches/<proj>）
#   --strip N         patch 剥离层数（默认自动尝试 -p1/-p2/-p0）
#   --keep            失败时保留产物（默认失败也保留，便于诊断）
#   --self-test       负向对照：注入坏补丁，必须被拒绝
#
# 退出码：0 成功；1 补丁应用失败/缺补丁；2 用法或环境错误
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=lib-common.sh
source "${SCRIPT_DIR}/lib-common.sh"

usage() {
	sed -n '2,22p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
	exit "${1:-0}"
}

PROJECT=""
DEST=""
BASELINE=""
PATCH_DIR=""
STRIP=""
SELF_TEST=0

while (($#)); do
	case "$1" in
	--dest) DEST=${2:?--dest 需要参数}; shift 2 ;;
	--baseline) BASELINE=${2:?--baseline 需要参数}; shift 2 ;;
	--patch-dir) PATCH_DIR=${2:?--patch-dir 需要参数}; shift 2 ;;
	--strip) STRIP=${2:?--strip 需要参数}; shift 2 ;;
	--keep) shift ;;
	--self-test) SELF_TEST=1; shift ;;
	-h | --help) usage 0 ;;
	-*) echo "未知选项: $1" >&2; usage 2 ;;
	*)
		[[ -z $PROJECT ]] || { echo "只能指定一个项目（多余参数: $1）" >&2; usage 2; }
		PROJECT=$1
		shift
		;;
	esac
done

[[ -n $PROJECT ]] || { echo "缺少 <project> 参数（cpp-sort|concurrentqueue）" >&2; usage 2; }
case "$PROJECT" in
cpp-sort | concurrentqueue) ;;
*) echo "未知项目: $PROJECT（支持 cpp-sort|concurrentqueue）" >&2; exit 2 ;;
esac
[[ -n $DEST ]] || { echo "缺少 --dest" >&2; usage 2; }

BASELINE=${BASELINE:-${REPO_ROOT}/example/${PROJECT}}
PATCH_DIR=${PATCH_DIR:-${CANARY_PATCHES_DIR}/${PROJECT}}
canary_require_dir "$BASELINE"
canary_require_dir "$PATCH_DIR"
canary_require_cmd rsync
canary_require_cmd patch

shopt -s nullglob
PATCHES=("${PATCH_DIR}"/*.patch)
shopt -u nullglob
((${#PATCHES[@]} > 0)) || {
	canary_log "ERROR: ${PATCH_DIR} 下没有 *.patch（canary 依赖 example/port 的移植补丁）"
	exit 1
}
IFS=$'\n' PATCHES=($(printf '%s\n' "${PATCHES[@]}" | sort))
unset IFS

mkdir -p "$(dirname "$DEST")"
DEST_ABS=$(cd "$(dirname "$DEST")" && pwd)/$(basename "$DEST")
if [[ -e $DEST_ABS ]] && [[ -n $(ls -A "$DEST_ABS" 2>/dev/null) ]]; then
	canary_log "ERROR: --dest 已存在且非空: ${DEST_ABS}"
	exit 2
fi
mkdir -p "$DEST_ABS"

TARGET="${DEST_ABS}/${PROJECT}"
canary_log "== apply-port: ${PROJECT}"
canary_info "baseline  = ${BASELINE}"
canary_info "patch-dir = ${PATCH_DIR}"
canary_info "target    = ${TARGET}"

# 基线只读：拷出副本（排除 .git；基线是 pin 的只读参考，不是构建输入）
rsync -a --exclude='.git/' "$BASELINE"/ "$TARGET"/

tree_manifest() {
	(
		cd "$1" || exit 1
		find . -type f ! -path './.git/*' -print0 | sort -z |
			xargs -0 -r sha256sum
	) | sha256sum | cut -d' ' -f1
}

canary_info "基线树: files=$(cd "$TARGET" && find . -type f ! -path './.git/*' | wc -l | tr -d ' ') manifest=$(tree_manifest "$TARGET")"

APPLY_FAILED=0
for p in "${PATCHES[@]}"; do
	name=$(basename "$p")
	canary_info "补丁 ${name} sha256=$(sha256sum "$p" | cut -d' ' -f1)"
	if [[ -n $STRIP ]]; then
		candidates=("$STRIP")
	else
		candidates=(1 2 0 3)
	fi
	used=""
	for lvl in "${candidates[@]}"; do
		if patch -p"$lvl" -d "$TARGET" --dry-run --forward --fuzz=0 \
			--no-backup-if-mismatch -i "$p" >"${DEST_ABS}/.dryrun-${name}.log" 2>&1; then
			used=$lvl
			break
		fi
	done
	if [[ -z $used ]]; then
		canary_log "   [FAIL] ${name} 无法干净应用（-p1/-p2/-p0/-p3 均失败）"
		sed 's/^/        /' "${DEST_ABS}/.dryrun-${name}.log" | head -20
		APPLY_FAILED=1
		break
	fi
	if ! patch -p"$used" -d "$TARGET" --forward --fuzz=0 \
		--no-backup-if-mismatch -i "$p" >"${DEST_ABS}/.apply-${name}.log" 2>&1; then
		canary_log "   [FAIL] ${name}（-p${used}）应用失败"
		sed 's/^/        /' "${DEST_ABS}/.apply-${name}.log" | head -20
		APPLY_FAILED=1
		break
	fi
	canary_info "[ OK ] ${name}（-p${used}，$(grep -cE '^patching file' "${DEST_ABS}/.apply-${name}.log" || true) 个文件）"
	rm -f "${DEST_ABS}/.apply-${name}.log" "${DEST_ABS}/.dryrun-${name}.log"
done

REJECTS=$(cd "$TARGET" && find . \( -name '*.rej' -o -name '*.orig' \) -print | head -20)
if [[ -n $REJECTS ]]; then
	canary_log "   [FAIL] 检测到残留 reject/orig 文件"
	echo "$REJECTS" | sed 's/^/        /'
	APPLY_FAILED=1
fi

if ((APPLY_FAILED != 0)); then
	canary_log "RESULT: project=${PROJECT} status=PATCH_FAILED dest=${DEST_ABS}"
	exit 1
fi

NEW_MANIFEST=$(tree_manifest "$TARGET")
canary_info "移植树: manifest=${NEW_MANIFEST}"
canary_log "RESULT: project=${PROJECT} status=OK patches=${#PATCHES[@]} manifest=${NEW_MANIFEST} target=${TARGET}"

# 负向对照：坏补丁必须被拒绝（防「补丁失败但脚本假绿」）
if ((SELF_TEST == 1)); then
	NEG_DIR=$(mktemp -d "${DEST_ABS}/neg-XXXXXX")
	rsync -a --exclude='.git/' "$BASELINE"/ "$NEG_DIR"/
	BAD_PATCH=$(mktemp "${DEST_ABS}/bad-XXXXXX.patch")
	cat >"$BAD_PATCH" <<'EOF'
--- a/__canary_self_test_not_exist__.txt
+++ b/__canary_self_test_not_exist__.txt
@@ -1,2 +1,2 @@
-this line does not exist in any baseline file
+replacement
EOF
	neg_rc=0
	if patch -p1 -d "$NEG_DIR" --forward --fuzz=0 -i "$BAD_PATCH" >/dev/null 2>&1; then
		neg_rc=1
	fi
	rm -rf "$NEG_DIR" "$BAD_PATCH"
	if ((neg_rc == 0)); then
		canary_log "   [ OK ] 负向对照：坏补丁被正确拒绝"
	else
		canary_log "   [FAIL] 负向对照：坏补丁未被拒绝（失败不可检出）"
		exit 1
	fi
fi

exit 0
