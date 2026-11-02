<#
.SYNOPSIS
    一键：拉取最新代码 → 编译 → 烧录到板子。

.DESCRIPTION
    给"只使用、不改代码"的同事用。你（作者）改完代码 push 之后，
    他只需要双击一次 更新并烧录.cmd（或运行本脚本），就能拿到最新版本。

    它做的事：
      1. 检查 Git / ESP-IDF 是否就绪（缺什么会明确告诉你怎么装）
      2. git pull（只做快进合并；如果他有本地改动，会停下来提示，不会强行覆盖）
      3. 如果 sdkconfig.defaults 有变化，先删掉本地 sdkconfig，
         让编译按新的默认配置重新生成（否则配置会悄悄不一致）
      4. 编译
      5. 自动挑串口烧录
      6. 打印当前 build tag，方便和作者核对"是不是同一个版本"

.PARAMETER Port
    指定串口，例如 COM5。不填则自动检测（只有一个串口时自动用）。

.PARAMETER NoFlash
    只更新+编译，不烧录（想先看看编译结果时用）。

.PARAMETER NoPull
    跳过拉取，只重新编译+烧录（本地调试脚本自身时用）。

.EXAMPLE
    .\tools\sync_and_flash.ps1
    .\tools\sync_and_flash.ps1 -Port COM5
    .\tools\sync_and_flash.ps1 -NoFlash
#>
[CmdletBinding()]
param(
    [string]$Port,
    [switch]$NoFlash,
    [switch]$NoPull
)

$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$IdfScript = Join-Path $PSScriptRoot 'idf.ps1'

function Write-Step([int]$n, [int]$total, [string]$text) {
    Write-Host ""
    Write-Host "[$n/$total] $text" -ForegroundColor Cyan
}

function Fail([string]$msg, [string]$hint) {
    Write-Host ""
    Write-Host "✗ $msg" -ForegroundColor Red
    if ($hint) {
        Write-Host ""
        Write-Host $hint -ForegroundColor Yellow
    }
    exit 1
}

Write-Host "=============================================" -ForegroundColor White
Write-Host "  OBD 仪表 —— 一键更新并烧录" -ForegroundColor White
Write-Host "=============================================" -ForegroundColor White

$total = if ($NoFlash) { 3 } else { 4 }

# ---------------------------------------------------------------------------
# 1. 环境检查
# ---------------------------------------------------------------------------
Write-Step 1 $total '检查环境'

if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    Fail '找不到 Git' @'
请先安装 Git：
  https://git-scm.com/download/win      （一路默认安装即可）
或者安装 GitHub Desktop（自带 Git）：
  https://desktop.github.com/
装完后关掉这个窗口，重新双击运行。
'@
}

if (-not (Test-Path $IdfScript)) {
    Fail "找不到 $IdfScript" '工程目录不完整，请重新克隆。'
}

$hasGit = Test-Path (Join-Path $repoRoot '.git')
if (-not $hasGit -and -not $NoPull) {
    Fail '这个文件夹不是 Git 仓库' @'
说明代码不是用 git clone 拿下来的（可能直接解压了压缩包）。
请删掉这个文件夹，改用 GitHub Desktop 或 git clone 重新获取。
'@
}

Write-Host '  ✓ Git 就绪' -ForegroundColor Green

# ---------------------------------------------------------------------------
# 2. 拉取最新代码
# ---------------------------------------------------------------------------
$before = $null
if ($NoPull) {
    Write-Host ""
    Write-Host '  （已跳过拉取）' -ForegroundColor DarkGray
} else {
    Write-Step 2 $total '同步最新代码'

    Push-Location $repoRoot
    try {
        $before = (& git rev-parse HEAD 2>$null)

        # 先用 fetch 看远端有没有更新，避免每次都打印一堆东西
        & git fetch --prune 2>&1 | Out-Null
        if ($LASTEXITCODE -ne 0) {
            Fail '连不上 GitHub' @'
可能是网络问题，或者你还没被加进这个仓库。
  * 如果作者刚邀请你，请先点邮件里的 Accept invitation
  * 如果网络不稳，稍后重试
'@
        }

        $branch = (& git rev-parse --abbrev-ref HEAD).Trim()
        $local  = (& git rev-parse HEAD).Trim()
        $remote = (& git rev-parse "origin/$branch" 2>$null)

        if ($remote -and $local -ne $remote.Trim()) {
            # 只做快进：他不会改代码，正常情况下永远能快进
            & git merge --ff-only "origin/$branch" 2>&1 | Out-Null
            if ($LASTEXITCODE -ne 0) {
                Fail '本地有改动，无法自动更新' @'
你可能不小心改过工程里的文件。请把下面这段发给作者，不要自己乱操作：

    git status
'@
            }
            Write-Host '  ✓ 已更新到最新版本' -ForegroundColor Green

            $after = (& git rev-parse HEAD).Trim()
            Write-Host ''
            Write-Host '  本次新增的改动:' -ForegroundColor DarkGray
            & git log --oneline "$before..$after" 2>$null | ForEach-Object { "    $_" }
        } else {
            Write-Host '  ✓ 已经是最新版本，无需更新' -ForegroundColor Green
        }
    } finally {
        Pop-Location
    }
}

