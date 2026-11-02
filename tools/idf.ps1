<#
.SYNOPSIS
    ESP-IDF 环境一键封装：加载 esp-idf 的 PowerShell 配置，然后把参数原样转给 idf.py。

.DESCRIPTION
    存在的理由：在 Windows 上 `idf.py` 平时并不在 PATH 里，必须先执行 ESP-IDF 安装器
    生成的 Microsoft.v5.5.3.PowerShell_profile.ps1（或 esp-idf\export.ps1）才能用。
    每开一个新终端都要手点一次，对这个仓库的日常"改一行、编译、烧录"来说太啰嗦，
    对不熟命令行的同事更是第一道坎。

    这个脚本每次自己把环境加载好，所以下面这些都能直接用：
        .\tools\idf.ps1 build
        .\tools\idf.ps1 flash
        .\tools\idf.ps1 monitor
        .\tools\idf.ps1 -p COM5 flash          # 手动指定串口
        .\tools\idf.ps1 fullclean
        .\tools\idf.ps1 menuconfig

    另外 flash / monitor 没有显式给 -p 时，会自动挑串口：只有一个就自动用上，
    有多个就列出来让你指定，避免烧错板子。

.PARAMETER IdfArgs
    原样传给 idf.py 的参数。

.EXAMPLE
    .\tools\idf.ps1 build flash
#>
[CmdletBinding()]
param(
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$IdfArgs
)

$ErrorActionPreference = 'Stop'

# 仓库根目录 = 本脚本所在目录(tools)的上一级
$repoRoot = Split-Path -Parent $PSScriptRoot

# ---------------------------------------------------------------------------
#  找 ESP-IDF 环境
# ---------------------------------------------------------------------------
function Find-IdfEnvironment {
    $found = @()

    # 1) 官方 Windows 安装器写在 C:\Espressif\tools 下的 profile（本机即这种）
    if (Test-Path 'C:\Espressif\tools') {
        $p = Get-ChildItem 'C:\Espressif\tools' -Filter 'Microsoft.v*.PowerShell_profile.ps1' `
                -ErrorAction SilentlyContinue |
             Sort-Object Name -Descending |
             Select-Object -ExpandProperty FullName
        if ($p) { $found += $p }
    }

    # 2) 手动 clone esp-idf 的部署方式
    foreach ($p in @("$env:USERPROFILE\esp\esp-idf\export.ps1",
                     "$env:USERPROFILE\esp\esp-idf\v5.5.3\esp-idf\export.ps1")) {
        if (Test-Path $p) { $found += $p }
    }

    # 3) 已经设置了 IDF_PATH 的情况
    if ($env:IDF_PATH) {
        $p = Join-Path $env:IDF_PATH 'export.ps1'
        if (Test-Path $p) { $found += $p }
    }

    return $found
}

if (-not (Get-Command idf.py -ErrorAction SilentlyContinue)) {
    $envs = Find-IdfEnvironment
    if (-not $envs -or $envs.Count -eq 0) {
        Write-Host ''
        Write-Host '找不到 ESP-IDF 环境。' -ForegroundColor Red
        Write-Host '请先按 docs/DEVELOPMENT_ENV.md 安装 ESP-IDF v5.5.3，然后重试。'
        Write-Host ''
        exit 1
    }
    foreach ($p in $envs) {
        try {
            # profile 会打印一大段横幅，这里不需要
            . $p *> $null
            if (Get-Command idf.py -ErrorAction SilentlyContinue) { break }
        } catch {
            # 某个候选 profile 加载失败就试下一个
        }
    }
}

if (-not (Get-Command idf.py -ErrorAction SilentlyContinue)) {
    Write-Host 'ESP-IDF 环境加载失败，请参考 docs/DEVELOPMENT_ENV.md。' -ForegroundColor Red
    exit 1
}

# ---------------------------------------------------------------------------
#  flash / monitor 自动选串口
# ---------------------------------------------------------------------------
if (-not $IdfArgs -or $IdfArgs.Count -eq 0) {
    Write-Host '用法: .\tools\idf.ps1 <idf.py 的参数>' -ForegroundColor Cyan
    Write-Host '例如: .\tools\idf.ps1 build'
    Write-Host '      .\tools\idf.ps1 flash'
    Write-Host '      .\tools\idf.ps1 -p COM5 flash monitor'
    exit 0
}

$needsPort = ($IdfArgs -contains 'flash') -or ($IdfArgs -contains 'monitor')
$hasPort   = ($IdfArgs -contains '-p') -or ($IdfArgs -contains '--port')

if ($needsPort -and -not $hasPort) {
    $ports = @([System.IO.Ports.SerialPort]::GetPortNames())
    if ($ports.Count -eq 1) {
        $IdfArgs = @('-p', $ports[0]) + $IdfArgs
        Write-Host "自动使用串口 $($ports[0])" -ForegroundColor DarkGray
    } elseif ($ports.Count -eq 0) {
        Write-Host '没有检测到串口。请插好开发板（数据线，不是只充电的线），或用 -p COMx 指定。' -ForegroundColor Yellow
    } else {
        Write-Host "检测到多个串口: $($ports -join ', ')" -ForegroundColor Yellow
        Write-Host '请用 -p COMx 明确指定，例如: .\tools\idf.ps1 -p COM5 flash' -ForegroundColor Yellow
    }
}

# ---------------------------------------------------------------------------
#  本地配置覆盖（不进仓库）
#
#  存在 sdkconfig.defaults.local 时，把它一起传给 ESP-IDF。用途：不同人的开发板
#  硬件版本不同（见 menuconfig 里的 OBD display hardware version），而 sdkconfig
#  是 gitignore 的、机器本地生成——一旦 sdkconfig 被重建，menuconfig 里的选择就会
#  悄悄退回默认值。把这个选择写进 sdkconfig.defaults.local 就能长期生效，且不影响别人。
#
#  注意 SDKCONFIG_DEFAULTS 是**替换**默认列表而不是追加，所以必须显式带上
#  sdkconfig.defaults；目标专属的 sdkconfig.defaults.esp32s3 ESP-IDF 会自动附加
#  （已实测：蓝牙栈大小 / PSRAM / 16MB Flash 这些配置都还在）。
# ---------------------------------------------------------------------------
$localDefaults = Join-Path $repoRoot 'sdkconfig.defaults.local'
if (Test-Path $localDefaults) {
    $env:SDKCONFIG_DEFAULTS = 'sdkconfig.defaults;sdkconfig.defaults.local'
    Write-Host '使用本地配置覆盖: sdkconfig.defaults.local' -ForegroundColor DarkGray
}

# ---------------------------------------------------------------------------
#  执行
# ---------------------------------------------------------------------------
Push-Location $repoRoot
try {
    idf.py @IdfArgs
    $code = $LASTEXITCODE
} finally {
    Pop-Location
}

if ($null -eq $code) { $code = 0 }
exit $code
