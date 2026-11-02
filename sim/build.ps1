<#
.SYNOPSIS
    编译（并可选运行）PC 模拟器。

.DESCRIPTION
    找一个可用的原生 C 编译器，配置 CMake + Ninja，然后构建 sim/。

    编译器查找顺序：
      1. sim/toolchain/ 下的便携 GCC（由 setup_toolchain.ps1 下载，推荐）
      2. 系统 PATH 里的 gcc
      3. MSYS2 的 C:\msys64\mingw64\bin\gcc.exe

    cmake / ninja 优先用 PATH 里的；找不到就用 ES32-IDF 自带的那份
    （C:\Espressif\tools\...），省一次安装。

.PARAMETER Clean
    先删掉 sim/build 再配置。

.PARAMETER Run
    编译成功后直接启动模拟器。

.PARAMETER Watch
    监听模式：改完保存自动重建并重启模拟器（接近 Android Studio 的 Apply Changes）。
    Ctrl+C 退出。

.PARAMETER Page
    启动时打开哪一页，例如 temp / info / settings / temp-cfg（--list 可列出全部）。

.PARAMETER Lang
    en 或 zh。

.PARAMETER Scale
    窗口放大倍数 1~6，默认 2。

.PARAMETER SimArgs
    其余原样传给 obd_sim.exe 的参数，例如 @('--screenshot','a.bmp')。

.EXAMPLE
    .\sim\build.ps1
    .\sim\build.ps1 -Run -Page temp -Lang zh
    .\sim\build.ps1 -Watch -Page settings -Lang zh
#>
[CmdletBinding()]
param(
    [switch]$Clean,
    [switch]$Run,
    [switch]$Watch,
    [string]$Page,
    [string]$Lang,
    [int]$Scale = 0,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$SimArgs
)

$ErrorActionPreference = 'Stop'
$simDir = $PSScriptRoot
$rootDir = Split-Path -Parent $simDir
$buildDir = Join-Path $simDir 'build'

# 把方便的参数翻译成 obd_sim.exe 的命令行
$simArgsFinal = @()
if ($Page)  { $simArgsFinal += @('--page', $Page) }
if ($Lang)  { $simArgsFinal += @('--lang', $Lang) }
if ($Scale -gt 0) { $simArgsFinal += @('--scale', "$Scale") }
if ($SimArgs) { $simArgsFinal += $SimArgs }

# ---------------------------------------------------------------------------
#  监听模式用的小工具
#
#  为什么不做"真正的热重载"：这是静态链接的 C 程序，改一行要重新链接整个
#  obd_sim.exe；要做到"运行中替换代码"得把界面编成 DLL 再热加载，而 LVGL
#  对象指针、全局状态都会失效，风险远大于收益。
#  实际体验已经够快：增量编译 2~4 秒 + 自动重启窗口，接近 Android Studio 的
#  "Apply Changes"。
# ---------------------------------------------------------------------------
$script:simProc = $null

function Stop-Sim {
    if ($script:simProc -and -not $script:simProc.HasExited) {
        Stop-Process -Id $script:simProc.Id -Force -ErrorAction SilentlyContinue
        Start-Sleep -Milliseconds 200
    }
    # 兜底：杀掉任何残留实例，否则链接器写不进 exe（Permission denied）
    Get-Process obd_sim -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
    $script:simProc = $null
}

function Start-Sim {
    $exe = Join-Path $buildDir 'obd_sim.exe'
    if (-not (Test-Path $exe)) { return }
    $script:simProc = Start-Process -FilePath $exe -ArgumentList $simArgsFinal -PassThru
}

# 源文件快照：路径 + 修改时间 + 大小。变了就重建。
function Get-SourceSnapshot {
    $roots = @(
        (Join-Path $rootDir 'main\export_path'),
        (Join-Path $rootDir 'main\app_obd_dsp'),
        (Join-Path $rootDir 'main\bsp_obd_dsp'),
        (Join-Path $simDir 'stubs'),
        (Join-Path $simDir 'port'),
        (Join-Path $simDir 'main.c'),
        (Join-Path $simDir 'CMakeLists.txt')
    )
    $parts = foreach ($r in $roots) {
        if (-not (Test-Path $r)) { continue }
        if ((Get-Item $r).PSIsContainer) {
            Get-ChildItem $r -Recurse -Include *.c,*.h -File -ErrorAction SilentlyContinue |
                ForEach-Object { "$($_.FullName)|$($_.LastWriteTimeUtc.Ticks)|$($_.Length)" }
        } else {
            $f = Get-Item $r
            "$($f.FullName)|$($f.LastWriteTimeUtc.Ticks)|$($f.Length)"
        }
    }
    return ($parts -join "`n")
}