# ---------------------------------------------------------------------------
# 2.5 配置变化处理
#
# sdkconfig 是本地生成的、不进仓库；如果作者改了 sdkconfig.defaults，
# 本地的旧 sdkconfig 不会自动跟着变，编译出来的固件配置就和作者的不一样了。
# 这不是能靠肉眼发现的问题，所以这里主动处理：检测到变化就删掉本地 sdkconfig，
# 让编译按新的默认值重新生成。
# ---------------------------------------------------------------------------
if (-not $NoPull -and $before) {
    Push-Location $repoRoot
    try {
        $after = (& git rev-parse HEAD).Trim()
        $changed = & git diff --name-only "$before" "$after" 2>$null
        if ($changed -match 'sdkconfig\.defaults') {
            $localCfg = Join-Path $repoRoot 'sdkconfig'
            if (Test-Path $localCfg) {
                Remove-Item $localCfg -Force
                Write-Host '  ! 作者改了默认配置，已删除本地 sdkconfig（编译时会重新生成，本次会慢一些）' -ForegroundColor Yellow
            }
        }
    } finally {
        Pop-Location
    }
}

# ---------------------------------------------------------------------------
# 3. 编译
# ---------------------------------------------------------------------------
Write-Step $(if ($NoPull) { 2 } else { 3 }) $total '编译固件（首次会下载依赖，请耐心等）'

$buildLog = & $IdfScript build 2>&1
$buildExit = $LASTEXITCODE
if ($buildExit -ne 0) {
    $buildLog | Select-Object -Last 30 | ForEach-Object { Write-Host "  $_" }
    Fail '编译失败' @'
请把上面最后 20 行左右的报错发给作者。
常见原因：网络中断（依赖没下全）→ 重试一次。
'@
}
$buildLog | Select-String -Pattern 'binary size|Project build complete' |
    ForEach-Object { Write-Host "  $($_.Line.Trim())" -ForegroundColor DarkGray }
Write-Host '  ✓ 编译成功' -ForegroundColor Green

if ($NoFlash) {
    Write-Host ''
    Write-Host '（已跳过烧录，因为指定了 -NoFlash）' -ForegroundColor Yellow
    exit 0
}

# ---------------------------------------------------------------------------
# 4. 烧录
# ---------------------------------------------------------------------------
Write-Step 4 $total '烧录到开发板'

if (-not $Port) {
    $ports = @([System.IO.Ports.SerialPort]::GetPortNames())
    if ($ports.Count -eq 1) {
        $Port = $ports[0]
        Write-Host "  自动选择串口 $Port" -ForegroundColor DarkGray
    } elseif ($ports.Count -eq 0) {
        Fail '没有检测到开发板' @'
请检查：
  1. 用的是能传数据的 USB 线（不是纯充电线）
  2. 板子已通电（指示灯亮）
  3. 换一个电脑机身上的 USB 口试试
  4. 打开"设备管理器 → 端口(COM 和 LPT)"看看有没有 COM 口
'@
    } else {
        Fail "检测到多个串口: $($ports -join ', ')" @"
请明确指定用哪个，例如：
    .\tools\sync_and_flash.ps1 -Port $($ports[0])
"@
    }
}

$flashLog = & $IdfScript -p $Port flash 2>&1
if ($LASTEXITCODE -ne 0) {
    $flashLog | Select-Object -Last 25 | ForEach-Object { Write-Host "  $_" }
    Fail '烧录失败' @'
常见原因：
  * 串口被占用 → 关掉正在运行的 monitor 窗口（或 Ctrl+]）
  * 板子没进下载模式 → 按住 BOOT 键，点一下 RST，松开 BOOT，再试
  * 线或口有问题 → 换线/换 USB 口
'@
}
Write-Host '  ✓ 烧录完成' -ForegroundColor Green

# ---------------------------------------------------------------------------
# 完成：报告当前版本，方便和作者核对
# ---------------------------------------------------------------------------
Push-Location $repoRoot
if ($hasGit) {
    $hash   = (& git rev-parse --short=12 HEAD).Trim()
    $count  = (& git rev-list --count HEAD).Trim()
    $br     = (& git rev-parse --abbrev-ref HEAD).Trim()
    $tag    = "$br-$count-$hash"
    $msg    = (& git log -1 --pretty=format:'%s' 2>$null)
} else {
    $tag = '(非 git 目录，无法获取)'
    $msg = ''
}
Pop-Location

Write-Host ""
Write-Host "=============================================" -ForegroundColor Green
Write-Host "  完成！板子会自动重启，屏幕上就是最新版本" -ForegroundColor Green
Write-Host "=============================================" -ForegroundColor Green
Write-Host "  当前版本 : $tag"
Write-Host "  提交说明 : $msg"
Write-Host ""
Write-Host "  想核对版本：板子上进入 EasterEgg / OTA 页面，" -ForegroundColor DarkGray
Write-Host "  显示的 build tag 应该和上面一致。" -ForegroundColor DarkGray
