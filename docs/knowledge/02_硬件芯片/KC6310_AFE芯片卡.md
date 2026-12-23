# AFE 芯片 · KC6310/KC6313 精简卡

> 来源：`AFE/KC6310规格书_v1.6.pdf` + `AFE/KC6313_KC6310寄存器规格书_v1.3.pdf`（解密后）
> 厂商：上海凯芯励微电子（KC-Micro / Key-Cell Micro）

## 芯片概览

| 项 | 值 |
|---|---|
| 型号 | KC6310（寄存器规格书标题为 KC6313/KC6310，同一 DFE 系列） |
| 功能 | 4~10 串锂电池数字前端（DFE），集成高边/低边 NFET 驱动 |
| 搭配 | 须搭配 MCU 使用（本产品 N32L40X） |
| 封装 | QFN32L，ePAD=GNDD 必须接地 |
| 通信 | 400kHz I2C + CRC-8 校验，器件地址 0x68(写)/0x69(读) |
| 应用 | 锰酸锂/三元锂/磷酸铁锂；本产品 8S |

## 关键精度

- 电芯电压测量：±6mV @2V~4.25V
- 电流测量：±50µV@±5mV；±0.4%@±200mV
- 温度测量：±1℃

## 硬件保护功能（芯片内建，MCU 可配置阈值）

| 保护 | 简称 |
|---|---|
| 过压 | OV |
| 欠压 | UV |
| 充电过流 | OCC |
| 放电一级过流 | OCD1 |
| 放电二级过流 | OCD2 |
| 短路 | SCD |
| 充电高温 | OTC |
| 充电低温 | UTC |
| 放电高温 | OTD |
| 放电低温 | UTD |
| 电芯断线 | OW（MCU 判断） |

## 工作模式（全部由 MCU 控制）

| 模式 | 电流@25℃ |
|---|---|
| 正常(Full Power) | 80µA |
| 深度睡眠(Deep Sleep) | 5µA |
| 关机(Shutdown) | 0.5µA |

- 待机模式：过渡态，不做任何事，等 MCU 操作
- 组装默认低功耗关机状态

## I2C 寄存器地址映射（完整见源寄存器规格书）

| 地址 | 寄存器 | 用途 |
|---|---|---|
| 0x00 | ID1 | 芯片 ID |
| 0x01 | ID2 | 芯片 ID |
| 0x73 | SW_REMAP | 软件映射命令 |
| 0x76 | AUTO_SCAN_EN | 自动扫描配置 |
| 0x78 | ADC_REQ | ADC 请求命令 |
| 0x84 | ADC_RESULT | ADC 公用数据暂存 |
| 0x85 | ADC_CH | ADC 通道暂存 |
| 0x86 | MXMNCH | 最大/最小电压通道 |
| 0x90~0x9C | CELL01~CELL13 | 各电芯电压值 |
| 0x9D | VBAT | 电池总电压 |
| 0x9E | 电流通道 | 电流值 |
| 0x9F | TS | 外部温度电压值 |
| 0xA0 | MAX_CELL | 单节最高电压 ADC |
| 0xA1 | MIN_CELL | 单节最低电压 ADC |
| 0xAB | CMMN_ADC | 其他通道共享 |
| 0xB1 | SWCBEN | 软件均衡使能/释放 |
| 0xB2 | SWCB | 软件均衡配置 |
| 0xB7 | PDSGCFG | 预放电管控制 |
| 0xB8 | PDSG_TIME | 预放电管定时器 |
| 0xBA | SW_FET | 充放电管软件控制/状态 |
| 0xBD | VMCU_DOWN | VMCU 控制命令 |
| 0xBE | SLPWKUP_CMD | 睡眠/唤醒命令 |
| 0xBF | STDN_CMD | Shutdown 命令 |
| 0xC0 | OVCFG | 过压保护配置 |
| 0xC1 | UVCFG | 欠压保护配置 |
| 0xC2 | OCD1CFG | 放电过流1配置 |
| 0xC3 | OCC1CFG | 充电过流1+高低温延时 |
| 0xC4 | OTCFG | 充放电高温阈值 |
| 0xC5 | UTCFG | 充放电低温阈值 |
| 0xC6 | SCDCFG | 短路保护配置 |
| 0xC7 | OCD2CFG | 放电过流2配置 |
| 0xC8 | MISCCFG | 辅助(强开强关/串数) |
| 0xC9 | CBCFG | 硬件均衡配置 |
| 0xCA | WKUPCFG | 唤醒源配置 |
| 0xD0 | INT0 | 中断寄存器0 |
| 0xD1 | INT1 | 中断寄存器1 |
| 0xD4 | IE0 | 中断使能0 |
| 0xD5 | IE1 | 中断使能1 |
| 0xD8 | STATUS | 状态寄存器 |
| 0xDE | CB_STATUS | 均衡输出状态 |
| 0xF2 | CHG/DSG SUPER | 充放电驱动超级控制 |

- 写寄存器格式：Start + 器件地址0x68 + 寄存器地址 + 寄存器高8位 + 寄存器低8位 + CRC8 + Stop

## 管脚（QFN32，关键）

| 管脚 | 名称 | 功能 |
|---|---|---|
| 1~3 | VC9/NC/NC | cell9/不接 |
| 4~10 | VC8~VC1 | cell8~cell1 电压端 |
| 11 | GNDA | 模拟地 |
| 12 | SRP | 电流采集正端 |
| 13 | SRN | 电流采集负端 |
| 14 | TS | 外部温度检测 |
| 15 | SCL | I2C 时钟 |
| 16 | SDA | I2C 数据 |
| 17 | INT | 中断输出(开漏) |
| 18 | WKSD | 唤醒/关机输入 |
| 19 | VDD | 内部工作电源 |
| 20 | VMCU | LDO 输出(供 MCU) |
| 21 | CHGRD | 充电器检测 |
| 22 | PDSG | 预放电栅极驱动 |
| 23 | PACK | 放电 NMOS 源极电压 |
| 24 | DSG | 放电 NMOS 栅极驱动 |
| 25 | VCM | 电荷泵供电 |
| 26 | VCP | 电荷泵输出 |
| 27 | CHG | 充电 NMOS 栅极驱动 |
| 28 | VBAT | 电池总电压检测 |
| 29 | VCC | 芯片供电 |
| 30 | VC10 | cell10 正 |
| ePAD | GNDD | 数字地(必须接地) |

## 均衡

- 硬件自主均衡 + 软件均衡(MCU 控制)两种
- 一级均衡起始点 40mV/step，二级 20mV/step
- 均衡开关阻抗、均衡超时退出等可配置

## 关键疑点（待代码地图核实）

1. **型号关系**：源码驱动名 `kc61304h`（版权 QCG R13 reference design），而本手册芯片是凯芯励 KC6310/KC6313。寄存器规格书标题写 `KC6313/KC6310`，需确认 KC61304 与 KC6310 是否同芯片不同命名，或不同型号。→ 待对比 `src_kc61304h_reg.h` 的寄存器定义。
2. 本手册 KC6310 版本 Preliminary Rev1.6（2025-12），寄存器 Rev1.3，可能与源码驱动版本不完全一致，需比对。
