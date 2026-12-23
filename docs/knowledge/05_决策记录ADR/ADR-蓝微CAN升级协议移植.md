# ADR：蓝微 CAN 升级协议移植（CanUpgradeBW）

- 日期：2026-12-21
- 状态：已实施
- 涉及文件：`Source/CanUpgradeBW.c` / `CanUpgradeBW.h`（新增）、`Source/SW_CAN_Protocol.c`、`Source/main.c`

## 背景

客户需要新增「蓝微 CAN 升级协议」升级通道，与现有升级协议（UpgradeCan.c 的 CANopen 升级、SW_CAN_Protocol.c 的 SW_OTA、AND_CAN_Protocol.c 的 EBIKE OTA）**兼容共存**。

协议源码来源：`F:\ProjDoc\XHT\工具\蓝微CAN升级协议资料\Codes\`（蓝微 `CanUpgradeBW.c/h` + `GotoBoot.c/h`，TSD 加密，已解密）。

## 决策

1. **独立新文件**移植（`CanUpgradeBW.c/h`），不融入现有文件。按帧 ID 区分升级通道，改动面小、可回退。
2. **复用 `BWCANEXTID` 宏**（SystemDefs.h:61 已定义）包裹接入代码，不新增条件编译宏，与现有 CanBW 蓝微协议风格一致。
3. **帧 ID 用蓝微默认值**：收 `0x1F7006F1` / 发 `0x1F7006F2`，与现有 `BW_ID_EXT_PC=0x1F7007F1`（二维码）不冲突。
4. **新增 ModbusCrc16**（标准 Modbus，poly 0xA001，init 0xFFFF），置于 CanUpgradeBW.c 内部 static，不污染现有代码。

## 关键符号映射（蓝微 → 当前项目）

| 蓝微符号 | 当前项目 | 说明 |
|---|---|---|
| `FLASH_BOOT_BWK = 0x2A57F814` | `FLASH_BOOT_KEY = 0x2A57F814` | **命名冲突陷阱**：当前项目 `FLASH_BOOT_BWK=0x11335577` 是另一个含义（EX_FLASH 分支）。蓝微升级要用的 0x2A57F814 对应的宏是 `FLASH_BOOT_KEY` |
| `DataFlashPowerDownSave.BootMark/UpgradeLen/UpgradeCrc` | 同名同字段 | 完全一致，映射到 boot 的 `BOOT_MARK_ADDR`(0x0801F000) 的 [0]/[4]/[8] |
| `BmsOtaState` | `EbikeOtaState` | 但 EbikeOtaState 是 SW_OTA 专用状态机，**不能碰**，已从 UpgradeBWTimeout 移除 |
| `AppUpgradeTimer` | 同名 | 由 main.c 1ms 中断统一递减（共享），蓝微协议不再重复递减 |
| `SwCrc32(crcini,buf,len)` | 同签名 3 参数 | boot 用 2 参数 `SwCrc32(buf,len)`（内部 init 0xFFFFFFFF），算法一致 |
| `HwDataUnlock/PageWriteRandom/Lock/HwClrWdt` | 同名 | 一致 |
| `UPDATE_BASE_ADDR` | `McuHal_N32L40X.h:45` | = 0x0801D000，与 boot `FLASH_CODE_ADDR` 一致 |
| `TIME_10MS_EXPORT` | 无 | 改为 main.c 10ms 派发 + `UpgradeBwTimerCallBack` |
| `ModbusCrc16` | 无 | 新增 static |

## 升级链路（完整闭环已确认）

1. APP 接收固件（`UpgradeBWMsgProcess` → `UpgradeBWPackDecode`），写到备份区 `FLASH_FW_BACKUP_ADDR = UPDATE_BASE_ADDR = 0x0801D000`。
2. `CC_UPDATE` 校验 CRC32 通过后：写 `DataFlashPowerDownSave.BootMark = FLASH_BOOT_KEY`(0x2A57F814) + UpgradeLen/Crc，调 `BootLoaderActive()`（设 RAM `BootGotoFlag=0xA478FECD`）。
3. main.c `BootCtrl()` → `BwCanBootGoto()` 检测 `IS_GOTO_BOOT_VALID()`，延时后写 `SystemData.bootMark` 并复位。
4. boot 程序（GS2475-Boot-N32L406_exFlashOTA）`Firmware_Update()` 读 `BOOT_MARK_ADDR`，识别 `FLASH_BOOT_KEY`(0x2A57F814) 分支：`SwCrc32` 校验 → 从 `FLASH_CODE_ADDR` 拷贝到 `FLASH_APP_ADDR` → 跳转。

## 接入点

- `SW_CAN_Protocol.c`：`SwCanInit()` 注册 `UpgradeBWRegister(SwTxQueue)`；`SwCanReceiveProcess()` 调 `UpgradeBWMsgProcess(SwCanRxMsgNow)`。
- `main.c`：10ms `case 4` 调 `UpgradeBwTimerCallBack(1)`；主循环调 `UpgradeBWSchedule()`。

## 超时语义适配

蓝微原 `UpgradeBWTimeout` 里 `AppUpgradeTimer--` 与当前项目 1ms 中断重复递减，已移除；`EbikeOtaState=STA_OTA_NULL` 会污染 SW_OTA 状态机，已移除。仅保留私有 `PackOutTimer` 递减（帧间超时，10ms 节拍）。
