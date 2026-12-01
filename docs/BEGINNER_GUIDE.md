# 从零到烧录：新同事上手指南（Windows 10 / 11）

> 这份文档写给**完全没接触过嵌入式**的人。照着一步一步做，不需要理解原理。
> 全程大约 **1.5~2 小时**，其中大部分时间是等下载。
> 遇到任何报错，先翻到最后的 [附录 C：故障速查](#附录-c故障速查)。

---

## 先看这里：你是哪种使用者？

| 你的角色 | 需要做什么 | 读哪些章节 |
|---|---|---|
| **只使用、不改代码**（大多数情况） | 环境只需装**一次**；之后每次作者更新，**双击一个 `.cmd`** 就行 | 第 0 ~ 5 部分，再跳到 [6.1](#61-每次作者更新后双击一个文件就行) |
| 也要改代码 | 全部流程 | 通读 |

两种角色都要先完成第 0 ~ 4 部分（装环境 + 第一次烧录成功）。区别只在**日常怎么更新**：

- **只用**：双击 `tools\一键更新并烧录.cmd` → 自动拉代码、编译、烧录，结束。
- **要改**：改完 `build` + `flash` + `git push`。

---

## 你将完成什么

在自己的 Windows 电脑上：

1. 装好 ESP-IDF 开发环境（Espressif 官方的 ESP32 开发工具链）
2. 把工程代码拿到本地
3. 编译出固件（`.bin`）
4. 用 USB 线把固件烧进开发板
5. 在板子的圆屏上看到仪表界面，并能用触摸操作

做完之后，作者每次更新代码，你都能在自己电脑上编译并烧到板子里，看到最新效果。

---

## 0. 开始前的检查清单

### 0.1 硬件（缺一不可）

| 物品 | 要求 | 说明 |
|---|---|---|
| 开发板 | **Waveshare ESP32-S3-Touch-LCD-1.85**（或 1.85C，同一型号族有多个批次） | 工程支持三种硬件版本，默认那档适用大多数板子。若烧完屏幕花屏或触摸没反应，见 [附录 F](#附录-f触摸没反应或屏幕花屏硬件版本不对) |
| USB 线 | **USB-C 数据线**（能传数据） | ⚠️ 很多线只能充电。这种线插上后设备管理器里不会出现串口，是最常见的坑 |
| 电脑 | Windows 10（21H2 以上）或 Windows 11，**64 位** | 32 位系统不行 |
| 磁盘空间 | **至少 15 GB 可用** | ESP-IDF 约 4GB + 工程与编译产物约 3GB |
| 网络 | 能联网，首次编译要下载依赖 | 约 200MB |

### 0.2 权限

安装 ESP-IDF 需要**管理员权限**（会弹 UAC 提示框，点"是"）。

### 0.3 时间预算

| 阶段 | 时间 |
|---|---|
| 装 ESP-IDF（主要等下载） | 30~50 分钟 |
| 拿代码 + 首次编译 | 15~20 分钟 |
| 烧录 + 上电验证 | 10 分钟 |

---

## 第一部分：安装软件（第 1 天）

### 1.1 安装 ESP-IDF v5.5.3（最重要的一步）

**为什么必须指定版本**：固件里的组件版本、配置项都是按 v5.5.3 调好的。换成别的版本大概率也能编译，但会出现莫名其妙的配置差异，排查非常耗时。

1. 打开浏览器，访问 <https://dl.espressif.com/dl/esp-idf/>
2. 找到 **ESP-IDF Windows Installer**，下载**离线安装包（Offline Installer）**（约 1GB；在线安装包也行，但国内网络容易中断）
3. 双击运行安装包：
   - 如果弹出"你要允许此应用对你的设备进行更改吗"→ 点**是**
   - 许可协议 → 选**同意**
   - 版本选择 → 选 **v5.5.3**
   - 安装路径 → **保持默认 `C:\Espressif`**（改成别处也能用，但后面文档里的路径要跟着改）
   - 组件选择 → **全部保持默认**（不需要额外勾选任何东西）
4. 等待安装完成（20~40 分钟，取决于网速和磁盘）
5. 安装结束页如果有 **"Run ESP-IDF PowerShell Environment"** 之类的勾选项，可以取消勾选，直接完成

#### ✅ 验证第 1 步

1. 点开始菜单，搜索 **`ESP-IDF 5.5`**，找到 **"ESP-IDF 5.5 PowerShell"**（或 "ESP-IDF PowerShell"）并打开
2. 在弹出的蓝色窗口里输入：

```powershell
idf.py --version
```

3. 看到类似 `ESP-IDF v5.5.3` 就说明装好了。

> ⚠️ 如果提示"idf.py 不是内部或外部命令"，说明你开的不是 ESP-IDF 的 PowerShell。
> 换开始菜单里带 "ESP-IDF" 字样的那个窗口，普通 PowerShell 不行。

---

### 1.2 安装 Git（用来同步代码）

二选一，**推荐装 GitHub Desktop**（有图形界面，不用记命令）。

**选项 A：GitHub Desktop（推荐给不熟悉命令行的人）**

1. 访问 <https://desktop.github.com/> 下载并安装
2. 打开后用你的 GitHub 账号登录（如果你还没有账号，先到 <https://github.com> 注册一个）

**选项 B：命令行版 Git**

1. 访问 <https://git-scm.com/download/win>，下载 64-bit 安装包
2. 一路**默认选项**点 Next 即可

#### ✅ 验证第 2 步

命令行版：打开 PowerShell，输入 `git --version`，能看到版本号即可。
GitHub Desktop：打开后能看到界面、已登录即可。

---

### 1.3 安装 Node.js（可选）

**只有两种情况需要**：

- 需要**重新生成中文字体**（工程里已带生成好的字体文件，日常编译不需要）
- 需要在**电脑上跑模拟器预览界面**（见[附录 A](#附录-a在电脑上预览界面pc-模拟器不需要板子)）

如果暂时不做这两件事，**可以跳过**。

需要时装：<https://nodejs.org/> → 下载 **LTS** 版本 → 一路默认安装。

验证：新开一个 PowerShell，输入 `node --version`，能看到 `v20.x` 或更高即可。

---

## 第二部分：拿到代码（第 1 天）

### 2.1 拿到仓库访问权限

代码放在一个**私有仓库**里（GitHub）。你需要仓库主人：

- 把你的 GitHub 账号**加为协作者（Collaborator）**，或者
- 把仓库改成公开

加完之后你会收到一封 GitHub 邮件邀请，**必须点邮件里的 Accept invitation 接受**，否则看不到仓库。

> 没有这一步，后面 `clone` 会提示 "Repository not found" 或要求输入密码。

### 2.2 下载代码

**GitHub Desktop 方式**

1. 打开 GitHub Desktop → 菜单 `File` → `Clone repository`
2. 切到 `GitHub.com` 标签页，列表里找到那个仓库 → 选本地存放目录（例如 `D:\WorkSpace`）→ 点 **Clone**

**命令行方式**

```powershell
cd D:\WorkSpace
git clone <仓库地址>
cd obd_brz_gauge
```

### 2.3 确认目录结构

打开你克隆下来的文件夹，应该能看到这些（至少要有打勾的）：

- ✅ `CMakeLists.txt`
- ✅ `partitions.csv`
- ✅ `sdkconfig.defaults`
- ✅ `main\` 文件夹
- ✅ `tools\` 文件夹
- ✅ `themes\` 文件夹
- ✅ `docs\` 文件夹（就是你现在看的这份文档所在的目录）

> 看不到 `build\` 和 `managed_components\` 是**正常的**——它们由编译过程生成。

---

## 第三部分：编译固件（第 2 天）

### 3.1 打开终端并进入工程目录

用**开始菜单里的 "ESP-IDF 5.5 PowerShell"**（重要，普通 PowerShell 里没有 `idf.py`）：

```powershell
cd D:\WorkSpace\obd_brz_gauge
```

### 3.2 编译

```powershell
.\tools\idf.ps1 build
```

> `tools\idf.ps1` 是工程自带的包装脚本：它会自动加载 ESP-IDF 环境，然后调用 `idf.py build`。
> 用它就不用每次手动配环境了。

**首次编译会联网下载依赖组件**（LVGL 等），需要 5~15 分钟，屏幕上会滚动大量输出，**这是正常的，不要关窗口**。

### 3.3 成功的标志

最后几行会出现类似：

```
obd_brz_gauge.bin binary size 0x245560 bytes. Smallest app partition is 0x300000 bytes. 0xbaaa0 bytes (24%) free.
Project build complete.
```

看到 **`Project build complete.`** 就是成功了。

### 3.4 如果编译失败

| 报错 | 原因与解决 |
|---|---|
| `idf.py : 无法将"idf.py"项识别为...` | 你用的是普通 PowerShell。改用"ESP-IDF 5.5 PowerShell"，或直接用 `.\tools\idf.ps1 build` |
| `无法加载文件 ...idf.ps1，因为在此系统上禁止运行脚本` | 执行一次：`Set-ExecutionPolicy -Scope CurrentUser RemoteSigned`，输入 `Y` 确认，然后重试 |
| 下载组件超时 / 卡住 | 网络问题。重试一次；仍失败的话，让工程主人把 `managed_components` 文件夹直接打包发给你，解压到工程根目录 |
| `找不到 ESP-IDF 环境` | ESP-IDF 没装好或装在了非默认路径。见 [附录 C](#附录-c故障速查) |

---

## 第四部分：烧录到开发板（第 2 天）

### 4.1 连接开发板

1. 用 **USB-C 数据线**（不是充电线）把开发板接到电脑
2. 板子上的电源指示灯应该亮起

### 4.2 确认串口

1. 右键"开始"→ **设备管理器**
2. 展开 **"端口 (COM 和 LPT)"**
3. 应该能看到类似 **`USB 串行设备 (COM3)`** 或 `Silicon Labs CP210x (COM5)` 的条目

**记下这个 COM 号**（例如 `COM3`）。

> ❌ 如果"端口"里什么都没有，或者有个带黄色感叹号的设备：
> - 换一根 USB 线（最常见）
> - 换一个 USB 口（优先用电脑机身上的，不要用扩展坞）
> - 装驱动：ESP32-S3 一般免驱；若是 CH343/CP210x 芯片，去沁恒/芯科官网下对应驱动

### 4.3 烧录

```powershell
.\tools\idf.ps1 -p COM3 flash
```

把 `COM3` 换成你在 4.2 看到的端口号。

> 如果只有一个串口，也可以直接 `.\tools\idf.ps1 flash`，脚本会自动选。

成功的标志是结尾出现：

```
Hash of data verified.
...
Hard resetting via RTS pin...
Done
```

烧录完成后板子会自动重启。

### 4.4 首次开机自检清单

板子重启后，按顺序确认：

| # | 检查项 | 正常表现 |
|---|---|---|
| 1 | 屏幕亮起 | 出现开机画面/LOGO，随后进入仪表页 |
| 2 | 触摸可用 | 用手指滑动能切换页面 |
| 3 | 界面语言 | 默认英文；在设置页（滑动进入）可切中文，**切换后会自动重启** |
| 4 | 背光亮度 | 设置页拖动亮度滑条，屏幕明暗有变化 |
| 5 | OBD 未连接时的提示 | 仪表页顶部显示 `NO SIGNAL`（红色小字），这是正常的 |

> 屏幕黑屏/花屏：先确认板子型号对不对（见 0.1），再重新烧录一次。

---

## 第五部分：上车测试（第 3 天，可选）

这一步是接真车验证 OBD 数据。**不做也不影响写代码和烧录。**

### 5.1 需要的东西

- 一个 **BLE ELM327 OBD 适配器**（插在车的 OBD-II 诊断口上）
- 车（钥匙拧到 ON 或打着火）

### 5.2 连接步骤

1. 把 OBD 适配器插到车的诊断口
2. 板子上进入 **BLE SCAN** 页，等它扫描出设备
3. 选择名字为 **`OBD BLE`** 的设备（名字必须完全一致）
4. 等待连接成功，回到仪表页

### 5.3 应该看到什么

- 水温、转速等有真实数字
- `NO SIGNAL` 提示消失

> ⚠️ **手机上如果开着蓝牙，请先关掉**。有些适配器连上手机后就不再广播，板子会找不到它。
> 这个坑排查起来很浪费时间。

---

## 第六部分：日常使用（拿到作者的最新版本）

> 如果你**只使用、不改代码**（大多数情况），只看 6.1 即可。
> 6.2 之后的章节是给"也要改代码"的人准备的。

### 6.1 每次作者更新后：双击一个文件就行

环境装好之后，之后每次作者改了代码，你只需要：

1. 用 USB 线把板子接到电脑
2. 打开工程文件夹 → 进入 `tools` 文件夹
3. **双击 `一键更新并烧录.cmd`**（或 `update_and_flash.cmd`，两个效果一样）

然后等它自己跑完。屏幕上会依次显示：

```
[1/4] 检查环境          ✓ Git 就绪
[2/4] 同步最新代码      ✓ 已更新到最新版本
                        本次新增的改动:
                          a1b2c3d 修正中文标题字重
[3/4] 编译固件          ✓ 编译成功
[4/4] 烧录到开发板      ✓ 烧录完成
------------------------------------------------
  当前版本 : main-128-a1b2c3d4e5f6
```

看到 **`完成！板子会自动重启`** 就好了。板子上显示的 `build tag` 应该和窗口里打印的一致
（在 EasterEgg / OTA 页面可以看到），这样能确认跑的是最新版本。

**失败了怎么办？** 窗口会停在报错信息上不会消失，把最后 10~20 行截图发给作者即可。

### 6.2 手动编译 + 烧录（脚本不好使时的备选）

在**"ESP-IDF 5.5 PowerShell"**里，工程根目录执行：

```powershell
git pull
.\tools\idf.ps1 build
.\tools\idf.ps1 -p COM3 flash
```

一行版：`.\tools\idf.ps1 -p COM3 build flash`

### 6.3 看串口日志（排查问题必备）

```powershell
.\tools\idf.ps1 -p COM3 monitor
```

按 `Ctrl + ]` 退出监视器。

> ⚠️ `monitor` 开着的时候再 `flash` 会报"串口被占用"。先退出 monitor 再烧。

### 6.4 如果你也想改代码

那就按开发者的流程来：

- 用 **VS Code**（或任意编辑器）打开工程（见 [附录 E](#附录-e用哪个编辑器)）
- 改完用 `.\tools\idf.ps1 build` + `flash`，或用 `.\sim\build.ps1 -Run` 先在电脑上看效果
- ⚠️ 改代码前**先和作者说一声**，避免两个人同时改同一个文件
- 改完记得提交并推送，否则作者的改动会和你冲突：

```powershell
git add -A
git commit -m "说清楚改了什么"
git push
```

> 🔴 **只要你有本地改动，`一键更新并烧录.cmd` 就会停下来提示**，不会覆盖你的东西。

---

## 附录 A：在电脑上预览界面（PC 模拟器，不需要板子）

工程里带了一个 PC 模拟器，能在 Windows 上跑同一套界面代码，鼠标当触摸。

### A.1 一次性准备

在**普通 PowerShell**（不是 ESP-IDF 那个）里，进入工程目录执行：

```powershell
.\sim\setup_toolchain.ps1
```

它会下载一个便携版 C 编译器（约 264MB，免安装、不需要管理员权限，放在 `sim\toolchain\` 里）。

> 国内直连 GitHub 常常 0 速度，脚本默认走镜像。如果失败，换镜像：
> `.\sim\setup_toolchain.ps1 -Mirror "https://gh-proxy.com/"`

### A.2 编译并运行

```powershell
.\sim\build.ps1 -Run
```

| 按键 | 作用 |
|---|---|
| `←` / `→` | 切换页面 |
| `L` | 中英文切换 |
| `R` | 重建当前页 |
| `ESC` / `Q` | 退出 |

指定页面/语言/放大倍数：

```powershell
.\sim\build.ps1 -Run -Page settings -Lang zh -Scale 3
```

### A.3 改代码自动重建（接近"热重载"）

```powershell
.\sim\build.ps1 -Watch -Page temp -Lang zh
```

改完保存 → 自动重新编译并重启窗口。因为 C 语言是静态编译，做不到真正的"运行中替换代码"，但增量编译只要 2~4 秒，用起来已经很快。

### A.4 不开窗口，直接出一张图

```powershell
.\sim\build\obd_sim.exe --page info --lang zh --screenshot shot.bmp
```

细节见 [`sim/README.md`](../sim/README.md)。

---

## 附录 B：装 AI 助手帮你（可选）

如果文档里某一步卡住了，可以让 AI 助手直接在你的电脑上帮你排查。

前提：**Node.js 已安装**（见 1.3）。

1. 打开 PowerShell，`cd` 到工程目录
2. 执行：

```powershell
npx @deepseek-ai/dsh@latest web
```

3. 浏览器打开 <http://127.0.0.1:3080>
4. 在对话框里描述你遇到的问题，例如：
   > 我按照文档执行 `.\tools\idf.ps1 build`，报错如下：（粘贴报错内容）

> 具体的安装方式与版本要求以官方说明为准；上面这条命令若提示找不到包，请向工程主人确认最新的启动命令。

---

## 附录 C：故障速查

| 现象 | 原因 | 解决 |
|---|---|---|
| `idf.py` 不是内部或外部命令 | 用了普通 PowerShell | 用"ESP-IDF 5.5 PowerShell"，或用 `.\tools\idf.ps1` |
| `禁止运行脚本` / `cannot be loaded because running scripts is disabled` | PowerShell 执行策略 | `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned` |
| 设备管理器看不到串口 | 充电线 / USB 口 / 缺驱动 | 换数据线 → 换机身上的 USB 口 → 装 CH343/CP210x 驱动 |
| 烧录报 `Failed to connect` | 板子没进下载模式 | 按住板子上的 **BOOT** 键不放，再点一下 **RST**，松开 BOOT，然后重新烧录 |
| 烧录报"串口被占用" | monitor 还开着 | `Ctrl + ]` 退出 monitor |
| 烧完屏幕黑/花屏 | 硬件版本选错了 | 见 [附录 F](#附录-f触摸没反应或屏幕花屏硬件版本不对) |
| 触摸没反应 | 硬件版本选错了（触摸引脚不同） | 同上 |
| 界面文字是方块 | 中文字库缺字 | 联系工程主人重新生成字体 |
| 编译报 `managed_components` 下载失败 | 网络 | 重试；或让工程主人打包该目录发给你 |
| `git pull` 报冲突 | 两边都改了同一个文件 | 联系工程主人，不要自己强行解决 |
| 屏幕一直显示 `NO SIGNAL` | 没连上 OBD 适配器 | 确认适配器已插车、手机蓝牙已关、名字选中 `OBD BLE` |
| 语言切到中文后没变化 | 切换后需要重启 | 松开手等它自动重启；不行就断电重上电 |

---

## 附录 D：常用命令速查

在**"ESP-IDF 5.5 PowerShell"**里，工程根目录下执行：

```powershell
.\tools\idf.ps1 build                 # 编译
.\tools\idf.ps1 -p COM3 flash         # 烧录（换成你的串口）
.\tools\idf.ps1 -p COM3 monitor       # 看串口日志（Ctrl+] 退出）
.\tools\idf.ps1 -p COM3 build flash   # 编译+烧录
.\tools\idf.ps1 fullclean             # 彻底清理编译产物（编译异常时用）
.\tools\idf.ps1 menuconfig            # 图形化配置（一般不需要动）

.\sim\build.ps1 -Run                  # 跑 PC 模拟器（不需要板子）
.\sim\build.ps1 -Watch -Page temp -Lang zh   # 监听改动自动重建
```

Git：

```powershell
git pull                  # 拉取别人的改动（每次开工前）
git add -A                # 暂存所有改动
git commit -m "改了什么"   # 提交
git push                  # 推到 GitHub
```

---

## 附录 E：用哪个编辑器

| 工具 | 建议 |
|---|---|
| **VS Code** | ✅ 推荐。装官方 **ESP-IDF 扩展**后，状态栏就有 Build / Flash / Monitor 按钮，不用敲命令；内置 Git 界面支持浏览器登录 GitHub |
| Visual Studio（完整版） | 能编辑代码，但 Espressif 官方没提供 VS 集成，烧录得靠 `tools\idf.ps1`。已经装了就继续用，不必重装 |
| 其他编辑器（Notepad++、Sublime…） | 也能改代码，编译烧录仍用 `tools\idf.ps1` |

**任何编辑器都可以**——`idf.py` 不关心你用什么写代码。

### E.1 VS Code 的一次性配置

1. 装 VS Code：<https://code.visualstudio.com/>
2. 打开 VS Code → 左侧扩展面板（`Ctrl+Shift+X`）→ 搜索 **`ESP-IDF`**（作者 Espressif Systems）→ 安装
3. 按 `F1` → 输入 `ESP-IDF: Configure ESP-IDF extension` → 选 **EXPRESS**
4. 版本选 **v5.5.3**，路径保持 `C:\Espressif` → 点 Start/Install
5. 用 VS Code 打开工程根目录（`File` → `Open Folder`）

之后 VS Code 底部状态栏会出现 ESP-IDF 的按钮，点一下就能编译/烧录/看日志。

### E.2 用 VS Code 把代码推到 GitHub（不需要把密码告诉任何人）

1. 左侧 **源代码管理**（`Ctrl+Shift+G`）
2. 若提示"未初始化仓库"→ 点 **初始化仓库**
3. 填写提交信息 → 点 **提交**（第一次可能会提示配置用户名邮箱，按提示填）
4. 点 **发布分支 / Publish to GitHub**
5. VS Code 弹出浏览器 → **登录你的 GitHub 账号并授权**
6. 选择创建**私有仓库** → 自动上传完成

之后每次：改代码 → 写提交信息 → 提交 → 点 **同步更改**。

> 认证走 GitHub 的浏览器授权，凭证由 VS Code 自己保管。
> **不要把账号密码发给任何人，包括 AI 助手。**

---

## 附录 F：触摸没反应或屏幕花屏（硬件配置不对）

### 先看现象

| 现象 | 含义 |
|---|---|
| 屏幕正常 + 触摸正常 | ✅ 配置对了，不用管 |
| **屏幕正常、触摸完全没反应** | 几乎一定是 **1.85C 用了 1.85 的配置** |
| 屏幕花屏 / 全黑 / 有雪花 | LCD 初始化序列不对 → 换 `V2` / `V3` |
| 触摸错位、乱跳 | 引脚对了一半但总线/INT 不对 → 联系作者 |

### 四种配置的区别

| 设置名 | 对应板子 | 触摸怎么接 | LCD |
|---|---|---|---|
| `1.85`（默认） | ESP32-S3-Touch-LCD-**1.85 / Rev2.0** | **独立总线**：SDA=GPIO1、SCL=GPIO3；复位走 TCA9554 的 EXIO1 | v2 序列 |
| `1.85C` | ESP32-S3-Touch-LCD-**1.85C** | **和 TCA9554 共用系统总线**：SDA=GPIO11、SCL=GPIO10；INT=GPIO4；复位仍走 EXIO1 | 同 1.85 |
| `V2` | 新款板 A | 直连 GPIO：SDA=GPIO7、SCL=GPIO8、RST=GPIO40、INT=GPIO41 | v1 序列 |
| `V3` | 新款板 B | 同 V2 | v2 序列 |

> **关键**：1.85C 的屏幕接线和 1.85 完全一样，只有**触摸**换到了 GPIO10/11。
> 所以用 `1.85` 烧 1.85C 板子会得到"屏幕好好的、就是怎么都不动"。

### 怎么切换（一条命令）

```powershell
.\tools\set_hw_version.ps1 1.85C

.\tools\idf.ps1 build
.\tools\idf.ps1 flash
```

把 `1.85C` 换成 `1.85` / `V2` / `V3` 就是换档。烧完看板子：

- 屏幕和触摸都正常 → **对了**，不用再改
- 还是触摸没反应 → 再换一档试
- 花屏 → 试 `V2` / `V3`

> 这个脚本会把选择写进 `sdkconfig.defaults.local`（**你电脑本地文件，不会上传**），
> 所以以后：
> - 作者改了默认配置、你的 `sdkconfig` 被重新生成 → **选择依然保留**
> - 你双击 `一键更新并烧录.cmd` 拉新代码 → **选择依然保留**
>
> 如果哪天发现又退回默认了，重新运行一次 `.\tools\set_hw_version.ps1 1.85C` 即可。

### 注意事项

- 每次切换都要**重新编译并烧录**，光改设置不生效。
- 四档都试过仍然花屏或没有触摸 → **停下来，联系作者**，并告诉他：
  花屏长什么样、触摸是完全无反应还是有部分响应、板子实物上的丝印文字。

---

## 附录 G：我和作者的板子不一样，需要改代码吗？

**不需要。** 板子之间的差异只是"硬件配置"这一个开关：

| 你的板子 | 作者的可能 | 你要做的 |
|---|---|---|
| 也是 1.85 | `1.85` | 什么都不用做，直接烧 |
| 是 1.85C | 作者是 1.85 | 烧之前先跑 `.\tools\set_hw_version.ps1 1.85C` |
| 是别的新板 | — | 试 `V2` / `V3`，看屏幕和触摸是否正常 |

选好一次之后就不用再管了——它会一直保留，作者的每次更新都能正常拉到并烧录。

> 唯一例外：如果作者改动了**工程的默认配置**（`sdkconfig.defaults`），你的
> `sdkconfig` 会被重新生成。但因为你把选择写进了 `sdkconfig.defaults.local`，
> 硬件配置依然是你要的那一档。
