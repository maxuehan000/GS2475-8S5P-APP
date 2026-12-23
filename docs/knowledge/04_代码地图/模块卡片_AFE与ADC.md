# 模块卡片 · AFE 驱动 + ADC 采样

> 源码：`Source/AFE/`（AfeFunctional、kc61304h 系列）、`Source/AdcConvert.c`、`Source/I2cSoftware.c`

## AFE 驱动（KC6310/KC61304H）

### 一句话职责
通过软件 I2C（地址 0x68）驱动 AFE 芯片，完成电芯电压/电流/温度/Pack电压采集、MOS/均衡/保护阈值配置，换算为工程单位供上层。

### 分层
- **应用层** `AfeFunctional.c`：`AfeInit`(上电初始化，5次重试)/`AfeSchedule`(周期状态机采集)/`AfeSetMosfet`/`AfeSetPowerMode`/`AfeClearFlags`(保护恢复)
- **驱动层** `kc61304h.c`：寄存器读写、`*_cal()` 换算、`crc8_calc`

### 采集状态机（AfeSchedule，scanIndex 0~6）
step0 触发ADC → step1 读STATUS/SWFET/中断标志/均衡 → step2 读CELL01~08(0x90~0x97) → step3 读VBAT/MAX/MIN → step4 读ISENS电流+TS0温度 → step5 读VPACK → default 保护恢复清标志

### 关键寄存器（KC6310，I2C 地址 0x68）
- ID：0x00=0xDFE7、0x01=0x1304
- 电压：0x90~0x97 电芯8串、0x9D VBAT、0xA0/0xA1 MAX/MIN
- 电流/温度：0x9E ISENS、0x9F TS0
- 保护配置：0xC0~0xCA（OV/UV/OCD/OCC/OT/UT/SCD/MISC/CB/WKUP）
- 中断：0xD0/D1 IF、0xD4/D5 IE；均衡 0xB1/B2、0xDE
- 换算：电芯 5mV/32LSB、电流 15625nV/2/RSENSE（RSENSE=500μΩ）

### 数据流
AFE 硬件持续采样，MCU 通过 I2C 主动读取；保护阈值下放到 AFE 硬件，硬件自动断 MOS 并通过 IF0 上报，MCU 侧 AfeClearFlags 只判断恢复条件后清标志。

## ADC 采样（AdcConvert）

### 一句话职责
MCU 内置 ADC+DMA 循环采样 9 路模拟量（3 电芯 NTC + 3 MOS NTC + 运放电流 + ID 识别 + Pack 分压），去极值平均换算成温度/电流/电压。

### 接口
`AdcInit`/`AdcConvertStart/Stop`/`AdcGetConvertedValue`(去最大最小取平均)/`AdcTemperatureGet`(NTC→0.1K温度)/`AdcGetPackVol`/`AdcGetOpaCur`/`AdcGetIdNum`

### 通道与换算
| 通道 | 物理量 | 换算 |
|---|---|---|
| CELL_NTC1~3 | 电芯 NTC | AdcNtcTable[2][17] 插值，0.1K |
| MOS_NTC1~3 | MOS NTC | 同上 |
| OPA_CUR | 运放电流 | 25倍增益/0.5mΩ |
| PACK_VOL | Pack 电压 | 100k:5.1k 分压 |
| ID_PWR | 板号识别 | 电阻分压 |

### 数据流
ADC+DMA 循环跑，主循环周期取平均；进入睡眠前 Stop，唤醒后 Start。结果写 `BmsData.PackNtcK/MosNtcK/PreRNtcK/PackVol/OpaCur`。

## AFE ↔ MCU 交互总览

- 软件 I2C（GPIO 翻转约 100kHz），每次 word 读写带 CRC8(PEC)
- 保护阈值下放 AFE 硬件，硬件断 MOS，MCU 软件去抖恢复
- 采样由 MCU 触发（0x78）+ AFE 内部持续扫描结合
