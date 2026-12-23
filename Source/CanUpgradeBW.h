#ifndef __CAN_UPGRADE_BW_H__
#define __CAN_UPGRADE_BW_H__

#define CAN_2_EXT

#ifdef CAN_2_STAND
#define CAN_BWU_RX_ID      0x6F1
#define CAN_BWU_TX_ID      0x6F2
#elif defined CAN_2_EXT
#define CAN_BWU_RX_ID      0x1F7006F1UL
#define CAN_BWU_TX_ID      0x1F7006F2UL
#endif

#define BMS_UPGRADE_ADDR   0x01

#define FLASH_FW_BACKUP_ADDR		UPDATE_BASE_ADDR

#define FW_UPGRADE_OUT_TIME        (10000)   /* unit:1ms, decremented in main.c 1ms IRQ (10s) */
#define PACK_OUT_TIME              (200/TIMEBASE_LOOP)


extern void UpgradeBWSchedule(void);

extern void UpgradeBWMsgProcess(CanRxMessage RxMsg);

extern void UpgradeBWRegister(queue TxQueue);

extern void UpgradeBwTimerCallBack(u8 ticks);

#endif
