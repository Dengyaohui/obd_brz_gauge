# 快速部署指南：把固件跑起来

> **这份文档有两种读者，请各看各的。**
>
> - **你是人（第一次接触嵌入式）** → 只看 [第一部分](#第一部分给人看怎么用这份文档)。你只需要做 3 件事，其余交给 AI。
> - **你是 AI 助手** → 从 [第二部分](#第二部分给-ai任务定义) 开始，那里是完整可执行的部署流程。

---

# 第一部分：给人看（怎么用这份文档）

## 你要做 3 件事，剩下全交给 AI

| 步骤 | 你要做什么 | 大概耗时 |
|---|---|---|
| 1 | 接受 GitHub 仓库邀请 | 1 分钟 |
| 2 | 安装 Node.js + DeepSeek Harness（这一步 AI 帮不了你，因为 AI 还没装好） | 15 分钟 |
| 3 | 把这份文档交给 AI，说一句"按这个文档帮我做完" | 然后就是等 |

> 如果你更愿意自己动手装、不想让 AI 代劳：`docs/BEGINNER_GUIDE.md` 里是完整的
> 图形界面安装步骤（装 ESP-IDF 安装器、一步步点），和本文档做的事是一样的。

## 第 1 步：接受 GitHub 邀请

仓库主人会给你发一封 GitHub 邀请邮件。

1. 打开邮件 → 点 **View invitation**
2. 在打开的网页里点 **Accept invitation**

> 没收到邮件？浏览器直接打开：
> `https://github.com/Dengyaohui/obd_brz_gauge/invitations`
> 点 **Accept invitation** 即可。

**如果还没有 GitHub 账号**：先去 <https://github.com/signup> 用**同一个邮箱**注册，注册完再回来点接受。用别的邮箱注册会收不到邀请。

✅ **成功标志**：打开 `https://github.com/Dengyaohui/obd_brz_gauge` 能看到代码文件，而不是 404。

## 第 2 步：安装 Node.js 和 DeepSeek Harness

> 为什么这一步要你自己做：AI 助手本身是靠 Node.js 运行的，它没法给自己装运行环境。

**2.1 装 Node.js**

1. 浏览器打开 <https://nodejs.org/>
2. 下载 **LTS** 版本（左边那个绿色按钮）
3. 双击安装，一路 **Next / 我接受 / Install**，不需要改任何选项

验证：按 `Win + R`，输入 `powershell` 回车，在蓝窗口里输入：

```powershell
node --version
```

看到 `v20.x` 或 `v22.x` 之类的版本号就是成功。

**2.2 安装 DeepSeek Harness**

在同一个 PowerShell 窗口里：

```powershell
npx @deepseek-ai/dsh@latest web
```

第一次运行会提示下载（输 `y` 回车确认），完成后会给出一个本地网址，通常是：

```
http://127.0.0.1:3080
```

用浏览器打开这个网址，就是 AI 助手界面。

> 如果 `npx` 命令提示找不到包，或版本要求不同，请向仓库主人确认最新的安装命令。

## 第 3 步：把这份文档交给 AI

1. 把这份 `.md` 文件保存到一个空文件夹，例如 `D:\obd_setup\`
2. **在 DSH 里把工作目录设为 `D:\obd_setup`**（启动 DSH 时选择该目录，或在界面里切换工作区）
3. 在对话框里发送：

```
请阅读 D:\obd_setup\AI_SETUP_GUIDE.md，按里面的步骤帮我把固件部署到我的开发板上。
过程中需要我做什么（比如插板子、点确认），请直接告诉我。
```

## 接下来会发生什么（让你心里有数）

| 阶段 | AI 在干什么 | 你要配合什么 | 耗时 |
|---|---|---|---|
| 装 Git / Python | 用 winget 装两个小软件 | 中途可能弹 UAC 窗口，点"是" | 5~10 分钟 |
| 装 ESP-IDF | 下载约 2~3GB 的开发工具链 | 只需要等，不要关窗口 | 20~40 分钟 |
| 编译固件 | 下载依赖组件后编译 | 只需要等 | 5~15 分钟 |
| 烧录 | 通过 USB 把固件写进板子 | **插上开发板**（用能传数据的 USB 线） | 1~2 分钟 |
| 自检 | 让你确认屏幕和触摸 | 看一眼板子，告诉 AI 正不正常 | 1 分钟 |

**全程不需要你输入任何密码**（GitHub 登录会弹浏览器让你授权）。如果 AI 向你要账号密码，**不要给**。

## 遇到问题怎么办

直接把报错**复制粘贴**给 AI，或者说"上一步失败了，报错是……"。文档里已经写了各类故障的处理办法，AI 会自己去查。

---

# 第二部分：给 AI（任务定义）

## 任务

在一台**全新的 Windows 10/11 电脑**上，把 BLE-OBD 仪表固件编译并烧录到用户的开发板，最终在板子屏幕上看到仪表界面。

用户是**非开发者**，只负责：插板子、点确认、看屏幕。**所有技术步骤由你完成。**

## 成功标准（全部满足才算完成）

1. `git`、`python`（3.11）、ESP-IDF **v5.5.3** 均已安装并可验证
2. 工程已克隆到本地，`git log -1` 能显示提交
3. `tools\idf.ps1 build` 成功，输出 `Project build complete.`
4. 固件成功烧录，输出含 `Hash of data verified.` 与 `Done`
5. **用户确认**：板子屏幕亮起并显示仪表界面、触摸可滑动
6. 你向用户报告了 build tag 与后续更新方式

## 环境事实（固定参数，不要自行更改）

| 项 | 值 |
|---|---|
| 仓库地址 | `https://github.com/Dengyaohui/obd_brz_gauge.git`（**私有仓库**，用户必须已接受邀请） |
| 固件工程 | BLE OBD 仪表，ESP-IDF 工程 |
| **ESP-IDF 版本** | **v5.5.3**（不要用其它版本，配置和组件已按此版本调好） |
| 目标芯片 | ESP32-S3（16MB Flash / 8MB PSRAM） |
| 开发板 | Waveshare ESP32-S3-Touch-LCD-1.85（360×360 圆屏，ST77916 + CST816 触摸） |
| 建议工程路径 | `%USERPROFILE%\obd_brz_gauge` |
| 建议 ESP-IDF 路径 | `%USERPROFILE%\esp\esp-idf`（`tools\idf.ps1` 会自动识别这个位置） |

### ⚠️ 硬件版本：按型号选，再用"屏幕/触摸"现象验证

工程支持这几种硬件组合，**触摸引脚和 LCD 初始化序列不同**：

| 设置的名称 | 对应板子 | 触摸引脚 | LCD 初始化 |
|---|---|---|---|
| `1.85` | Waveshare ESP32-S3-Touch-LCD-**1.85 / Rev2.0**（Kconfig 默认） | SDA=GPIO1、SCL=GPIO3（**独立总线**）；复位经 TCA9554 的 EXIO1 | ST77916 v2 序列 |
| `1.85C` | Waveshare ESP32-S3-Touch-LCD-**1.85C** | SDA=**GPIO11**、SCL=**GPIO10**（**与 TCA9554 共用系统总线**）；INT=GPIO4；复位仍走 EXIO1 | 同 `1.85`（引脚相同） |
| `V2` | 新款板 A | SDA=GPIO7、SCL=GPIO8、RST=GPIO40、INT=GPIO41（直连 GPIO）；无 TCA9554/ADS1115 | ST77916 v1 序列 |
| `V3` | 新款板 B | 同 V2 | ST77916 v2 序列 |

> **1.85C 不是"第四种硬件版本"**：它的 LCD 引脚和 1.85 完全一样，区别只在**触摸挂在 GPIO10/11 系统总线上（和 TCA9554 共用）**。
> 所以 1.85C = `V1` 的 LCD 配置 + `CONFIG_OBD_TOUCH_SHARED_I2C_BUS=y`，脚本 `1.85C` 档位就是这两个开关的组合。

**切换命令（推荐用脚本）**

```powershell
Push-Location $proj
.\tools\set_hw_version.ps1 1.85C      # 或： 1.85 / V2 / V3
.\tools\idf.ps1 build                 # 改过硬件配置必须重新编译
.\tools\idf.ps1 -p COMx flash
Pop-Location
```

脚本会把选择写进 `sdkconfig.defaults.local`（**本地文件、不进仓库**）。
以后 `sdkconfig` 被重建、或用户跑"一键更新"拉了新代码，**这个选择都不会丢**。

> 备选：`.\tools\idf.ps1 menuconfig` → `OBD DSP Configuration` 里勾选
> `OBD display hardware version` 与 `Touch panel shares the system I2C bus`。
> 但 menuconfig 的选择只存在 `sdkconfig`，重建会退回默认，所以**优先用脚本**。

**怎么判断该用哪个（用现象反推，别只看丝印）**

| 现象 | 说明 | 处理 |
|---|---|---|
| 屏幕正常 + 触摸正常 | 配置正确 | 不要动 |
| **屏幕正常、触摸完全没反应** | 几乎一定是 **1.85C 用了 1.85 配置**（触摸在 GPIO10/11 而不是 1/3） | 换 `1.85C` |
| 屏幕花屏 / 全黑 | LCD 初始化序列不对 | 试 `V2` / `V3` |
| 触摸错位 / 乱跳 | 引脚勉强对但 INT 或总线不对 | 换档并报告 |

**不要做**：不要因为板子印着 "1.85" 就断定不用试 `1.85C`（1.85C 的丝印也含 "1.85"）；也不要跳过实测。

---

## 执行流程（按阶段推进，每阶段先检查是否已完成）

> **原则**：每个阶段都要**先检查、后执行**。用户可能重复运行本文档，也可能是中途失败后重试。
> 不要因为"看起来没装"就重复安装，也不要重复克隆已经存在的仓库。

### P0 · 前置检查

依次确认：

```powershell
# 1. Windows 版本与 64 位
[System.Environment]::Is64BitOperatingSystem      # 必须 True
[System.Environment]::OSVersion.Version            # 需 >= 10.0.19044

# 2. 磁盘空间（需要至少 15GB 可用）
Get-PSDrive C | Select-Object Used,Free

# 3. 仓库可访问（可选检查，见下方说明）
#    必须加 GIT_TERMINAL_PROMPT=0：私有仓库没有权限时，git 会阻塞等待输入账号密码，
#    在自动化环境里就是"命令永远不返回"。
$env:GIT_TERMINAL_PROMPT = '0'
git -c credential.interactive=never ls-remote https://github.com/Dengyaohui/obd_brz_gauge.git 2>&1 |
    Select-Object -First 2
```

**判断**：

- 第 3 步**失败不要停**。它失败有三种可能：用户还没接受邀请 / 本机还没登录 GitHub / 网络问题。
  而**私有仓库的权限真正是在 P4 克隆时才验证的**（那时会弹浏览器让用户登录）。
  正确做法是：记下这个结果，继续往下走，到 P4 如果克隆失败再回头处理，并明确告诉用户
  "可能是邀请还没接受，请确认邮件里的 Accept invitation 点过了"。
- **不要向用户索要账号密码**，也不要让他在聊天里粘贴 token。
- 磁盘不足 15GB → 停止，告知用户需要清理空间。
- 系统不是 64 位 → 停止，说明不支持。

同时确认**用户手上有开发板和 USB 数据线**。如果是纯充电线，后面会卡在"找不到串口"。

---

### P1 · 安装 Git

```powershell
# 先检查
$git = Get-Command git -ErrorAction SilentlyContinue
if (-not $git) {
    winget install --id Git.Git -e --accept-package-agreements --accept-source-agreements
    # 重要：winget 装完后当前会话的 PATH 不会自动更新，需要刷新
    $env:PATH = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' +
                [Environment]::GetEnvironmentVariable('Path','User')
}
git --version
```

**成功标志**：输出 `git version 2.x`。

**失败分支**：
- `winget` 不可用 → 让用户手动安装 <https://git-scm.com/download/win>（一路默认），安装后刷新 PATH 重试。

---

### P2 · 安装 Python 3.11

ESP-IDF 的安装脚本需要 Python 3.9+，这里统一用 **3.11**。

```powershell
$py = Get-Command python -ErrorAction SilentlyContinue
if (-not $py) {
    winget install --id Python.Python.3.11 -e --accept-package-agreements --accept-source-agreements
    $env:PATH = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' +
                [Environment]::GetEnvironmentVariable('Path','User')
}
python --version      # 期望 3.11.x
```

**失败分支**：
- 已装 Python 但版本是 3.13+ 且 ESP-IDF 安装报错 → 安装 3.11 并用它的完整路径调用。
- 装了多个 Python 导致混乱 → 用 `py -3.11 --version` 确认，并优先用 `py -3.11`。

---

### P3 · 安装 ESP-IDF v5.5.3

**这是最慢的一步（约 2~3GB 下载，20~40 分钟）。开始前先告诉用户"接下来要下载很久，请不要关窗口"。**

#### 首选方案：脚本化安装（无需人工点 GUI）

```powershell
# 1) 克隆 esp-idf（--depth 1 减少下载量；v5.5.3 是必须的版本）
$idfRoot = Join-Path $env:USERPROFILE 'esp\esp-idf'
if (-not (Test-Path $idfRoot)) {
    New-Item -ItemType Directory -Force -Path (Split-Path $idfRoot) | Out-Null
    git clone -b v5.5.3 --depth 1 --recursive https://github.com/espressif/esp-idf.git $idfRoot
}

# 2) 安装工具链（只装 esp32s3，不要全装，能省一半时间）
Push-Location $idfRoot
.\install.ps1 esp32s3
Pop-Location
```

> **如果下载很慢或频繁超时**，可以尝试在运行 `install.ps1` 之前设置国内镜像域名：
> ```powershell
> $env:IDF_GITHUB_ASSETS = "dl.espressif.cn"
> ```
> 该变量是否生效取决于 ESP-IDF 版本；若设置后仍然极慢，转用下面的**备选方案**，并如实告诉用户"需要手动点几下安装向导"。

#### 备选方案：官方图形安装器（网络不通时用）

1. 让用户打开 <https://dl.espressif.com/dl/esp-idf/>
2. 下载 **ESP-IDF Windows Installer（离线版）**，版本选 **v5.5.3**
3. 安装路径保持默认 `C:\Espressif`
4. 组件全默认
5. 装完后你通过下面的方式验证（`tools\idf.ps1` 会自动找 `C:\Espressif` 下的 profile）

#### 验证

```powershell
# 方式一：用工程自带的包装脚本（推荐，它会自己找环境）
# 但此时工程还没克隆，所以先用 export.ps1 直接验证：
& "$env:USERPROFILE\esp\esp-idf\export.ps1"
idf.py --version
```

**成功标志**：输出 `ESP-IDF v5.5.3`。

**失败分支**：
- 提示找不到 venv / `Activation script failed` → `install.ps1` 没跑完，重跑它。
- `idf.py` 不是命令 → 没有执行 `export.ps1`，或 Python 路径有问题。
- 报某个工具下载失败 → 重跑 `install.ps1`（它会跳过已完成的），必要时换镜像或改用图形安装器。

---

### P4 · 克隆工程

```powershell
$proj = Join-Path $env:USERPROFILE 'obd_brz_gauge'
if (-not (Test-Path (Join-Path $proj '.git'))) {
    git clone https://github.com/Dengyaohui/obd_brz_gauge.git $proj
}
Push-Location $proj
git log -1 --oneline
Pop-Location
```

**成功标志**：能打印一条提交记录；目录里有 `CMakeLists.txt`、`partitions.csv`、`main\`、`tools\`。

> 私有仓库首次 `git clone` 会弹出 Git Credential Manager 窗口，让用户在浏览器里登录 GitHub。
> **绝对不要让用户在聊天里发送账号或密码。**

---

### P5 · 编译

```powershell
Push-Location $proj
.\tools\idf.ps1 build
Pop-Location
```

`tools\idf.ps1` 会自动加载 ESP-IDF 环境（会依次查找 `C:\Espressif\tools\Microsoft.v*.PowerShell_profile.ps1`、
`%USERPROFILE%\esp\esp-idf\export.ps1`、`$env:IDF_PATH\export.ps1`）。

**成功标志**（关键行）：

```
obd_brz_gauge.bin binary size 0x245560 bytes. Smallest app partition is 0x300000 bytes. ...
Project build complete.
```

固件大小约 **2.2~2.3 MB**、占用应用分区 **约 24%**。**不要**要求精确数值——代码更新后大小会变，只要出现 `Project build complete.` 且没有超出分区即可。

**失败分支**：

| 现象 | 处理 |
|---|---|
| 卡在下载 `managed_components` | 网络问题。重试一次；仍失败则让用户联系仓库主人，把该目录打包发来 |
| `无法加载文件 ...idf.ps1，因为在此系统上禁止运行脚本` | 执行 `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned` 后重试 |
| `找不到 ESP-IDF 环境` | 回到 P3 验证，或设置 `$env:IDF_PATH` 后重试 |
| 编译报某个头文件缺失 | 通常是 `managed_components` 没下全，删掉该目录后重新 build |

> 注：脚本报错信息里可能提到 `docs/DEVELOPMENT_ENV.md`——那是同一件事的另一份更详细的
> 文档（面向会自己动手的人）。你不需要额外去读它，按本文档的失败分支处理即可。

---

### P6 · 烧录

#### 6.0 先确认板子型号，设置硬件版本（**不要跳过**）

编译产物里写死了触摸引脚和 LCD 初始化序列，选错就会花屏或没触摸。
这块板子有两个常见型号，**触摸接法不同**：

**不需要问型号，也不需要用户做任何选择。** 固件在开机时自动探测触摸接在哪条 I2C 总线上
（1.85 走 GPIO1/3；1.85C 走 GPIO10/11，与 TCA9554 共用），LCD 部分两者完全相同。
直接编译烧录即可，串口日志会打印识别结果：

```
TOUCH: auto-detect: Waveshare 1.85 ...              ← 1.85 板
TOUCH: auto-detect: ESP32-S3-Touch-LCD-1.85C ...    ← 1.85C 板
```

**只有以下情况才需要手动干预**：

| 现象 | 处理 |
|---|---|
| 屏幕正常 + 触摸正常 | 完成，什么都不用做 |
| **屏幕正常、触摸完全没反应** | 先重烧一次；仍不行执行 `.\tools\set_hw_version.ps1 1.85C` 强制 1.85C 接线 |
| 屏幕花屏 / 全黑 | 不是 1.85/1.85C 这一系，试 `V2` / `V3`（引脚与 LCD 序列都不同，无法自动识别） |

```powershell
Push-Location $proj
.\tools\set_hw_version.ps1 1.85C     # 或 1.85 / V2 / V3
.\tools\idf.ps1 build                # 改过硬件配置必须重新编译
Pop-Location
```

> 这个脚本把选择写进 `sdkconfig.defaults.local`（本地文件、不进仓库），
> 所以以后 `sdkconfig` 重建或拉新代码都不会丢。

#### 6.1 找到串口

```powershell
[System.IO.Ports.SerialPort]::GetPortNames()
```

- **只有 1 个** → 直接用。
- **有多个** → 结合 `Get-CimInstance Win32_SerialPort | Select DeviceID,Name,Description` 判断，或问用户"哪个是你刚从板子上看到的"。**不要猜**。
- **一个都没有** → 见下表。

| 现象 | 处理（按顺序试） |
|---|---|
| 设备管理器"端口"里没有设备 | 换 USB 线（必须是数据线）；换机身上的 USB 口；不要用扩展坞 |
| 有黄色感叹号 | 缺驱动。ESP32-S3 通常免驱；若是 CH343/CP210x 芯片，让用户装对应驱动（沁恒 / 芯科官网） |
| 有串口但烧录连不上 | 让用户按住板子 **BOOT** 键，点一下 **RST**，松开 BOOT，制造下载模式后重试 |

#### 6.2 烧录

```powershell
Push-Location $proj
.\tools\idf.ps1 -p COM3 flash      # 把 COM3 换成实际串口
Pop-Location
```

（或有多个串口时也可用 `.\tools\idf.ps1 flash` 让它自动挑——仅当只有一个串口时才会自动选。）

**成功标志**：

```
Hash of data verified.
...
Hard resetting via RTS pin...
Done
```

烧录完成后板子会自动重启。

**失败分支**：

| 报错 | 处理 |
|---|---|
| `Serial port COMx is busy` / 串口被占用 | 关掉正在运行的 monitor（`Ctrl+]`），或结束占用进程后重试 |
| `Failed to connect to ESP32-S3` | 让用户进 BOOT/RST 下载模式（见上） |
| `Timed out waiting for packet header` | 同上；或换 USB 口/线 |

---

### P7 · 验证（必须让用户确认）

烧录后**不要自己宣布成功**，问用户：

1. 屏幕亮了吗？有没有仪表界面（圆屏 + 白色圆环 + 数字）？
2. 用手指滑动，能切换页面吗？
3. 屏幕上有没有红色小字 `NO SIGNAL`？（**这是正常的**——没连 OBD 适配器时就会显示）

如果屏幕黑/花屏 → 换 `V2` / `V3` 重试：`.\tools\set_hw_version.ps1 V2`。
如果屏幕正常但触摸没反应 → **几乎一定是 1.85C 用了 1.85 配置**，跑 `.\tools\set_hw_version.ps1 1.85C` 重新编译烧录。

同时你可以在串口日志里核对（可选，最好在用户看屏幕时并行做）：

```powershell
Push-Location $proj
.\tools\idf.ps1 -p COM3 monitor      # 让用户看完后按 Ctrl+] 退出
Pop-Location
```

正常启动日志里应包含：

```
i18n: language = ...
TOUCH: Touch init SUCCESS
```

**若出现 `TOUCH: ... I2C read failed` 或触摸无反应** → 触摸总线选错了：1.85C 板子要跑 `.\tools\set_hw_version.ps1 1.85C`（开启 `OBD_TOUCH_SHARED_I2C_BUS`）。切换后仍失败再如实报告。

---

## 第三部分：给 AI 的安全边界

**允许做**：
- 用 `winget` 安装：Git、Python 3.11、（用户同意时）Node.js
- 在 `%USERPROFILE%\esp`、`%USERPROFILE%\obd_brz_gauge` 下创建/修改文件
- 运行 `tools\idf.ps1`、`tools\sync_and_flash.ps1`
- 用 `Set-ExecutionPolicy -Scope CurrentUser` 放开脚本执行（这是运行本工程脚本的前提）

**禁止做**：
- ❌ 不要向用户索取任何账号、密码、token
- ❌ 不要删除或修改用户其它目录/项目
- ❌ 不要为了"修好"而关闭杀毒软件、防火墙或系统安全功能
- ❌ 不要 `git push`、不要改仓库内容（用户是只读协作者）
- ❌ 不要安装与任务无关的大型软件
- ❌ 每次删除/移动文件前，先打印并确认**绝对路径**确实是目标路径

**遇到不确定就停下来问用户**，尤其是：
- 硬件配置试过 1.85 / 1.85C / V2 / V3 仍然花屏或无触摸
- 有多个串口
- 要下载超过 2GB 的东西（先告知耗时）
- 需要用户做物理操作（插板子、按 BOOT/RST）

---

## 第四部分：完成回执（你必须报告）

部署成功后，用中文向用户报告：

```
✅ 部署完成

环境
  Git      : <版本>
  Python   : <版本>
  ESP-IDF  : v5.5.3（路径）
工程
  位置     : <工程路径>
  提交     : <git log -1 的内容>
固件
  大小     : <约 2.2 MB>
  build tag: <分支-提交数-短哈希>
烧录
  串口     : COM<x>
  结果     : 成功（Hash verified）
设备自检
  屏幕     : <用户确认>
  触摸     : <用户确认>
以后怎么更新
  插上板子 → 双击 tools\一键更新并烧录.cmd
  会自动拉取最新代码、编译、烧录（约 30 秒~2 分钟）
常见问题
  屏幕显示 NO SIGNAL 是正常的（没连 OBD 适配器）
  切中文：设置页 → 语言 → CN（会自动重启）
```

另外提醒用户：
- 板子要放在车内使用的话，需要一个 BLE ELM327 OBD 适配器；
- 手机上开蓝牙会导致适配器不再广播，连不上时先关手机蓝牙。

---

## 附录：常用命令速查（给 AI 和进阶用户）

```powershell
# 编译
.\tools\idf.ps1 build

# 烧录（COM3 换成实际串口）
.\tools\idf.ps1 -p COM3 flash

# 看日志（Ctrl+] 退出）
.\tools\idf.ps1 -p COM3 monitor

# 编译+烧录一条命令
.\tools\idf.ps1 -p COM3 build flash

# 一键更新并烧录（拉代码 + 编译 + 烧录）
.\tools\sync_and_flash.ps1
.\tools\sync_and_flash.ps1 -Port COM5
.\tools\sync_and_flash.ps1 -NoFlash        # 只更新+编译

# 彻底清理后重编（编译诡异报错时用）
.\tools\idf.ps1 fullclean
.\tools\idf.ps1 build
```
