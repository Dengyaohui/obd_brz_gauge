# PC 模拟器（在电脑上预览界面，不需要开发板）

把工程里**真实的界面代码**编译成一个 Windows 程序，在窗口里用鼠标当触摸，改一行代码编译几秒就能看到效果——不用烧板子、不用等一两分钟。

```
sim/
├── main.c                 入口：页面表、翻页/切语言、主循环
├── port/win32_port.c      LVGL 的 Win32 显示 + 鼠标输入端口（零第三方依赖）
├── stubs/stubs.c          ESP-IDF / BLE / NVS 的替身实现
├── stubs/                 esp_*.h、freertos/* 等同名头文件（遮蔽真身）
├── lv_conf.h              LVGL 配置（由 make_lv_conf.py 生成，别手改）
├── make_lv_conf.py        从 LVGL 官方模板生成 lv_conf.h
├── setup_toolchain.ps1    下载便携 GCC（一次性）
├── build.ps1              配置 + 编译（可 -Run 直接启动）
└── CMakeLists.txt
```

---

## 快速开始

```powershell
# 一次性：下载便携 MinGW-w64 GCC（约 264MB，不需要管理员权限）
.\sim\setup_toolchain.ps1

# 编译并运行
.\sim\build.ps1 -Run

# 指定页面 / 语言 / 放大倍数
.\sim\build.ps1 -Run -Page settings -Lang zh -Scale 3

# 监听模式：改完保存自动重建并重启（接近 Android Studio 的 Apply Changes）
.\sim\build.ps1 -Watch -Page temp -Lang zh
```

首次编译需要 `managed_components/lvgl__lvgl`（LVGL 源码）。如果还没下载过，先在工程根目录执行一次：

```powershell
.\tools\idf.ps1 build
```

## 操作

| 按键 | 作用 |
|---|---|
| `←` / `→` | 上一页 / 下一页 |
| `L` | 中/英文切换（会重建页面，中文渲染能立刻看到） |
| `F` | 循环放大倍数提示（实际倍数在启动时确定） |
| `R` | 重建当前页（改了默认配置后按） |
| `ESC` / `Q` | 退出 |

鼠标左键 = 触摸按下，按住移动 = 拖动。

命令行参数：

```powershell
.\sim\build\obd_sim.exe --list                       # 列出所有页面
.\sim\build\obd_sim.exe --page temp --lang zh        # 中文 · TEMP 页
.\sim\build\obd_sim.exe --page settings --scale 3    # 放大 3 倍

# 不开窗口，直接把整屏渲染成 BMP 后退出（适合批量检查/留档）
.\sim\build\obd_sim.exe --page info --lang zh --screenshot shot.bmp
```

> 截图是 360×360、与板上分辨率一致。转成 PNG 便于查看：
> `Add-Type -AssemblyName System.Drawing` 后 `[System.Drawing.Image]::FromFile('shot.bmp').Save('shot.png')`。

页面名可用 `debug` 里的名字，如 `temp` `info` `chart` `needle` `gear` `rpm` `speed`
`settings` `multigauge` `temp-cfg` `info-cfg` `needle-cfg` `chart-cfg`
`chart-alarm` `rpm-warn` `oil-warn` `ble-scan` `protocol` `ota` `easteregg` `logo` `intro`。

---

## 哪些是真实代码，哪些是替身

| 部分 | 状态 | 说明 |
|---|---|---|
| `main/export_path/screens/*.c` | **真实** | 所有页面原样编译 |
| `main/export_path/ui_helpers.c` / `ui_theme.c` / `ui_disp_item.c` / `ui_i18n.c` | **真实** | 布局、主题色、数据项名称/单位、多语言 |
| `main/export_path/fonts/*` | **真实** | 原版 Typodermic + 中文子集，字号/字重与板上一致 |
| LVGL 本体 | **真实** | 直接用 `managed_components` 里那份 8.4.0，和板上同一个版本 |
| `nvs_storage` | 替身 | 内存里一份默认配置（见 `stubs.c` 的 `sim_cfg_defaults()`） |
| `elm327_ble_client` | 替身 | 永远"未连接"，所以界面显示 `NO SIGNAL` |
| `FreeRTOS` 锁 / 延时 | 替身 | 单线程，锁永远成功 |
| `ui.c` / `ui_ext.c` | **不编译** | 依赖 BLE / ESP-NOW / OTA / 开机动画；被页面调用的几个入口在 `stubs.c` 里补空实现 |
| `theme_engine` 主题包 | 不支持 | 需要 SPIFFS 主题分区；`ThemeGauge` 页因此未纳入 |

