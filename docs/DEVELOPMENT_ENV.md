# 开发环境搭建与代码同步（Windows 10 / 11）

面向"没写过嵌入式、只有一台 Windows 电脑"的同事：照着从头做一遍，插上板子就能编译、烧录。
本机实测环境：ESP-IDF **v5.5.3** + Python 3.11 + Windows 10/11。

---

## 0. 结论先行（要装什么）

| 装什么 | 必要性 | 说明 |
|---|---|---|
| **ESP-IDF v5.5.3** | 必须 | 用官方 Windows 安装器，一次装齐编译器/CMake/Ninja/Python，无需单独装 Python |
| **Git**（或 GitHub Desktop） | 必须 | 用来同步代码。GitHub Desktop 自带 Git，有图形界面，推荐给不熟命令行的人 |
| **USB 串口驱动** | 视主板而定 | ESP32-S3 用 USB-Serial/JTAG，Win10 通常免驱；若设备管理器有黄色感叹号再装 CH343/CP210x 驱动 |
| **Node.js** | 可选 | 只有需要**重新生成中文字体**时才用；仓库里已提交生成好的字体文件，日常编译不需要 |

> 版本必须对上：本工程用 ESP-IDF **v5.5.3** 验证。其他版本大概率能编，但 `sdkconfig` 选项、组件版本可能对不上，排查起来很费时间。

---

## 1. 安装 ESP-IDF v5.5.3

1. 打开 <https://dl.espressif.com/dl/esp-idf/> ，下载 **Windows Installer（离线和在线都行）**，
   版本选 **v5.5.3**。
2. 安装路径保持默认 `C:\Espressif`（脚本会按这个路径自动找环境；改到别处也能用，见第 6 节）。
3. 安装完成后，开始菜单里会出现 **"ESP-IDF 5.5 PowerShell"**。点开它，输入 `idf.py --version`，
   能看到 `ESP-IDF v5.5.3` 就说明装好了。

> 安装器会写一个 `C:\Espressif\tools\Microsoft.v5.5.3.PowerShell_profile.ps1`。
> 本工程的 `tools/idf.ps1` 就是靠自动加载它来免去"每开一个终端都要手动配环境"的麻烦。

---

## 2. 安装 Git

二选一：

- **命令行版**：<https://git-scm.com/download/win>，一路默认即可。
- **图形界面版（推荐小白）**：<https://desktop.github.com/>，装好后登录 GitHub 账号。

---

## 3. 拿到代码

```powershell
cd D:\WorkSpace\OBD_Project
git clone <仓库地址> obd_brz_gauge
cd obd_brz_gauge
```

用 GitHub Desktop 的话：菜单 `File → Clone repository`，选仓库、选本地目录，点 Clone。

---

## 4. 编译

在工程根目录（有 `CMakeLists.txt` 的那层）执行：

```powershell
.\tools\idf.ps1 build
```

第一次编译会**联网**下载 `managed_components` 里的组件（LVGL、esp_lcd_touch 等），大概几分钟。
编译成功会看到类似：

```
obd_brz_gauge.bin binary size 0x245560 bytes. Smallest app partition is 0x300000 bytes. 0xbaaa0 bytes (24%) free.
Project build complete.
```

> `.\tools\idf.ps1` 是个包装脚本：自动加载 ESP-IDF 环境，然后把参数原样交给 `idf.py`。
> 所以 `.\tools\idf.ps1 menuconfig`、`.\tools\idf.ps1 fullclean` 这些也都能用。

---

## 5. 烧录

1. 用**能传数据的 USB 线**（不是纯充电线）把板子接到电脑。
2. 执行：

```powershell
.\tools\idf.ps1 flash
```

脚本会自动挑串口：只有一个 COM 口就直接用；有多个会列出来让你用 `-p COM5` 指定。
烧完按一下板子的复位键（或断电重上电）即可。

要看串口日志：

```powershell
.\tools\idf.ps1 monitor
```

退出监视器按 `Ctrl + ]`。

**常见坑**：`monitor` 开着的时候再 `flash` 会报串口被占用。先退出 monitor 再烧。

---

## 6. 如果 ESP-IDF 装在别处

`tools/idf.ps1` 会依次尝试：

1. `C:\Espressif\tools\Microsoft.v*.PowerShell_profile.ps1`
2. `%USERPROFILE%\esp\esp-idf\export.ps1`、`%USERPROFILE%\esp\esp-idf\v5.5.3\esp-idf\export.ps1`
3. `$env:IDF_PATH\export.ps1`

都不匹配时，手动设一下环境变量再跑脚本即可：

```powershell
$env:IDF_PATH = "D:\esp\v5.5.3\esp-idf\v5.5.3\esp-idf"
.\tools\idf.ps1 build
```

---

## 7. 代码同步（两个人协作）

### 7.1 为什么用 Git

- 只传"源码"而不是"整个文件夹"：本工程的 `build/`（250MB+）、`managed_components/`（96MB）
  都是**可再生成**的，已经在 `.gitignore` 里排除，仓库本体只有几十 MB。
