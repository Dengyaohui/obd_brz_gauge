# 多硬件支持方案（1.85 / 1.85C / V2 / V3）

> 本文说明：同一个代码库怎么支持多种硬件板子、为什么这样选、以及新增板子时该怎么做。
> 目标是**同一份代码，不同的人烧自己的板子都能跑**，而且尽量不需要人工选择。

---

## 一、业内常见的三种做法

| 做法 | 原理 | 优点 | 缺点 | 适用场景 |
|---|---|---|---|---|
| **1. 运行时探测**<br>(runtime detection) | 一个固件，开机时探测硬件差异，自己选择行为 | 用户零配置；不会烧错 | 只有"能被软件观测到"的差异才能探测 | I2C 设备地址、GPIO 电平、芯片 ID、外设应答 |
| **2. 构建变体**<br>(build variant / flavor) | 同一份代码 + 不同配置，产出多个固件 | 能覆盖任意差异 | 必须选对，选错就烧错 | LCD 初始化序列、引脚重排、分区表不同 |
| **3. 预编译产物**<br>(prebuilt artifacts) | CI 构建好多个 `.bin`，用户下载对应那个 | 用户不需要编译环境 | 需要 CI；产物要跟代码同步 | 最终用户没有开发环境 |

**选择原则**：能用办法 1 就别用办法 2。办法 1 一旦成功，用户永远不用关心硬件型号。

---

## 二、本工程的选择

| 板子 | 差异点 | 能否运行时探测 | 采用的方案 |
|---|---|---|---|
| **1.85 / Rev2.0** | 触摸 CST816 在**独立总线** GPIO1/3 | ✅ 能 | **运行时探测** |
| **1.85C** | 触摸 CST816 在**系统总线** GPIO10/11（与 TCA9554 共用）；LCD 与 1.85 完全相同 | ✅ 能 | 同上（同一个固件） |
| **V2（新板 A）** | 触摸直连 GPIO7/8，**ST77916 用 v1 初始化序列** | ❌ 不能 | **构建变体** |
| **V3（新板 B）** | 触摸直连 GPIO7/8，**ST77916 用 v2 初始化序列** | ❌ 不能 | 构建变体 |

### 为什么 1.85 和 1.85C 能自动

两块板除了触摸总线以外**完全一样**：

| 项目 | 1.85 | 1.85C |
|---|---|---|
| LCD 引脚 | QSPI（相同） | QSPI（相同） |
| ST77916 初始化序列 | v2 | v2 |
| 触摸 INT | GPIO4 | GPIO4 |
| 触摸复位 | TCA9554 EXIO1 | TCA9554 EXIO1 |
| **触摸 I2C** | **GPIO1(SDA)/GPIO3(SCL)，port 1** | **GPIO11(SDA)/GPIO10(SCL)，port 0** |

触摸芯片地址固定为 `0x15`，所以开机时在系统总线上探测：

- **有应答** → 1.85C（复用系统总线，不新建）
- **无应答** → 1.85（创建 GPIO1/3 独立总线）

实现在 [`main/bsp_obd_dsp/touch_driver/CST816.c`](../main/bsp_obd_dsp/touch_driver/CST816.c) 的 `Touch_Init()`，
常量在 [`CST816.h`](../main/bsp_obd_dsp/touch_driver/CST816.h)（`I2C_Touch_AUTODETECT`）。

串口日志会打印识别结果：

```
TOUCH: auto-detect: Waveshare 1.85 ...              ← 1.85 板
TOUCH: auto-detect: ESP32-S3-Touch-LCD-1.85C ...    ← 1.85C 板
```

### 为什么 V2 / V3 不能自动

LCD 的初始化序列烧错了会**花屏**，而程序无法"探测出自己烧错了"——它没有第二个
LCD 可以参照。触摸可以探测（有应答/无应答），LCD 不行。

所以 V2/V3 只能靠**选对配置**。

---

## 三、ESP-IDF 里的规范做法

ESP-IDF 社区的通行规则（本工程全部遵守）：

| 规则 | 本工程 |
|---|---|
| **不提交 `sdkconfig`** —— 它是每台机器的构建产物 | `.gitignore` 已排除 ✅ |
| **提交 `sdkconfig.defaults`** —— 团队共享的基准配置 | ✅ 已提交 |
| **提交 `sdkconfig.defaults.<target>`** —— 芯片专属配置，ESP-IDF 自动附加 | ✅ `sdkconfig.defaults.esp32s3` |
| **变体配置单独成文件**，通过 `SDKCONFIG_DEFAULTS` 组合 | ✅ 见下 |
| **每台机器的本地覆盖不进仓库** | ✅ `sdkconfig.defaults.local`（gitignore） |

### 变体配置的两种组合方式

**方式 A：环境变量（本工程采用）**

```powershell
$env:SDKCONFIG_DEFAULTS = "sdkconfig.defaults;sdkconfig.defaults.local"
idf.py build
```

`tools/idf.ps1` 检测到 `sdkconfig.defaults.local` 存在时，会自动设置这个变量，
所以日常用 `.\tools\idf.ps1 build` 就够了。