### 为什么不用 SDL2

LVGL 官方模拟器基于 SDL2，但需要额外下载/分发 DLL，对"给同事同步工程"是负担。
这里只用到"一个窗口 + 鼠标当触摸"，Win32 GDI 完全够用，而 GDI 是 Windows 自带的——
**除了 GCC，不需要安装/分发任何东西**。

### 颜色为什么可信

`lv_conf.h` 里 `LV_COLOR_DEPTH 16`，和板上 `CONFIG_LV_COLOR_DEPTH=16` 一致，
所以配色、渐变、抗锯齿的观感和真机相同。

---

## 局限（当前版本）

1. **数据是假的**：`TEMP` / `INFO` 两页由 `sim_apply_temp_page()` /
   `sim_apply_info_page()`（在 `stubs.c`）按 NVS 里的映射填入
   `disp_item_sweep_value()` 取的代表值，用来判断字号、对齐、配色和中文渲染；
   其他页面仍显示 `--`，因为它们的数据由 `ui.c` 的定时器驱动。
2. **不模拟开机动画/主题包**：`Logo`/`Intro` 页能打开，但动画不会跑。
3. **无 BLE 扫描列表**：`BLE-SCAN` 页正常显示空列表。
4. **字体渲染**和真机完全一致（同一份 LVGL + 同一份字体文件），可以放心用它检查中文是否缺字。

> 为什么要单独写"首帧数据"：页面自己只写占位文本（`RPM` / `--`），真正的
> 名称/单位/颜色/数值是由 `ui.c` 里的定时器按 NVS 映射填进去的。而 `ui.c` 不参与
> 模拟器编译，所以不补这一步的话，TEMP/INFO 会永远停在占位符上——切中英文也没变化，
> 看起来像"多语言失效"，其实只是没数据。

---

## 下一步可以加什么

### 喂假数据，让表盘动起来

在 `stubs/stubs.c` 里给 `obd_data_cache` 加实现，例如：

```c
// 每秒递增，让转速表能看到指针动
int16_t obd_cache_get_rpm(void) { static int16_t r = 800; r += 100; if (r > 7000) r = 800; return r; }
```

具体函数名看 `main/app_obd_dsp/obd_data_cache.h`。然后主循环里调用
`ui_needle_page_update()`（或你关心的那个刷新函数）即可——这一步还没接，
因为工程里刷新逻辑在 `ui.c` 的定时器里，需要小幅搬迁。

### 加一张新页面

1. 在 `main.c` 的 `s_pages[]` 表里加一行（名字 + `xxx_screen_init` + 全局指针）；
2. 如果它依赖新的 ESP-IDF API，在 `stubs/` 里补同名头文件、在 `stubs.c` 补实现。

---

## 常见问题

| 现象 | 原因 / 解决 |
|---|---|
| `找不到可用的 C 编译器` | 先跑 `.\sim\setup_toolchain.ps1`；或装 MSYS2 后 `pacman -S mingw-w64-x86_64-gcc` |
| `找不到 LVGL` | 先在工程根目录 `.\tools\idf.ps1 build`，把 `managed_components` 拉下来 |
| 窗口一闪就没了 | 在终端里运行 `obd_sim.exe` 看日志；加 `SIM_LOG_LEVEL=4` 看详细日志 |
| 中文显示成方块 | 跑 `python tools\verify_cjk_font.py` 校验字库，缺字就重新生成 |
| 编译报 `lv_conf.h` 相关错误 | `python sim\make_lv_conf.py` 重新生成 |
| 下载工具链卡住 | 换镜像：`.\sim\setup_toolchain.ps1 -Mirror "https://gh-proxy.com/"` |
