# 模块卡片 · SocCalc（SOC/SOH 估算）

> 源码：`Source/SocCalc.c`(2350行，最大模块)

## 一句话职责

基于「安时积分 + 电压分段修正 + 满充/放空强制校准」的 SOC 估算器，附带 SOH（循环次数查表）、容量学习、循环统计，以及掉电不丢（Flash 冗余存储）的 SOC 持久化。

## 对外接口

| 函数 | 说明 |
|---|---|
| `SOC_Init()` | 初始化，从 Flash 读 SOC 数据（CRC 校验），失败恢复默认 |
| `SOC_CalcFun()` | SOC 计算主函数（周期调用）：Input→定时存→容量学习→自损耗→安时积分→修正预估→SOC计算 |
| `SOC_CalcSlpTime(time)` | 累加低功耗运行时间 |
| `SocDataTimingSave()` | 立即写 Flash（CRC+循环冗余页） |
| `SOC_DataReset()` | 复位 SOC 数据 |
| `SOC_CalcActCap()` | 按循环次数查容量百分比更新 ActualCap/RemainCap |

## 核心数据结构

- `SocDataStore`（持久化，Flash 地址 0x0800F400）：`RemainCap`(剩余mAh)/`ActualCap`(实际容量)/`RatedCap`(额定73500mAh)/`BattCycleCnt`(循环次数)/`RealStudyCap`(学习容量)/累计充放电量，带 Head 0x55AA/End 0xAA55/CRC
- `SocAhCnt`：`Soc`(0.1%)/`SocDis`(显示1%)/`Soh`/充放电安时累计
- `SOCSmooth`：修正方向/触发类型/平滑计数

## 核心算法（非卡尔曼，是安时积分+电压分段修正）

1. **安时积分** `SOC_AhCount()`：电流累加到 `SOC_mAH_FACTOR(14400)` 折算 1mAh，充电加/放电减 RemainCap，封顶 ActualCap/封底 0；温度补偿（低温放大电量）
2. **满充/放空校准**：`Mode==CHG_COMPLETE`→SOC=100%、RemainCap=ActualCap；`DCH_COMPLETE`→SOC=0
3. **电压分段修正** `SOC_EstmatPre()`：
   - 充电向上：最高单体>3600mV 且 SOC<99%→TYPE_2_HIGH；>3500mV 且 SOC<96%→TYPE_1_HIGH（去抖）
   - 放电向下：最低单体<2800mV 且 SOC>3%→TYPE_2_LOW；<2870mV 且 SOC>6%→TYPE_1_LOW
   - 反向退出：电压回升 20mV 持续 20 次撤销
4. **OCV 查表** `SOC_CalcVoltSoc()`：三维 OCV 表（温度×电流×10点），**当前调用已注释未接入**
5. **SOC 输出**：`SocDis` 按 0.5% 进 1% 四舍五入；满充压 99%、放空强制 1%（MinVolt≤2500 或总压<20V 去抖）
6. **容量学习**：放空/1% 开始计量，充满时学习充电量在 90%~110% 区间则更新容量
7. **SOH**：按循环次数查 `Cycle2Soh[]` 分段累减，下限 60%

## 关键阈值

| 常量 | 值 | 含义 |
|---|---|---|
| INIT_CAP | 73500 mAh | 额定容量 8S5P |
| INIT_SOC | 25% | 默认 SOC |
| VOL_1/2_HIGH | 3500/3600 mV | 充电修正点 |
| VOL_1/2_LOW | 2870/2800 mV | 放电修正点 |
| AH_ABNORMAL | 500 mAh | 单次安时异常 |
| MIN_SOH | 60 | SOH 下限 |

## 被谁调用 + 调用谁

- 被调：main.c `SocCalc()`（每 250ms）；SleepCtrl（SOC_CalcSlpTime）
- 调用：BmsData/BatStatus（读）、DataFlash（读写 Flash）、BmsCtrl（BmsGetMode）

## 诚实边界

- 编译开关 `SOC_VOLTAGE_MDF_CAY`/`SOC_TEMP_MDF_CAY` 使能；`SOC_CURRENT_MDF_CAY` 未启用
- OCV 查表、SocSmooth、SOH 实时计算均已注释停用；实际生效：安时积分 + 满充/放空 + TYPE_1/2 电压分段修正
- `FlashWrite4Byte` 内 `if(FlashData.ul != FlashData.ul)` 自比较笔误（恒假），Flash 回读校验形同虚设
