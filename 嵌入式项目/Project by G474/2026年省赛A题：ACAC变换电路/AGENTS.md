# AGENTS.md — 三相不平衡治理装置 (STM32G474) · AI 协作上下文/记忆

> 本文件是 Claude 与 Codex 之间的工程交接/共享记忆。新接手者先读本文件再动代码。语言：与用户交流一律用简体中文。

---

## 0. 给 AI 协作者的三条硬约束（务必先看）

1. **全仓库源码已统一为 UTF-8 带 BOM（2026-07-28 完成，勿再引入 GBK）。** Core/、MDK-ARM/Algorithm、MDK-ARM/Hardware、Drivers/User 下所有 `.c/.h` 均为 UTF-8+BOM——Keil 靠 BOM 自动正确显示，VS Code 已在 `.vscode/settings.json` 里锁定 `files.encoding: utf8bom`，AI 编辑工具按 UTF-8 读写天然安全。**新建文件必须带 BOM**（无 BOM 的 UTF-8 在 Keil ANSI 视图下是乱码）。唯一例外：`Drivers/User/Inc/lcdfont.h` 字库数据区含非 ASCII 字节，**保持 GBK 原样、严禁用编辑工具改写**。历史教训：本仓库曾因编辑工具按 UTF-8 改写 GBK 文件两次损毁中文注释（判据：文件里出现 `EF BF BD` 字节 = 已损坏），损坏后需从"桌面/2026年电赛A题 - 副本"备份恢复。
2. **Keil 编译器在 `C:\keil5`（小写），不是 `C:\Keil_v5`**（后者是无编译器的 MDK-Lite 空壳）。`C:\keil5` = MDK Plus 5.34 / ARMCC V5.06u7。
3. 实物板是旧"A题"平台：**STM32G474VETx (LQFP100)，PWM 用 HRTIM**。但硬件/软件设计方案写的是 **STM32G474RET6 (LQFP64)，PWM 用 TIM1@30kHz**——两套平台，未统一（见 §6）。

---

## 1. 题目（权威要求）

三相四线(A/B/C/N)**并联补偿**装置（小型 DSTATCOM）。隔离变压器输出相电压 24V。实时测量并显示【变压器输出端三相电流不平衡度 = (Imax−Iavg)/Iavg×100%】、各相电压有效值、电流有效值。
- 基本：① IA/IB/IC=3/2/1A 时正确测量；② 介入后不平衡度<2%；③ IA/IB/IC=3/0/0 时<2% 且变压器输出总功率≤75W。
- 拓展：① 动态负载 1 秒内<2%；② <0.5%。
- 约束：不能靠加负载来平衡；**装置不得用额外电源（自取电）**；考虑测试接口。

题目原文：`C:\Users\liaoliusheng\Desktop\题目：三相不平衡治理装置.pdf`
设计方案：`..\三相不平衡治理装置_硬件设计方案.md`、`..\三相不平衡治理装置_软件设计方案.md`（含完整 ICD 采样表）。

---

## 2. 拓扑（硬件方案主选）

三半桥 + 分裂电容（中点接 N），±40V/80V 母线，100V MOS×6，3×Lf=1mH 滤波电感，2×4700µF 分裂电容。30kHz（方案）/ 20kHz（现固件）。损耗红线 ≤3W（75W−72W），效率敏感。零序中线电流达 3A（四线制第一约束）。

---

## 3. 目标控制算法（来自 PLECS 仿真，固件应实现它）

