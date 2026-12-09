#!/usr/bin/env bash
# ===========================================================================
# _matrix/canary/fetch-baselines.sh —— 拉取 canary 复现所需的第三方基线（不写入库）
#
# canary 的只读基线是 `example/cpp-sort/`（pin 1.17.3 @ 54a0587…）与
# `example/concurrentqueue/`（pin v1.0.5 @ 9afb997…），按主仓 .gitignore 不入库。
# 新 checkout / CI 上没有这两个目录时，用本脚本从上游按 pin 的 tag/commit 拉取；
# 只落在 gitignore 路径下，不会进入版本库（不新增 vendor 入库）。
#
# 用法：
#   _matrix/canary/fetch-baselines.sh [--force] [cpp-sort] [concurrentqueue]
#
#   --force          目标目录已存在时先删除（默认存在则校验 pin 后跳过）
#   无项目参数       两个都拉
#
# 退出码：0 全部就绪；1 拉取/pin 校验失败；2 用法或环境错误
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=lib-common.sh
source "${SCRIPT_DIR}/lib-common.sh"

FORCE=0
declare -a PROJECTS=()
for arg in "$@"; do
	case "$arg" in
	--force) FORCE=1 ;;
	-h | --help) sed -n '2,22p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
	cpp-sort | concurrentqueue) PROJECTS+=("$arg") ;;
	*) echo "未知参数: $arg" >&2; exit 2 ;;
	esac
done
((${#PROJECTS[@]} > 0)) || PROJECTS=(cpp-sort concurrentqueue)
canary_require_cmd git

fetch_one() {
	local proj=$1 tag=$2 commit=$3 url=$4
	local dest="${REPO_ROOT}/example/${proj}"
	canary_log "== fetch-baseline: ${proj}（${tag} @ ${commit:0:12}）"
	if [[ -e $dest ]]; then
		if ((FORCE == 1)); then
			canary_info "--force：删除旧目录 ${dest}"
			rm -rf "$dest"
		else
			if [[ -d $dest/.git ]]; then
				local head
				head=$(git -C "$dest" rev-parse HEAD 2>/dev/null || true)
				if [[ $head == "$commit" ]]; then
					canary_info "已存在且 pin 一致（HEAD=${head:0:12}），跳过"
					return 0
				fi
				canary_log "ERROR: ${dest} 已存在但 HEAD=${head:0:12} != pin ${commit:0:12}；用 --force 重拉"
				return 1
			fi
			canary_log "ERROR: ${dest} 已存在（非 git 目录）；用 --force 重拉"
			return 1
		fi
	fi

	mkdir -p "$(dirname "$dest")"
	local tmp="${dest}.fetch-tmp-$$"
	rm -rf "$tmp"
	canary_info "克隆 ${url}（--branch ${tag} --depth 1）…"
	if ! git clone --quiet --branch "$tag" --depth 1 "$url" "$tmp"; then
		canary_log "ERROR: git clone 失败（网络不可用或无权限？）"
		rm -rf "$tmp"
		return 1
	fi
	local head
	head=$(git -C "$tmp" rev-parse HEAD 2>/dev/null || true)
	if [[ $head != "$commit" ]]; then
		# tag 与 pin 不一致：补拉完整历史后 checkout pin 的 commit
		canary_info "tag HEAD=${head:0:12} 与 pin ${commit:0:12} 不一致，深度补拉…"
		if ! git -C "$tmp" fetch --quiet --depth 1 origin "$commit" ||
			! git -C "$tmp" -c advice.detachedHead=false checkout --quiet "$commit"; then
			canary_log "ERROR: 无法 checkout pin commit ${commit}（${proj}）"
			rm -rf "$tmp"
			return 1
		fi
		head=$(git -C "$tmp" rev-parse HEAD 2>/dev/null || true)
	fi
	if [[ $head != "$commit" ]]; then
		canary_log "ERROR: ${proj} pin 校验失败：HEAD=${head} != ${commit}"
		rm -rf "$tmp"
		return 1
	fi
	mv "$tmp" "$dest"
	canary_info "OK: ${dest}（HEAD=${commit:0:12}）"
	return 0
}

rc=0
for proj in "${PROJECTS[@]}"; do
	case "$proj" in
	cpp-sort) fetch_one cpp-sort "$CANARY_CPPSORT_TAG" "$CANARY_CPPSORT_COMMIT" "$CANARY_CPPSORT_URL" || rc=1 ;;
	concurrentqueue) fetch_one concurrentqueue "$CANARY_CQ_TAG" "$CANARY_CQ_COMMIT" "$CANARY_CQ_URL" || rc=1 ;;
	esac
done
exit "$rc"
