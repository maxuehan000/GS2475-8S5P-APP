# 模块卡片 · CAN 通讯子系统

> 源码：candrv、multiCan、CanApp、CanBW、SW_CAN_Protocol、AND_CAN_Protocol、UartHostCom

## 分层架构

```
应用层：  CanApp.c（高仙 CANopen 解析/参数表） + multiCan.c（并包逻辑） + UartHostCom.c（485上位机）
协议层：  SW_CAN_Protocol.c（主CAN 客户侧） + AND_CAN_Protocol.c（副CAN 并包/ECU） + CanBW.c（蓝微厂测私有）
驱动层：  candrv.c（调度钩子 CanCtrl 10ms） + N32L40X 标准外设库
```

## 各文件职责

| 文件 | 职责 |
|---|---|
| `candrv.c` | CAN 驱动调度钩子（`CanCtrl` 10ms → `MTCanCtrl`），多包数据搬运 |
| `multiCan.c`(2317) | 多包并联核心：地址分配、广播、数据交换、MOS 协同、内阻/压差判断 |
| `CanApp.c`(2104) | 高仙 CANopen 解析 + 参数表 `CAN_DATA[]` + SDO 应答 + 状态合成 |
| `SW_CAN_Protocol.c`(1519) | 主 CAN：硬件初始化/过滤器/RX中断入队/收发调度/OTA |
| `AND_CAN_Protocol.c`(1132) | 副 CAN：并包帧收发/PGN 解析/ECU 状态 |
| `CanBW.c`(1553) | 蓝微厂测/生产私有协议（功能码 0x10~0xA0） |
| `UartHostCom.c` | 485 上位机协议（`GS_` 帧，BCM 下发/BMS 上传） |

## 关键事实

### 双 CAN 分工
- `SW_CAN_DEV`（主 CAN）：高仙 CANopen 客户协议
- `AND_CAN_DEV`（副 CAN）：并包/ECU 通讯（MUL_BAG_ENABLE 控制）

### NODE_ID 与帧 ID
- 请求帧 `0x600|node_id`，应答帧 `0x580|node_id`
- node_id=4（0x604 请求/0x584 应答），并包 node_id=9（0x609/0x58D）

### 参数表 CAN_DATA[]（0x4010~0x4069）
权威映射表，数据源示例：
- 0x4016 总压→BmsData.BatteryVoltage；0x4017 电流→BmsData.Current
- 0x4018 额定→INIT_CAP；0x4019 FCC→ActualCap；0x4020 RC→RemainCap
- 0x4021 SOC→SocAhCnt.SocDis；0x4022 SOH→SocAhCnt.Soh
- 0x4024 保护字→UartBmsProtectStatus；0x4025 告警字→UartBmsAlarmStatus
- 0x4026 BMS状态字→UartBmsStatus；0x4027 均衡字→qcgChip.cb_status

### 收发流程
- RX 中断只入队不解业务；主循环 `SwCanCtrl` 出队解析
- `CanApp_UserProtocal` 解析 SDO 命令（Data[1..2]=Index, Data[3]=SubIndex）→ 查表 → `CanApp_LoadData` 取数组装应答
- 多帧上报：SubIndex==0xFF 时 `CanApp_CurMsgNum` 递增分帧发送
- SDO 应答在 `CanApp_LoadData` 内 `CAN_TransmitMessage` 直接发出

## 与 03_协议 知识库对应

本子系统实现 `高仙CANopen通讯协议.md` 中定义的参数表/状态字：
- 0x4024 保护字、0x4025 告警字、0x4026 BMS状态字、0x4027 均衡字
- 0x4059 关机指令、0x4060 复位、0x4061 充电MOS控制、0x4062 控制ID
- 485 链路独立于 CAN（`UartHostCom.c`），数据同源