仿真：`C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\三相不平衡治理装置.plecs`，两个 CScript：`Comp_Ctrl`（内环）+ `RefAmp_Unbalance`（外环/指标），20kHz。
**负载电流前馈型并联补偿（每相 abc 独立）：**
```
Iref_amp = sqrt(2) * mean(负载电流RMS iLa,iLb,iLc)   // 期望每相源电流幅值=三相负载平均
g        = Iref_amp / Vpk                            // Vpk=√2*24≈33.9V 或实测相电压峰值
is_ref   = g * u                                     // 期望源电流=平衡阻性正序(与相电压同相)
ic_ref   = iL - is_ref                               // 补偿电流参考 = 负载电流 - 期望源电流
u_c      = QPR_Update(ic_ref, ic) + u                // 每相 QPR 电流环(跟踪补偿电流) + 电压前馈
m        = u_c / (Vbus/2)  -> clamp ±0.95            // 调制比, duty=0.5*(m+1)
不平衡度 = (max(源RMS) - avg(源RMS)) / avg(源RMS) * 100%   // 源电流=负载+补偿(KCL)
```
QPR 参数（仿真验证过）：Kp=9, Kr=600, wc=5, w0=2π·50（**50Hz 单谐振**）, Ts=1/20000。
**重要：仿真没有直流母线电压闭环**（Iref_amp 纯前馈）。实物因损耗母线会漂，**必须额外加母线电压 PI 外环**修正 Iref_amp 的有功分量（自取电也靠它从母线补损耗）。

---

## 4. 当前代码进度：≈ 25–30%

| 模块 | 状态 | 说明 |
|---|---|---|
| 采样链路 | 🟢 ~80% | 已扩到 10 通道：UA/UB/UC、VBUS、补偿电流 ICA/B/C、负载电流 ILA/B/C。2026-07-19 修复 adc.h 两处索引宏错误（此前上电自检必死机）并移植逐通道偏置自动校准（见 §11）。缺源电流 is（可由 is=iL−ic 算）、缺 N 线电流 |
| QPR/SOGI 数值内核 | 🟢 正确可复用 | `PR.c` QPR 离散化、`pfc.c` SOGI 系数经核算与仿真/20kHz 吻合 |
| 20kHz 时基 | 🟢 正确 | TIM3 20kHz |
| RMS | 🟡 太慢 | `cac_rms` 窗口=1 秒；且 LCD 显示瞬时值不是 RMS |
| **补偿控制环** | 🔴 **空壳** | `main.c` 的 TIM3 中断只做"采样+RMS+零序+软件过流+return"，**无 QPR、无调制输出、无占空比写入** → 装置当前不发任何补偿电流 |
| 不平衡度测量/显示 | 🔴 0% | 题目第一采分项，全工程无实现 |
| 母线电压环 | 🔴 0% | Udc 写死 50；VBUS 增益(ADC_VBUS_GAIN=1.0)未标定；无闭环 |
| 上电状态机/预充/自取电 | 🔴 0% | 直接全速启 PWM |
| 保护 | 🟡 30% | 异常封波在；软件逐拍过流在；HW_OCP_Init 与 FLT2 锁存被注释(main.c:205/237)未启用；母线 OVP 无 |

---

## 5. 关键缺陷（优先级）

- **C1 控制环空壳（致命）**：`main.c` `HAL_TIM_PeriodElapsedCallback`(TIM3) 无任何 `QPR_Update`/`SPWMx_Out`/CMP 写入。桥臂占空比恒 50%，装置不动作。
- **C2 补偿算法未移植**：§3 的 `ic_ref=iL−g·u`、`Iref_amp=√2·mean(负载RMS)`、每相 QPR——一行都没写（负载电流采进来了但只用于显示）。
- **C3 不平衡度未算未显示**：`(Imax−Iavg)/Iavg`，对象是源电流 is（=iL−ic）。题目第一采分项。
- **C4 母线电压环缺失**：Udc 写死 50、VBUS 未标定、调制不用实测母线、无 PI 外环。实物必漂（自取电更需要）。
- **C5 RMS 1 秒窗**：吃光"1 秒动态"裕度。控制要靠前馈即时响应；RMS 改单/半工频周期窗（200/400 点）。
- 其它：QPR 无抗饱和（3/0/0 必饱和→超调）；SOGI 锁相系数对但未被主控调用（被自由积分 theta 替代，相位会偏）；相电压口径存疑（命名像相电压但标定系数沿用旧线电压平台，需确认是否对 N）。

---

## 6. 架构待决（必须先定）

