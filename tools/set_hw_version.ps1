<#
.SYNOPSIS
    选择开发板硬件版本（V1 / V2 / V3），让设置长期生效。

.DESCRIPTION
    为什么需要这个脚本：
        本工程通过 menuconfig 里的一个选项支持三种硬件，引脚和 LCD 初始化序列都不同：
          V1  触摸 GPIO1/3 + EXIO1 复位，有 TCA9554 / ADS1115   （Waveshare 1.85）
          V2  触摸 GPIO7/8 + RST40/INT41，无 TCA9554 / ADS1115   （新款板 A）
          V3  同 V2 引脚，LCD 初始化序列不同                    （新款板 B）

        而 menuconfig 的选择只存在 sdkconfig 里，sdkconfig 是 gitignore 的、
        每台机器本地生成。一旦 sdkconfig 被重建（换机器、删过、作者改了默认配置），
        选择就会退回默认的 V1 —— 表现就是"屏幕花屏"或"触摸没反应"。

    本脚本做两件事：
        1. 写 sdkconfig.defaults.local（不进仓库，长期生效，不影响别人）
        2. 直接改当前的 sdkconfig，免去重新 menuconfig

    之后用 tools\idf.ps1 build 就会自动带上这个设置（idf.ps1 会设置
    SDKCONFIG_DEFAULTS 环境变量）。

.PARAMETER Version
    V1 / V2 / V3。不确定就用 V1 试，不行再 V2、V3。

.EXAMPLE
    .\tools\set_hw_version.ps1 V2
    .\tools\set_hw_version.ps1 V1     # 恢复默认
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [ValidateSet('V1', 'V2', 'V3')]
    [string]$Version
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot

$map = @{
    'V1' = @{ Sym = 'CONFIG_OBD_HW_VERSION_V1_WAVESHARE'; Desc = 'Waveshare 1.85（触摸 GPIO1/3）' }
    'V2' = @{ Sym = 'CONFIG_OBD_HW_VERSION_V2_NEW';       Desc = 'New board A（触摸 GPIO7/8，LCD v1 序列）' }
    'V3' = @{ Sym = 'CONFIG_OBD_HW_VERSION_V3_NEW';       Desc = 'New board B（触摸 GPIO7/8，LCD v2 序列）' }
}

$chosen = $map[$Version]
$allSyms = $map.Values | ForEach-Object { $_.Sym }

Write-Host ''
Write-Host "选择硬件版本: $Version  —— $($chosen.Desc)" -ForegroundColor Cyan

# ---------------------------------------------------------------------------
# 1) 写本地默认配置（让选择活过 sdkconfig 重建）
# ---------------------------------------------------------------------------
$localFile = Join-Path $repoRoot 'sdkconfig.defaults.local'
$content = @(
    '# =========================================================================='
    '#  sdkconfig.defaults.local —— 本机专用，不进 git（.gitignore 已排除）'
    '#'
    '#  由 tools\set_hw_version.ps1 生成。tools\idf.ps1 会自动把这个文件一起'
    '#  传给 ESP-IDF，所以即使 sdkconfig 被重建，硬件版本也不会丢。'
    '#'
    "#  当前选择: $Version  ($($chosen.Desc))"
    '# =========================================================================='
    "$($chosen.Sym)=y"
) -join "`r`n"
# 用 .NET 写，避免 Windows PowerShell 5.1 的 utf8 编码带 BOM（Kconfig 不喜欢 BOM）
[System.IO.File]::WriteAllText($localFile, $content + "`r`n", (New-Object System.Text.UTF8Encoding($false)))
Write-Host "  ✓ 已写入 $localFile" -ForegroundColor Green

# ---------------------------------------------------------------------------
# 2) 同步修改现有的 sdkconfig（省去重新 menuconfig 的麻烦）
#
#    Kconfig 对 choice 组只写"被选中"的那一行，其余不写；
#    所以这里先删掉所有相关行，再追加选中的那一行。
# ---------------------------------------------------------------------------
$sdkconfig = Join-Path $repoRoot 'sdkconfig'
if (Test-Path $sdkconfig) {
    $text = Get-Content $sdkconfig -Raw -Encoding utf8

    foreach ($sym in $allSyms) {
        # 删掉形如 "CONFIG_...=y" 和 "# CONFIG_... is not set" 的行
        $text = [regex]::Replace($text, "(?m)^[ \t]*#?[ \t]*$([regex]::Escape($sym))[^\r\n]*\r?\n", '')
    }
    $text = $text.TrimEnd() + "`r`n`r`n# 硬件版本（由 tools\set_hw_version.ps1 设置）`r`n$($chosen.Sym)=y`r`n"
    # 必须写 UTF-8 无 BOM：Kconfig 解析 sdkconfig 时 BOM 会污染第一行
    [System.IO.File]::WriteAllText($sdkconfig, $text, (New-Object System.Text.UTF8Encoding($false)))

    # 自检：必须恰好一行 =y，且没有其它档残留
    $hits = Select-String -Path $sdkconfig -Pattern '^CONFIG_OBD_HW_VERSION_.*=y$'
    if ($hits.Count -ne 1 -or $hits[0].Line -notmatch [regex]::Escape($chosen.Sym)) {
        Write-Host "  ! 修改 sdkconfig 后自检异常（找到 $($hits.Count) 行）。" -ForegroundColor Yellow
        Write-Host "    已删除 sdkconfig，下次编译会按本地默认配置重新生成（会慢一些）。" -ForegroundColor Yellow
        Remove-Item $sdkconfig -Force
    } else {
        Write-Host "  ✓ 已更新 sdkconfig" -ForegroundColor Green
    }
} else {
    Write-Host '  · 当前还没有 sdkconfig，下次编译会按本地默认配置生成' -ForegroundColor DarkGray
}

# ---------------------------------------------------------------------------
Write-Host ''
Write-Host '接下来：' -ForegroundColor Cyan
Write-Host '    .\tools\idf.ps1 build'
Write-Host '    .\tools\idf.ps1 flash'
Write-Host ''
Write-Host '烧完看板子：' -ForegroundColor Cyan
Write-Host '  屏幕正常 + 触摸正常  → 这档就对了，不用再改'
Write-Host '  花屏 / 全黑 / 触摸无反应 → 换另一档再试:'
Write-Host '      .\tools\set_hw_version.ps1 V2   或   V3   或   V1'