- 每次改动有记录、能回退，谁改坏了能查出来。
- 你改完推上去，他 `Pull` 一下就同步；他改了推上来，你也能拉。

### 7.2 目录里什么进了仓库、什么没进

| 目录/文件 | 进仓库 | 原因 |
|---|---|---|
| `main/`、`themes/`、`tools/`、`docs/`、`bootmedia/` | ✅ | 源码与资源 |
| `partitions.csv`、`CMakeLists.txt`、`dependencies.lock`、`main/idf_component.yml` | ✅ | 决定"编出什么"，必须锁版本 |
| `sdkconfig.defaults` | ✅ | 就是工程配置的真身 |
| `sdkconfig` | ❌ | 由 defaults 生成，机器相关 |
| `build/`、`managed_components/` | ❌ | 可再生成（首次编译自动下载） |
| `node_modules/` | ❌ | 只有重新生成字体时才需要 |
| `model/`（STL 模型 28MB）、`firmware/`（发布包 12MB） | ❌ | 与编译无关的大文件 |

> 注意：`main/export_path/fonts/ui_font_CJK_*.c` 是**生成的字体**，但它进了仓库——
> 这样同事不需要装 Node 也能编译中文界面。改了中文文案才需要重新生成，见第 8 节。

### 7.3 日常操作（命令行版）

```powershell
# 每次开工前：先拉别人的改动
git pull

# 改完代码：提交 + 推送
git add -A
git commit -m "描述这次改了什么"
git push
```

### 7.4 日常操作（GitHub Desktop，推荐给小白）

- **拉取**：右上角 `Fetch origin` → 有更新时变成 `Pull origin`，点一下。
- **提交**：左侧会列出改动的文件 → 左下角填一句"这次改了什么" → 点 `Commit to main` → 再点 `Push origin`。

### 7.5 协作规矩（很重要，能省掉大量麻烦）

1. **开工前先 Pull，收工后立刻 Push**。两边各改几天再合并，冲突会很难处理。
2. **别两个人同时改同一个文件**。按页面/功能分工（例如一人改 UI 文案、一人改 OBD 解析）。
3. **不要提交 `sdkconfig`**。要改配置就改 `sdkconfig.defaults` 再提交，否则你本地的
   `menuconfig` 结果会把别人的配置覆盖掉。
4. 提交信息写"为什么改"，不只写"改了什么"。
5. 这个工程是 **GPL-3.0**（见 `LICENSE`）。私下共享没问题；一旦要**公开发布固件/产品**，
   必须一并提供源码。商业上要考虑这一点。

---

## 8. 什么时候需要 Node.js（重新生成中文字体）

只有**新增/修改中文文案**时才需要，因为字库是按"源码里实际用到的汉字"生成的子集：

```powershell
npm install --no-save lv_font_conv@1.5.3     # 只需一次
python tools\gen_cjk_font.py                 # 扫描源码 -> 生成 16/20/24px 字库
python tools\verify_cjk_font.py              # 逐字校验，防止设备上出现方块
```

只想看看某个字体渲染出来什么效果（不用板子）：

```powershell
pip install pillow
python tools\preview_cjk_fonts.py            # 输出 tools/_fonttest/preview.png 对比图
```

---

## 9. 常见问题

| 现象 | 原因 / 解决 |
|---|---|
| `idf.py : 无法将"idf.py"识别为...` | 没用包装脚本。请用 `.\tools\idf.ps1 ...`，或先手动加载 ESP-IDF 的 PowerShell 环境 |
| `无法加载文件 ...idf.ps1，因为在此系统上禁止运行脚本` | 执行一次 `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned`，然后重试 |
| 编译报 `managed_components` 下载失败 | 首次编译需要联网；国内网络不稳可重试，或配置 IDF 组件镜像 |
| 烧录报串口被占用 | 关掉正在运行的 `monitor`（`Ctrl + ]`） |
| 烧完屏幕黑/花屏 | 硬件配置不对。用 `tools\set_hw_version.ps1` 选：`1.85`（默认）/ `1.85C`（触摸与 TCA9554 共用 GPIO10/11）/ `V2` / `V3`。详见 [`docs/BEGINNER_GUIDE.md`](BEGINNER_GUIDE.md) 附录 F |
| 界面文字变成方块 | 中文字库缺字。跑 `python tools\verify_cjk_font.py`，然后按第 8 节重新生成 |

---
## 10. 在电脑上预览界面（已搭建：PC 模拟器）

不需要开发板，直接在 Windows 上跑**同一套界面代码**，鼠标当触摸，改完几秒就能看到效果。

### 10.1 一次性准备

```powershell
.\sim\setup_toolchain.ps1     # 下载便携 MinGW-w64 GCC（约 264MB，免安装、不需要管理员权限）
```

> 为什么需要它：ESP-IDF 自带的是**交叉编译器**（生成 ESP32-S3 机器码），
> 不能编出 Windows 上能直接运行的程序。模拟器需要一套本机编译器。