1. **PWM 引擎**：现固件 HRTIM@20kHz 边沿对齐 vs 方案 TIM1@30kHz 中心对齐+BKIN2。两套不兼容，损耗预算(2.2W)按 30kHz 算。**二选一并锁进 ICD。**
2. **三时基异步**：控制在 TIM3、ADC 由 HRTIM 触发、PWM 是 HRTIM——不同步。应把控制环迁到 ADC 完成中断或 HRTIM 周期中断（中心采样）。

---

## 7. 路线图（建议顺序）

1. 定架构（HRTIM/20k 还是 TIM1/30k）。
2. 接通补偿环（C1+C2）：移植仿真 `Comp_Ctrl` OutputFcn 进控制中断，复用 `PR.c` QPR（每相 50Hz 单谐振），接 HRTIM/TIM1 输出。
3. 不平衡度（C3）：is=iL−ic→三相 RMS→(max−avg)/avg→上屏；LCD 瞬时值改 RMS。
4. 母线 PI 外环（C4）+ VBUS 标定 + 调制用实测母线。
5. 快 RMS（C5）、QPR 抗饱和、SOGI 锁相、上电状态机/预充、启用并扩展硬件过流。

---

## 8. 文件地图（实物工程）

- 控制中断：`Core/Src/main.c` → `HAL_TIM_PeriodElapsedCallback`（TIM3 20kHz），`System_Init`，`SystemClock_Config`，`LCD_Show`。
- QPR：`MDK-ARM/Algorithm/pr/PR.c` + `PR.h`（QPR_Init/QPR_Update，转置DF-II，可直接复用）。
- SOGI-PLL / RMS：`MDK-ARM/Algorithm/pfc/pfc.c`（spll_sogi_func；cac_rms_*）。
- PWM：`Core/Src/hrtim_spwm.c`（MX_HRTIM1_Init；SPWMx_Out 写 CMP1xR）。
- ADC：`Core/Src/adc.c` + `adc.h`。2026-07-19 按"先做三相电压源"重排信号定义：相电压 Ua/Ub/Uc=PA2/PA4/PE9，源电流 Is_a/b/c=PE14/PE8/PA3（宏 ADCx_ISy_INDEX），负载电流 IL_a/b/c=PA0/PB1/PB2，VBUS=PE13；旧的"补偿电流 ICA/B/C"命名与"UB 宏接 C 相"交叉遗留已废除。ADC/rank 硬件配置未动，仅映射层改名。
- 硬件过流（Claude 加，当前注释未启用）：`Core/Src/protect_hw.c` + `protect_hw.h`（COMP4@PE7 + DAC3 阈值 → HRTIM FLT2）。
- 异常封波：`Core/Src/stm32g4xx_it.c`（NMI/HardFault 等里 `HRTIM1->sCommonRegs.ODISR=0xFFF`）。
- 编码：main.c、hrtim_spwm.c 为 UTF-8(BOM)；adc.c、adc.h 为 UTF-8 无 BOM（2026-07-19 重写，AC5 编译无警告）；其余 GBK 与 UTF-8 混存，**改文件前逐个判编码、按原编码写回**。
- 注释语言：2026-07-19 已把 Core、MDK-ARM/Algorithm、MDK-ARM/Hardware、Drivers/User 全部自研源文件的英文注释翻成中文（用户要求：**所有代码注释一律简体中文**）；ST 模板（system_stm32g4xx.c、stm32g4xx_hal_conf.h、startup .s）与字库 lcdfont.h 未动；USER CODE 标记保留原文。当日全量重编 Program Size 与翻译前逐字节一致（Code=28360/RO=4180/RW=292/ZI=3428），确认零代码改动。

---

## 9. 编译 / 烧录（已验证可用）

