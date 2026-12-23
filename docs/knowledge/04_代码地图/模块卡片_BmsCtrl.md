# 模块卡片 · BmsCtrl（BMS 调度与控制）

> 代码地图样例卡片。源码：`Source/BmsCtrl.c`(683行) + `Source/BmsCtrl.h`

## 一句话职责

BMS 的**顶层调度中枢**：根据电流判断工作模式（空闲/充/放/休眠/关机），控制放电 MOS 的预放→主放顺序，管理倍率充电，并把保护状态映射为故障日志事件。

## 对外接口（BmsCtrl.h 导出）

| 接口 | 说明 |
|---|---|
| `BmsInit()` | 初始化：清工作状态、置 IDLE 模式、清保护标志、读锁存状态决定充/放禁止延时 |
| `BmsSchedule()` | 周期调度入口：`BmsModeCheck` → `BmsMosCheck` → `BmstWarnCheck` |
| `BmsGetMode()` / `BmsSetMode()` | 读/写当前 BMS 模式 |
| `BmsSetFactoryTest()` / `BmsIsFactoryTest()` | 工厂测试标志 |
| `BmsSetSleep()` / `BmsIsSleep()` | 休眠标志 |
| `BmsSetShutdown()` / `BmsIsShutdown()` | 关机标志（同时清 normal、写 BatStatus.shutdown） |
| `BmsChgRateCtrl(rate)` | 倍率充电 PWM 限流控制 |
| `GetChgRate()` | 返回当前温度对应的充电倍率 |
| `BmsGetSystemState()` | 系统状态（仅并包 MUL_BAG_ENABLE） |
| `BmsGetWarnState()` | 故障日志事件（仅并包） |

## 全局变量

| 变量 | 含义 |
|---|---|
| `WorkState` (union) | normal/Sleep/shutdown/factory 位标志 |
| `BmsMode` | 当前 BMS 模式枚举 |
| `CurrentDuty` | PWM 占空比（充电限流） |
| `CurrentRate` / `EnChgRate` / `EnChgWarnUp` | 当前倍率 / 使能 / 软启动 |
| `parashutdown` | 并包关机标志 |

## 模式状态机（BmsModeCheck）

枚举 `_BMS_MODE_T`：`IDLE / DSG / CHG / SLEEP / SHUTDOWN`

判定逻辑（基于电流阈值 + 计数去抖）：
- 空闲判定：`ChargeCurrent < BMS_IDLE_CUR_DET` 且 `DisChargeCurrent < BMS_DSG_CURR_DET`，持续 `BMS_STA_CUR_DET` 次 → IDLE
- 放电判定：`DisChargeCurrent >= BMS_DSG_CURR_DET` 持续 `BMS_STA_CUR_DET` → DSG
- 充电判定：`ChargeCurrent >= BMS_CHG_CURR_DET` 持续 `BMS_STA_CUR_DET` → CHG
- 关机判定：任一故障（AfeFail/BatError/DisUnderVol/NtcFail/MosNtcFail/DisMosErr/DisDeepUV/DisOCLock）且**充电器未接入**(`!ChgIN`)，持续 `BMS_SHUTDOWN_DELAY` → SHUTDOWN

## MOS 控制状态机（BmsMosCheck）

三段式预放→主放顺序（`PreDisStep` 0→1→2）：
- **Step0 预放**:开 PDmos 预放 MOS，关 Dmos；前 20ms 不检测，之后若总压 < `PRE_DIS_SHORT_VOL`(5V) 持续 360ms 判短路(`DisShort`+`DisOverCur`)，关所有 MOS
- **Step1 交接**:PDmos+Dmos 同时开 100ms（`PRE_DIS_DELAY`+10）
- **Step2 主放**:关 PDmos，维持 Dmos 开
- 特殊跳步：休眠唤醒(`SleepOnMark==0x5a`)、OTA 后(`OTA_MOS_HoldStatus==0x55`)直接跳 Step2
- 充放互锁：充电模式强制开 Dmos；放电模式强制开 Cmos

## 倍率充电（GetChgRate + BmsChgRateCtrl）

温度-倍率查表（`ChgRate[]`，温度单位 K，含去抖）：
| 温度区间 | 倍率 |
|---|---|
| <0℃ | 0 |
| 0~12℃ | 12000(12%) |
| 12~35℃ | FULL_RATE(100%) |
| 35~55℃ | 12000(12%) |
| >120℃ | 0 |

- 取最高温和最低温两个 NTC 中**更小**的倍率
- `BmsChgRateCtrl`：PWM 限流，误差带 `DELTA_CUR`(1000mA)，占空比钳位 `PWM_CC_DUTY_100`~`PWM_CC_DUTY_1`

## 故障日志映射（BmstWarnCheck，仅并包）

把 `MulBatStatus` 位映射到 `BMS_LOG_EVENT`（19 类，优先级从高到低）：
FUSE_BURN > CELL_OV > CELL_UV > CELL_ERR > DISG_OC > CHG_OC > DISG_SC > DISG_OT > CHG_OT > CHG_MOT > DISG_MOT > AFE_ERR > CAN_ERR > CELL_NTC_ERR > MOS_NTC_ERR > CHG_ERR(充电器不匹配) > MUTI_ERR

## 关键阈值/常量（本模块用到的）

| 常量 | 值 | 含义 |
|---|---|---|
| PRE_DIS_DELAY | 60 | 预放延时 60×10ms=600ms |
| PRE_DIS_TIMER | 50 | 预放转主放 50×10ms |
| PRE_CHG_LIMIT_CUR | 5000mV | 限流压差 |
| PRE_DIS_SHORT_VOL | 5V | 预放短路判定电压 |
| DELTA_CUR | 1000mA | 限流充电误差带 |
| BMS_SHUTDOWN_DELAY | (见 SystemDefs) | 关机延时 |
| BMS_IDLE_CUR_DET / DSG_CURR_DET / CHG_CURR_DET / STA_CUR_DET | (见 SystemDefs) | 模式判定电流/计数 |

## 被谁调用

- `BmsSchedule()` 由主循环/定时器周期调用（需查 main.c 确认调用点）
- 依赖模块：`AfeFunctional`(AfeSetMosfet)、`DataFlash`(StoreData.lockStateInfo)、`SocCalc`(BmsData 电流/温度)、`key`、`Board`、`Event`、`multican`(并包)

## 依赖的数据结构（待补充）

- `BmsData`（电流/电压/温度，来自 SocCalc）
- `BatStatus`（保护/状态位）
- `StoreData.lockStateInfo`（锁存保护标志）
- `MulBatStatus`（并包状态）
- `SystemData.OTA_MOS_HoldStatus`（OTA mos 保持）

## 待确认项

1. `BMS_SHUTDOWN_DELAY` 等常量实际数值（在 SystemDefs.h 定义）
2. 本产品是否启用并包（`MUL_BAG_ENABLE` 是否为 1）
3. `BmsSchedule` 的调用周期与调用者（main.c 或定时中断）
