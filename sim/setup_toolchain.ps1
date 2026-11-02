<#
.SYNOPSIS
    一键准备 PC 模拟器需要的原生 C 编译器（便携版 MinGW-w64 GCC，免安装）。

.DESCRIPTION
    为什么需要它：
        ESP-IDF 自带的是**交叉编译器**（为 ESP32-S3 生成代码），不能编出能在
        Windows 上直接运行的程序。PC 模拟器需要一套本机编译器。

    为什么用便携版：
        不写注册表、不需要管理员权限、不污染系统 PATH，删掉 sim/toolchain 就干净了。

    下载源：
        默认走 ghfast.top 镜像（国内直连 GitHub Release 常年 0 吞吐）。
        可用 -Mirror 指定，或传 -Direct 走官方直连。

.PARAMETER Mirror
    镜像前缀，默认 https://ghfast.top/ 。传空字符串表示直连。

.PARAMETER Direct
    强制直连官方 GitHub（不经过镜像）。

.PARAMETER KeepZip
    解压后保留 zip（默认删除，省 264MB）。

.EXAMPLE
    .\sim\setup_toolchain.ps1
    .\sim\setup_toolchain.ps1 -Mirror "https://gh-proxy.com/"
#>
[CmdletBinding()]
param(
    [string]$Mirror = 'https://ghfast.top/',
    [switch]$Direct,
    [switch]$KeepZip
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$simDir      = $PSScriptRoot
$toolchainDir = Join-Path $simDir 'toolchain'
$zipPath     = Join-Path $toolchainDir 'winlibs.zip'

$assetName = 'winlibs-x86_64-posix-seh-gcc-16.2.0-mingw-w64ucrt-14.0.0-r3.zip'
$releaseTag = '16.2.0posix-23.1.3-14.0.0-ucrt-r3'
$officialUrl = "https://github.com/brechtsanders/winlibs_mingw/releases/download/$releaseTag/$assetName"

function Test-Toolchain {
    foreach ($p in @(
        (Join-Path $toolchainDir 'winlibs\mingw64\bin\gcc.exe'),
        (Join-Path $toolchainDir 'mingw64\bin\gcc.exe')
    )) {
        if (Test-Path $p) { return $p }
    }
    if (Test-Path $toolchainDir) {
        $hit = Get-ChildItem $toolchainDir -Recurse -Filter 'gcc.exe' -ErrorAction SilentlyContinue |
               Where-Object { $_.FullName -match '\\bin\\gcc\.exe$' } |
               Select-Object -First 1
        if ($hit) { return $hit.FullName }
    }
    return $null
}

# ---- 已经装好就直接退出 ----------------------------------------------------
$existing = Test-Toolchain
if ($existing) {
    Write-Host "工具链已存在: $existing" -ForegroundColor Green
    exit 0
}

New-Item -ItemType Directory -Force -Path $toolchainDir | Out-Null

# ---- 官方大小（用于校验，镜像内容必须和官方一致）---------------------------
$expectedSize = 0
try {
    $rel = Invoke-RestMethod "https://api.github.com/repos/brechtsanders/winlibs_mingw/releases/tags/$releaseTag" -TimeoutSec 30
    $asset = $rel.assets | Where-Object { $_.name -eq $assetName } | Select-Object -First 1
    if ($asset) { $expectedSize = [int64]$asset.size }
} catch {
    Write-Host '(提示) 查不到官方文件大小，将跳过大小校验' -ForegroundColor DarkYellow
}
if ($expectedSize -gt 0) {
    Write-Host ("官方大小: {0:N1} MB" -f ($expectedSize / 1MB))
}

# ---- 下载（按顺序尝试，成功即停）------------------------------------------
$urls = @()
if ($Direct) {
    $urls += $officialUrl
} else {
    if ($Mirror) { $urls += ($Mirror + $officialUrl) }
    $urls += $officialUrl
    $urls += ("https://gh-proxy.com/" + $officialUrl)
}
$urls = $urls | Select-Object -Unique

$ok = $false

# 已经有下载好的包就复用（重跑脚本时不必再下 264MB）
if (Test-Path $zipPath) {
    $size = (Get-Item $zipPath).Length
    if ($expectedSize -eq 0 -or $size -eq $expectedSize) {
        Write-Host ("复用已下载的安装包: {0:N1} MB" -f ($size / 1MB)) -ForegroundColor Green
        $ok = $true
    } else {
        Write-Host '已有安装包大小不符，重新下载' -ForegroundColor DarkYellow
        Remove-Item $zipPath -Force
    }
}

foreach ($u in ($(if ($ok) { @() } else { $urls }))) {
    Write-Host ''
    Write-Host "下载: $u" -ForegroundColor Cyan
    if (Test-Path $zipPath) { Remove-Item $zipPath -Force }

    & curl.exe -L --fail --retry 2 --retry-delay 2 -o $zipPath $u
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $zipPath)) {
        Write-Host "  失败（curl 退出码 $LASTEXITCODE）" -ForegroundColor DarkYellow
        continue
    }

    $size = (Get-Item $zipPath).Length
    if ($expectedSize -gt 0 -and $size -ne $expectedSize) {
        Write-Host ("  大小不符: {0:N0} != {1:N0}，换下一个源" -f $size, $expectedSize) -ForegroundColor DarkYellow
        continue
    }
    Write-Host ("  完成: {0:N1} MB" -f ($size / 1MB)) -ForegroundColor Green
    $ok = $true
    break
}

if (-not $ok) {
    Write-Host ''
    Write-Host '下载失败。可以试试：' -ForegroundColor Red
    Write-Host '  1. 换镜像:  .\sim\setup_toolchain.ps1 -Mirror "https://gh-proxy.com/"'
    Write-Host '  2. 手动下载后放到 sim\toolchain\winlibs.zip 再重新运行本脚本：'
    $urls | ForEach-Object { Write-Host "       $_" }
    Write-Host '  3. 或者直接安装 MSYS2（https://www.msys2.org），在 MSYS2 里执行'
    Write-Host '       pacman -S mingw-w64-x86_64-gcc'
    Write-Host '     本脚本的 build.ps1 会自动找到 C:\msys64\mingw64\bin\gcc.exe'
    exit 1
}

# ---- 解压 ------------------------------------------------------------------
Write-Host ''
Write-Host '解压中（1GB 左右，需要一会儿）…' -ForegroundColor Cyan
Add-Type -AssemblyName System.IO.Compression.FileSystem
$dest = Join-Path $toolchainDir 'winlibs'
if (Test-Path $dest) { Remove-Item -Recurse -Force $dest }
New-Item -ItemType Directory -Force -Path $dest | Out-Null

# zip 顶层就是 mingw64/，所以直接解到 winlibs/ 下即可
[System.IO.Compression.ZipFile]::ExtractToDirectory($zipPath, $dest)

# ---- 验证 ------------------------------------------------------------------
$gcc = Test-Toolchain
if (-not $gcc) {
    Write-Host '解压后仍找不到 gcc.exe，压缩包可能不完整。' -ForegroundColor Red
    exit 1
}

Write-Host ''
$verOut = & $gcc --version 2>&1 | Select-Object -First 1
Write-Host "验证通过: $gcc" -ForegroundColor Green
Write-Host "          $verOut" -ForegroundColor Green

if (-not $KeepZip) {
    Remove-Item $zipPath -Force -ErrorAction SilentlyContinue
    Write-Host '已删除安装包（加 -KeepZip 可保留）' -ForegroundColor DarkGray
}

Write-Host ''
Write-Host '接下来:' -ForegroundColor Cyan
Write-Host '    .\sim\build.ps1 -Run'