**方式 B：多 build 目录（同时交叉编译多个变体时用）**

```powershell
idf.py -B build_v2 -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.v2.defaults" build
idf.py -B build_v3 -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.v3.defaults" build
```

一次构建多个板子的固件时用这种方式，产物分别在 `build_v2/`、`build_v3/`。

---

## 四、本工程的文件分工

| 文件 | 是否进仓库 | 作用 |
|---|---|---|
| `sdkconfig.defaults` | ✅ | 全队共享的基准配置 |
| `sdkconfig.defaults.esp32s3` | ✅ | ESP32-S3 专属（Flash 大小、PSRAM、蓝牙栈） |
| `sdkconfig.defaults.local` | ❌ gitignore | **本机**硬件档位（由 `set_hw_version.ps1` 写入） |
| `sdkconfig` | ❌ gitignore | 编译产物 |
| `main/Kconfig.projbuild` | ✅ | 硬件版本与触摸总线的选项定义 |
| `tools/set_hw_version.ps1` | ✅ | 切换硬件档位（写 local 文件 + 改 sdkconfig） |
| `tools/idf.ps1` | ✅ | 自动带上 local 覆盖 |

---

## 五、怎么保证"别人更新完代码就能烧对自己的板"

这是"多硬件"最容易出问题的地方。本工程的四道保险：

| # | 机制 | 防止的问题 |
|---|---|---|
| 1 | **1.85 / 1.85C 完全自动**，不需要任何配置 | 最常见的情况（作者 1.85、朋友 1.85C）零风险 |
| 2 | `sdkconfig.defaults.local` 是**本机文件**，`git pull` 不会覆盖 | 更新代码把本地档位冲掉 |
| 3 | `tools/idf.ps1` **每次构建都自动带上** local 覆盖 | 忘了设环境变量 |
| 4 | `sync_and_flash.ps1` 在 `sdkconfig.defaults` 变化时会重建 `sdkconfig`，但 local 文件仍在 → 重建后还是你的档 | 作者改了默认配置导致档位丢失 |

**实际效果**：

| 用户 | 操作 |
|---|---|
| 作者（1.85） | 双击 `tools\一键更新并烧录.cmd` |
| 朋友（1.85C） | 双击 `tools\一键更新并烧录.cmd`（**同一个文件，不用传别的**） |
| 将来某人的 V2 板 | 首次跑一次 `.\tools\set_hw_version.ps1 V2`，之后同上 |

---

## 六、新增一种板子时的规范流程

1. **先问：差异能不能运行时探测？**
   - 能（I2C 设备、GPIO 电平、芯片 ID）→ 写探测代码，参考 `Touch_Init()`
   - 不能（LCD 初始化、引脚重排）→ 走 Kconfig 变体

2. **Kconfig 变体步骤**：
   - 在 `main/Kconfig.projbuild` 的 `choice OBD_HW_VERSION` 里加一项
   - 在代码里用 `#if CONFIG_...` 分支
   - 在 `tools/set_hw_version.ps1` 的 `$map` 和 `ValidateSet` 里加档位
   - 更新 `docs/BEGINNER_GUIDE.md` 附录 F

3. **验证清单**：
   - [ ] 每个档位都能编译（`.\tools\set_hw_version.ps1 X` + `build`）
   - [ ] 切换档位时旧的配置行被清掉（不残留）
   - [ ] `sdkconfig.defaults.local` 内容与所选档位一致
   - [ ] 删掉 `sdkconfig` 后重建，档位仍然正确

---

## 七、可选：用 CI 彻底消除"编译环境"

如果将来最终用户越来越多，最省事的形态是**预编译产物**：

```yaml
# .github/workflows/firmware.yml 思路
strategy:
  matrix:
    include:
      - name: 1.85
        defaults: "sdkconfig.defaults"          # 自动探测 1.85/1.85C
      - name: v2
        defaults: "sdkconfig.defaults;sdkconfig.v2.defaults"
      - name: v3
        defaults: "sdkconfig.defaults;sdkconfig.v3.defaults"
# 每个矩阵项 idf.py build，然后把 build/obd_brz_gauge.bin 上传为 artifact
```

用户只需下载 `obd_brz_gauge-1.85.bin`，用 `esptool.py` 或网页烧录工具写进去，
完全不需要装 ESP-IDF。

**代价**：每改一次代码都要等 CI，且需要维护 workflow。当前只有一个人更新、
一个人使用，直接编译更简单，所以暂不启用。

---

## 八、总结

| 问题 | 答案 |
|---|---|
| 1.85 和 1.85C 要选吗？ | **不用**，运行时自动探测 |
| V2 / V3 要选吗？ | 要，`.\tools\set_hw_version.ps1 V2` 或 `V3` |
| 选择会丢吗？ | 不会，`sdkconfig.defaults.local` + `tools/idf.ps1` 自动带上 |
| 朋友更新代码后要改什么？ | **什么都不用改**，双击同一个脚本 |
| 加新板子怎么做？ | 见第六节 |
