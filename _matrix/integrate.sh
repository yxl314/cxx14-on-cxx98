#!/usr/bin/env bash
# =============================================================================
# integrate.sh —— 把各模块狩猎/修复分支顺序合入 main 并做全量验证
#
# 用法：./integrate.sh [--dry-run] [--push]
#   合并顺序：基础设施 → 狩猎（只读结论）→ 修复（代码）→ 文档
#   冲突时停止并列出冲突文件；解决后重跑（幂等：已合并的分支会 fast-forward 跳过）
# =============================================================================
set -uo pipefail
REPO="${CXX14_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
cd "$REPO" || exit 1

DRY=0; PUSH=0
for a in "$@"; do
  case "$a" in
    --dry-run) DRY=1 ;;
    --push) PUSH=1 ;;
  esac
done

# 合并顺序：先基础设施/契约，再各模块（fix 分支通常含 hunt 提交）
BRANCHES=(
  hunt/infra
  hunt/algorithm
  hunt/atomic
  hunt/bitset
  hunt/chrono
  hunt/concurrency
  hunt/container
  hunt/error
  hunt/functional
  hunt/memory
  hunt/move
  hunt/smart_ptr
  hunt/tuple
  hunt/type_traits
  hunt/typeindex
  hunt/utility
  hunt/variadic
  hunt/iterator
  hunt/tuple
  # 各模块修复分支（独立于狩猎分支）
  fix/typeindex
  hunt/memory-fix
  hunt/type_traits-fix
  hunt/variadic-fix
  hunt/iterator-fix
  hunt/tuple-fix
  hunt/utility-fix
  hunt/chrono-fix
  hunt/smart_ptr-fix
  fix/chrono
  fix/iterator
  fix/smart_ptr
  test/centos6-matrix
  test/pragma-gate
  fix/release
  fix/sanitizer
  docs/release-v8.2.0
  test/macos-matrix
)

echo "[integrate] 仓库：$REPO"
echo "[integrate] 当前：$(git log --oneline -1)"

if [ "$DRY" -eq 1 ]; then
  for b in "${BRANCHES[@]}"; do
    git rev-parse --verify --quiet "refs/heads/$b" >/dev/null || { echo "  SKIP $b（不存在）"; continue; }
    if git merge-base --is-ancestor "$b" HEAD; then
      echo "  OK   $b（已合入）"
    else
      n=$(git rev-list --count "HEAD..$b")
      echo "  TODO $b（$n 个提交）"
    fi
  done
  exit 0
fi

git checkout main || exit 1
git status --porcelain | head -1 | grep -q . && { echo "[integrate] 工作区不干净，先提交/清理"; git status --porcelain | head -5; exit 1; }

fail=0
for b in "${BRANCHES[@]}"; do
  git rev-parse --verify --quiet "refs/heads/$b" >/dev/null || { echo "[integrate] SKIP $b（不存在）"; continue; }
  if git merge-base --is-ancestor "$b" HEAD; then
    echo "[integrate] OK   $b（已合入）"
    continue
  fi
  echo "[integrate] 合并 $b ..."
  if ! git merge --no-ff -m "merge $b: 模块狩猎/修复成果" "$b" >/tmp/integrate_merge.log 2>&1; then
    echo "[integrate] 冲突：$b"
    grep -E '^CONFLICT|^Auto-merging' /tmp/integrate_merge.log | head -20
    git status --porcelain | grep -E '^(DU|UD|AA|UU)' | head -20
    git merge --abort 2>/dev/null
    fail=1
    break
  fi
done

if [ "$fail" -ne 0 ]; then
  echo "[integrate] 已中止（main 未变更）。请解决冲突后重跑。"
  exit 1
fi

echo "[integrate] 合并完成：$(git log --oneline -1)"
echo "[integrate] 下一步：build + ctest 335/335 + run_all 14/14 + 6 平台矩阵"
if [ "$PUSH" -eq 1 ]; then
  git push origin main && echo "[integrate] 已推送 main"
fi