- 构建系统其实有两套：CMake+gcc（`CMakeLists.txt`，但本机无 arm-none-eabi-gcc）与 **Keil/AC5（可用）**。
- **Keil 编译**：`C:\keil5\UV4\UV4.exe -j0 -b "<工程>\MDK-ARM\G474.uvprojx" -o build.log`（UV4 是 GUI 程序，PowerShell 用 `Start-Process -Wait` / cmd 用 `start "" /wait` 等它结束）。已做成 `MDK-ARM\ai_build.bat`。2026-06-18 全量重编 0 Error。
- **烧录**：`STM32_Programmer_CLI`（STM32CubeProgrammer v2.19.0，`C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\`）`-c port=SWD mode=UR -d MDK-ARM\G474\G474.hex -v -rst`。已做成 `MDK-ARM\ai_flash.bat`。需 ST-Link+板子。
- 给 Keil 工程加源文件要同时改 `.uvprojx`（文件清单独立于 CMakeLists）。

---

## 10. 已做的 P0 安全（Claude，2026-06-17/18，针对旧 HRTIM 平台）

- 时钟：开 Range1 Boost + FLASH 4WS（170MHz 合规）。
- 异常处理器：进死循环前 `ODISR=0xFFF` 封锁全部 12 路 PWM。
- 软件逐拍瞬时过流：三相 `fabsf>IPHASE_PEAK_LIMIT`(默认 6A)+2 拍消抖+`g_power_fault` 锁存（控制中断顶部门闸）。
- 硬件逐周期过流：COMP4(PE7)+DAC3 阈值(7A)→HRTIM FLT2，<100ns 封波。**当前在 main.c 被注释未启用**（待飞线：把 Ib/PE9 电流引到 PE7=COMP4 输入；PE8 未引出故改用 Ib）。单 COMP 仅护正向，负向/另两相靠软件兜底。

---

## 11. ADC 驱动移植（Claude，2026-07-19）

- 从 `嵌入式项目\Project by G474\2024年省赛A题：ACAC变换电路并联运行(下垂均流)\上位机1\Core\Src\adc.c` 移植偏置校准框架；本工程 10 通道扫描 + HRTIM_TRG1 触发 + DMA 循环的骨架**未动**。
- **修复 adc.h 两处索引宏**：`ADC1_UC_INDEX` 0→1、`ADC3_ICB_INDEX` 1→0（原值与 `ADC_TestMapping()` 自检矛盾 → 上电必进 Error_Handler；即使绕过，Ubn/Ib 也在读重复数据）。注意宏名 UB/UC 的相别归属与实际接线存在 B/C 交叉的历史遗留，以 main.c 换算处 + 物理注入验证为准。
- 校准 API（adc.h，2026-07-19 晚按用户要求回归源工程**原样**）：`ADC_CalibrateChannelOffset()` 单通道校准原语（整工频周期均值、合法窗 1024–3072、削顶保护、3 次重试、失败回落 2048，与源工程逐行一致）；`Board_CalibrateAdcOffsets()` 逐路串行调用原语（结构同源工程，通道从 3 路扩到 9 路；每路约 0.31s、九路约 2.8s，不需要的通道删行即可），结果存 `adc_offset_Ua/Ub/Uc/ISa/ISb/ISc/ILa/ILb/ILc` 九个独立变量，失败掩码 `adc_offset_fail_mask`(bit0..8，顺序同上)。**曾短暂存在的并行批量版/ADC_LogicalChannel 枚举/adc_channel_offset[] 数组/ADC_GetOffsetVolts() 已按用户"只要原样函数"的要求删除，勿再引入。** VBUS 单极性不参与中点校准。main.c 电压换算已用实测偏置（注意先转 float 再减，防无符号下溢）。
- 删除无人调用的 `ADC_calibrate_current_offset()`（扫描+DMA 模式下 `HAL_ADC_GetValue` 只能读最后一个 rank，原实现本就不可用）及 `adcX_value/adcX_offset` 全局变量；删除 stale 原型 `MX_TIM3_Init_20kHz`。
- 接线：`System_Init` 在 `HRTIM_Counters_StartSync()` 之后、TIM3 启动之前调用 `Board_CalibrateAdcOffsets()`（此时 DMA 缓冲已在刷新、控制中断未跑）。main.c 换算仍用固定 1.5/1.65V 偏置——接补偿环时建议切换到 `adc_channel_offset[]` 实测值。
- **未移植**源工程 ADC5 的 16 倍过采样+247.5 周期采样（属高精度慢通道方案，会超出 20kHz 同步环 50µs 预算）。
- 验证：Keil 全量重编 **0 Error / 58 Warning**（此前 67 个；新 adc.c/adc.h 自身零警告），hex 已更新。