function Find-Gcc {
    # 1) 便携工具链（winlibs 的 zip 解压后是 mingw64/ 一层）
    foreach ($p in @(
        (Join-Path $simDir 'toolchain\winlibs\mingw64\bin\gcc.exe'),
        (Join-Path $simDir 'toolchain\mingw64\bin\gcc.exe')
    )) {
        if (Test-Path $p) { return $p }
    }
    # 便携工具链被解开成别的目录名的情况
    $toolchainRoot = Join-Path $simDir 'toolchain'
    if (Test-Path $toolchainRoot) {
        $hit = Get-ChildItem $toolchainRoot -Recurse -Filter 'gcc.exe' -ErrorAction SilentlyContinue |
               Where-Object { $_.FullName -match '\\bin\\gcc\.exe$' } |
               Select-Object -First 1
        if ($hit) { return $hit.FullName }
    }
    # 2) PATH
    $cmd = Get-Command gcc -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    # 3) MSYS2
    foreach ($p in @('C:\msys64\mingw64\bin\gcc.exe', 'C:\msys64\ucrt64\bin\gcc.exe')) {
        if (Test-Path $p) { return $p }
    }
    return $null
}

function Find-Tool([string]$name, [string[]]$fallbacks) {
    $cmd = Get-Command $name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    foreach ($p in $fallbacks) { if (Test-Path $p) { return $p } }
    return $null
}

$gcc = Find-Gcc
if (-not $gcc) {
    Write-Host ''
    Write-Host '找不到可用的 C 编译器。' -ForegroundColor Red
    Write-Host '请先执行一次（约 264MB 下载）：'
    Write-Host '    .\sim\setup_toolchain.ps1'
    Write-Host ''
    exit 1
}

$cmake = Find-Tool 'cmake' @('C:\Espressif\tools\cmake\3.30.2\bin\cmake.exe')
$ninja = Find-Tool 'ninja' @('C:\Espressif\tools\ninja\1.12.1\ninja.exe')

if (-not $cmake) {
    Write-Host '找不到 cmake。' -ForegroundColor Red
    Write-Host '它随 ESP-IDF 一起安装（C:\Espressif\tools\cmake\...），或自行安装。'
    exit 1
}
if (-not $ninja) {
    Write-Host '找不到 ninja（CMake 也能用别的生成器，但这里默认 Ninja）。' -ForegroundColor Red
    Write-Host '它随 ESP-IDF 一起安装（C:\Espressif\tools\ninja\...）。'
    exit 1
}

Write-Host "编译器 : $gcc" -ForegroundColor DarkGray
Write-Host "cmake  : $cmake" -ForegroundColor DarkGray
Write-Host "ninja  : $ninja" -ForegroundColor DarkGray

if ($Clean -and (Test-Path $buildDir)) {
    Write-Host '清理 build 目录…' -ForegroundColor Yellow
    Remove-Item -Recurse -Force $buildDir
}

# cmake 需要 ninja 在 PATH 里（或传 -DCMAKE_MAKE_PROGRAM）
$env:PATH = (Split-Path $ninja) + ';' + $env:PATH

Write-Host '配置…' -ForegroundColor Cyan
& $cmake -S $simDir -B $buildDir -G Ninja `
    "-DCMAKE_C_COMPILER=$gcc" `
    "-DCMAKE_MAKE_PROGRAM=$ninja" `
    -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host '编译…' -ForegroundColor Cyan
& $cmake --build $buildDir
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$exe = Join-Path $buildDir 'obd_sim.exe'
if (-not (Test-Path $exe)) {
    Write-Host "编译结束但找不到 $exe" -ForegroundColor Red
    exit 1
}
Write-Host ''
Write-Host "构建完成: $exe" -ForegroundColor Green

# ---------------------------------------------------------------------------
#  监听模式：改完保存就自动重建并重启模拟器
# ---------------------------------------------------------------------------
if ($Watch) {
    Write-Host ''
    Write-Host '监听模式已启动：修改 main/ 或 sim/ 下的 .c/.h 并保存，会自动重建+重启。' -ForegroundColor Cyan
    Write-Host '按 Ctrl+C 退出。' -ForegroundColor Cyan

    Stop-Sim
    Start-Sim
    $snapshot = Get-SourceSnapshot

    try {
        while ($true) {
            Start-Sleep -Milliseconds 700
            $now = Get-SourceSnapshot
            if ($now -eq $snapshot) { continue }

            $snapshot = $now
            Write-Host ''
            Write-Host '检测到源码改动，重建…' -ForegroundColor Yellow
            Stop-Sim          # 必须先停：exe 被占用时链接器会 Permission denied

            & $cmake --build $buildDir
            if ($LASTEXITCODE -eq 0) {
                Write-Host '重建成功，重启模拟器' -ForegroundColor Green
                Start-Sim
            } else {
                # 编译失败不退出，改对了下次保存会自动再试
                Write-Host '编译失败——修正后保存即可再次尝试' -ForegroundColor Red
            }
        }
    } finally {
        Stop-Sim
    }
    exit 0
}

if ($Run) {
    Write-Host '启动模拟器…' -ForegroundColor Green
    Stop-Sim
    & $exe @simArgsFinal
} else {
    Write-Host '运行:'
    Write-Host "    $exe --page temp --lang zh"
    Write-Host ''
    Write-Host '或者用监听模式（改代码自动重建重启）:'
    Write-Host "    .\sim\build.ps1 -Watch -Page temp -Lang zh"
}