> 国内直连 GitHub Release 常年 0 吞吐，脚本默认走 `ghfast.top` 镜像；
> 若失败可换 `-Mirror "https://gh-proxy.com/"`，或直接装 MSYS2 后
> `pacman -S mingw-w64-x86_64-gcc`（脚本会自动探测 `C:\msys64`）。

### 10.2 编译并运行

```powershell
.\sim\build.ps1 -Run
```

常用参数：

```powershell
.\sim\build.ps1 -Run -Page settings -Lang zh     # 直接打开设置页（中文）
.\sim\build.ps1 -Run -Page temp -Scale 3         # 放大 3 倍
.\sim\build.ps1 -Watch -Page temp -Lang zh       # 改完保存自动重建+重启
```

| 按键 | 作用 |
|---|---|
| `←` / `→` | 上一页 / 下一页 |
| `L` | 中/英文切换（重建页面，立刻看到中文渲染） |
| `R` | 重建当前页 |
| `ESC` / `Q` | 退出 |

### 10.3 截图模式（不开窗口）

```powershell
.\sim\build\obd_sim.exe --page info --lang zh --screenshot shot.bmp
```

输出 360×360，与板上分辨率一致。改完界面用它快速留档/对比很省事。

### 10.4 它到底编译了什么

| 部分 | 状态 |
|---|---|
| `main/export_path/screens/*.c`、字体、图片、`ui_helpers` / `ui_theme` / `ui_disp_item` / `ui_i18n` | **真实代码，一行未改** |
| LVGL 本体 | **真实**，用的是 `managed_components` 里那份 8.4.0，与板上同版本 |
| `nvs_storage` / BLE / ESP-NOW / OTA / FreeRTOS | 打桩（`sim/stubs/`） |
| `ui.c` / `ui_ext.c` | 不编译（依赖 BLE/ESP-NOW/OTA/开机动画），被页面调到的入口在 `stubs.c` 补空实现 |

颜色也是可信的：`sim/lv_conf.h` 里 `LV_COLOR_DEPTH 16`，与板上 `CONFIG_LV_COLOR_DEPTH=16` 一致。

细节与局限见 [`sim/README.md`](../sim/README.md)。

### 10.5 其它更轻的办法

- 只验字体的观感：`tools/preview_cjk_fonts.py`（PIL，连编译器都不需要）。
- 只验字库有没有缺字：`python tools/verify_cjk_font.py`。
- SquareLine Studio 自带预览，但只对**它自己生成的页面**有效；本工程大部分页面是手写的。

---

## 11. 在 IDE 里开发（VS Code / Visual Studio）

**推荐 VS Code**：它自带 Git 集成、能装官方 ESP-IDF 扩展、并且支持直接在界面里登录 GitHub，
不需要把账号密码交给任何人。

### 11.1 一次性配置

1. 装 VS Code：<https://code.visualstudio.com/>
2. 装 **ESP-IDF 扩展**（Espressif 官方，扩展 ID `espressif.esp-idf-extension`）：
   - 打开 VS Code → 扩展面板搜 `ESP-IDF` → 安装；
   - 按 `F1` 输入 `ESP-IDF: Configure ESP-IDF extension`，选择 `EXPRESS`，
     版本选 **v5.5.3**，安装路径保持 `C:\Espressif`。
   - 配置好后就能用状态栏按钮完成 **Build / Flash / Monitor**，不需要敲命令。
3. 用 VS Code 打开工程根目录（有 `CMakeLists.txt` 那一层）。

> 也可以用工程自带的 `tools/idf.ps1 build|flash|monitor`，在终端里一条命令搞定。

### 11.2 把代码传到自己的 GitHub（不需要把密码给任何人）

VS Code 内置 Git，**认证走 GitHub 的 OAuth 浏览器授权**，凭证由 VS Code 自己保管：

1. 左侧 **源代码管理**（`Ctrl+Shift+G`）→ 点 **初始化仓库**；
2. 提交一次（填一句说明 → `Ctrl+Enter`）；
3. 点 **发布分支 / Publish to GitHub** → VS Code 会弹出浏览器让你登录并授权 →
   选 **私有仓库** → 自动创建并推送。

之后每次改完：`源代码管理` 面板 → 写提交信息 → 勾选要提交的文件 → 提交 → 点 **同步更改**。
全程不需要在命令行里输密码，也不需要把账号密码告诉任何人。

> 命令行等价操作（如果更喜欢终端）：
> ```powershell
> git init
> git add -A
> git commit -m "initial import"
> git remote add origin <仓库地址>
> git push -u origin main
> ```
> 即使是命令行，认证也走 Windows 凭据管理器 / GitHub CLI，同样是浏览器授权，不经过我。

### 11.3 Visual Studio（完整的 IDE）能用吗

能打开、能编辑，但**不适合**这个工程：ESP-IDF 官方只维护 VS Code 与 Eclipse 的集成，
完整的 Visual Studio 没有对应的构建/烧录支持，得自己拼 CMake 工具链，性价比很低。
所以：**VS Code 用来写代码+编译+烧录+推 Git，模拟器用来预览界面**，这套组合最省事。
