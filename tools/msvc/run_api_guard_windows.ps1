# run_api_guard_windows.ps1 —— api_guard 的 Windows 专属规则门禁入口（零 SKIP）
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
if (-not $Repo) {
    $Repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
}
if (-not $ClangQuery) {
    $cmd = Get-Command clang-query.exe -ErrorAction SilentlyContinue
    if ($cmd) { $ClangQuery = $cmd.Source }
}
if (-not $ClangQuery -or -not (Test-Path $ClangQuery)) {
    Write-Error "clang-query.exe 未找到：API 门禁 Windows 模式未验证=FAIL（不是通过）"
    exit 2
}
$src = Join-Path $Repo "src"
$out = Join-Path $Repo "out"
New-Item -ItemType Directory -Force -Path $out | Out-Null
$json = Join-Path $out "api_guard_windows.json"
$py = Get-Command python -ErrorAction SilentlyContinue
if (-not $py) { $py = Get-Command python3 -ErrorAction SilentlyContinue }
if (-not $py) {
    Write-Error "python 未找到：API 门禁未验证=FAIL（不是通过）"
    exit 2
}
$argsList = @((Join-Path $src "tools\api_guard.py"), "--repo", $src,
              "--platform", "windows", "--clang-query", $ClangQuery,
              "--json", $json)
if ($CompileDb) { $argsList += @("--compile-db", $CompileDb) }
& $py.Source @argsList
exit $LASTEXITCODE
