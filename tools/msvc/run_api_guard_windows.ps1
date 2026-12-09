# run_api_guard_windows.ps1 —— api_guard 的 Windows 专属规则门禁入口（零 SKIP）
# 注意：本文件必须保持 UTF-8 with BOM。
# Windows PowerShell 5.1 对「无 BOM 的 UTF-8 脚本」按 ANSI 解码，中文注释会
# 干扰解析（历史故障：$src 为空、Join-Path Path 参数 null，wrapper rc=1）。
#
# 契约（未验证=FAIL）：
#   * 必须使用 Windows 目标 clang-query.exe 与 clang/clang-cl 驱动；
#     _WIN32 预检失败时 api_guard 退出 2 并打印“未验证=FAIL”，绝不 PASS。
#   * 可选 -CompileDb <compile_commands.json>：从 Windows TU 提取
#     -D/-I/-target/-fms-* 等标志，作为 probe 编译参数。
#   * 无 allowlist/baseline/skip/waiver 参数；命中 Sleep/QPC/
#     GetSystemTimeAsFileTime 等真实调用即违规，退出码非 0 为 FAIL。
#
# 用法：
#   powershell -ExecutionPolicy Bypass -File tools/msvc/run_api_guard_windows.ps1
#   powershell -ExecutionPolicy Bypass -File tools/msvc/run_api_guard_windows.ps1 `
#       -CompileDb C:\build\compile_commands.json
param(
    [string]$Repo = "",
    [string]$ClangQuery = "",
    [string]$CompileDb = ""
)
$ErrorActionPreference = "Stop"

# 路径解析：优先显式 -Repo；否则从脚本位置推导（ssh 非交互 -File 也可用）。
$scriptDir = $PSScriptRoot
if (-not $scriptDir) {
    $scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
}
if (-not $scriptDir) {
    Write-Error "无法确定脚本目录：API 门禁未验证=FAIL（不是通过）"
    exit 2
}
if (-not $Repo) {
    $Repo = (Resolve-Path (Join-Path $scriptDir "..\..")).Path
}
# [PURE98-PATHS] 标准模块化布局：<Repo>/include 与 <Repo>/tools 平铺，
# 不再有旧布局的 <Repo>/src/{include,tools} 前缀。
$repoSrc = $Repo
if (-not (Test-Path -PathType Container (Join-Path $Repo "include"))) {
    Write-Error "Repo/include 不存在：API 门禁未验证=FAIL（不是通过）"
    exit 2
}
$apiGuard = Join-Path $Repo "tools\api_guard.py"
if (-not (Test-Path -PathType Leaf $apiGuard)) {
    Write-Error "api_guard.py 不存在：API 门禁未验证=FAIL（不是通过）"
    exit 2
}
$out = Join-Path $Repo "out"
New-Item -ItemType Directory -Force -Path $out | Out-Null
$json = Join-Path $out "api_guard_windows.json"

if (-not $ClangQuery) {
    $cmd = Get-Command clang-query.exe -ErrorAction SilentlyContinue
    if ($cmd) { $ClangQuery = $cmd.Source }
}
if (-not $ClangQuery -or -not (Test-Path -PathType Leaf $ClangQuery)) {
    Write-Error "clang-query.exe 未找到：API 门禁 Windows 模式未验证=FAIL（不是通过）"
    exit 2
}
$py = Get-Command python -ErrorAction SilentlyContinue
if (-not $py) { $py = Get-Command python3 -ErrorAction SilentlyContinue }
if (-not $py) {
    Write-Error "python 未找到：API 门禁未验证=FAIL（不是通过）"
    exit 2
}
$argsList = @($apiGuard, "--repo", $repoSrc,
              "--platform", "windows", "--clang-query", $ClangQuery,
              "--json", $json)
if ($CompileDb) { $argsList += @("--compile-db", $CompileDb) }
& $py.Source @argsList
exit $LASTEXITCODE
