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
    1.85    Waveshare ESP32-S3-Touch-LCD-1.85 / Rev2.0（触摸独立总线 GPIO1/3）
    1.85C   Waveshare ESP32-S3-Touch-LCD-1.85C（LCD 同 1.85，触摸与 TCA9554 共用 GPIO10/11）
    V2      新款板 A（触摸直连 GPIO7/8，ST77916 v1 初始化序列）
    V3      新款板 B（触摸直连 GPIO7/8，ST77916 v2 初始化序列）

.EXAMPLE
    .\tools\set_hw_version.ps1 1.85C
    .\tools\set_hw_version.ps1 1.85
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [ValidateSet('1.85', '1.85C', 'V1', 'V1C', 'V2', 'V3')]
    [string]$Version
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot

# 每一档 = 一组要写进 sdkconfig 的配置行。
# 注意 1.85C 不是"第四种硬件版本"，而是 V1 的 LCD 配置 + 触摸共用系统 I2C 总线：
#   1.85C 的 CST816 挂在 GPIO10/11（和 TCA9554 同一根总线），INT=GPIO4，复位走 EXIO1。
#   如果按 V1 烧，屏幕正常但触摸完全没反应。
$map = @{
    '1.85'  = @{
        Desc  = 'Waveshare 1.85 / Rev2.0（触摸独立总线 GPIO1/3）'
        Lines = @('CONFIG_OBD_HW_VERSION_V1_WAVESHARE=y')
    }
    'V1'    = @{
        Desc  = 'Waveshare 1.85 / Rev2.0（触摸独立总线 GPIO1/3）'
        Lines = @('CONFIG_OBD_HW_VERSION_V1_WAVESHARE=y')
    }
    '1.85C' = @{
        Desc  = 'Waveshare 1.85C（LCD 同 1.85，触摸与 TCA9554 共用 GPIO10/11）'
        Lines = @(
            'CONFIG_OBD_HW_VERSION_V1_WAVESHARE=y',
            'CONFIG_OBD_TOUCH_SHARED_I2C_BUS=y'
        )
    }
    'V1C'   = @{
        Desc  = 'Waveshare 1.85C（LCD 同 1.85，触摸与 TCA9554 共用 GPIO10/11）'
        Lines = @(
            'CONFIG_OBD_HW_VERSION_V1_WAVESHARE=y',
            'CONFIG_OBD_TOUCH_SHARED_I2C_BUS=y'
        )
    }
    'V2'    = @{
        Desc  = 'New board A（触摸 GPIO7/8，LCD v1 序列）'
        Lines = @('CONFIG_OBD_HW_VERSION_V2_NEW=y')
    }
    'V3'    = @{
        Desc  = 'New board B（触摸 GPIO7/8，LCD v2 序列）'
        Lines = @('CONFIG_OBD_HW_VERSION_V3_NEW=y')
    }
}

$chosen = $map[$Version]
# 切换时要整体清掉的所有相关配置项（含 1.85C 的触摸总线开关）
$allSyms = @(
    'CONFIG_OBD_HW_VERSION_V1_WAVESHARE',
    'CONFIG_OBD_HW_VERSION_V2_NEW',
    'CONFIG_OBD_HW_VERSION_V3_NEW',
    'CONFIG_OBD_TOUCH_SHARED_I2C_BUS'
)

Write-Host ''
Write-Host "选择硬件: $Version  —— $($chosen.Desc)" -ForegroundColor Cyan

# ---------------------------------------------------------------------------
# 1) 写本地默认配置（让选择活过 sdkconfig 重建）
# ---------------------------------------------------------------------------
$localFile = Join-Path $repoRoot 'sdkconfig.defaults.local'
$content = @(
    '# =========================================================================='
    '#  sdkconfig.defaults.local —— 本机专用，不进 git（.gitignore 已排除）'
    '#'
    '#  由 tools\set_hw_version.ps1 生成。tools\idf.ps1 会自动把这个文件一起'
    '#  传给 ESP-IDF，所以即使 sdkconfig 被重建，硬件配置也不会丢。'
    '#'
    "#  当前选择: $Version  ($($chosen.Desc))"
    '# =========================================================================='
) + $chosen.Lines -join "`r`n"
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
    $text = $text.TrimEnd() + "`r`n`r`n# 硬件配置（由 tools\set_hw_version.ps1 设置）`r`n" +
            (($chosen.Lines | ForEach-Object { "$_`r`n" }) -join '')
    # 必须写 UTF-8 无 BOM：Kconfig 解析 sdkconfig 时 BOM 会污染第一行
    [System.IO.File]::WriteAllText($sdkconfig, $text, (New-Object System.Text.UTF8Encoding($false)))

    # 自检：目标档位的每一行都必须存在；且不能有别的硬件版本残留
    $ok = $true
    foreach ($want in $chosen.Lines) {
        if (-not (Select-String -Path $sdkconfig -Pattern "^$([regex]::Escape($want))$" -Quiet)) { $ok = $false }
    }
    $verHits = Select-String -Path $sdkconfig -Pattern '^CONFIG_OBD_HW_VERSION_.*=y$'
    if ($verHits.Count -ne 1) { $ok = $false }

    if (-not $ok) {
        Write-Host "  ! 修改 sdkconfig 后自检异常（硬件版本行 $($verHits.Count) 条）。" -ForegroundColor Yellow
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
Write-Host '  屏幕正常、触摸没反应 → 多半是 1.85C，改用:'
Write-Host '      .\tools\set_hw_version.ps1 1.85C'
Write-Host '  花屏 / 全黑 → 换另一档: .\tools\set_hw_version.ps1 V2  或  V3'
