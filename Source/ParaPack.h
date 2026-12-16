/**********************************************************************
                                                 CAN MODULE
 ***********************************************************************
 File Name: CanIf.h

 Description: This module is used to control get tx and rx application message to software buffers.

 Author                Date                      Vertion
 xxl                    2017/12/09              V1.0
***********************************************************************

***********************************************************************/
#ifndef PARAPACK_H
#define PARAPACK_H
#include "SystemDefs.h"
#include "n32l40x.h"
#include "queue.h"
#include "CanApp.h"
#include "BmsCtrl.h"

#ifdef	_PARAPACK_C_
#define			GLOBAL
#else
#define			GLOBAL	extern
#endif	

// 电池包CAN信息并包状态解析
typedef enum {
    PARALLEL_NOT_CONNECTED = 0,
    PARALLEL_CONNECTED,
    PARALLEL_MERGED,
    PARALLEL_FAULT
} ParallelState;

// 定义电池包 CAN 通讯状态结构体
typedef struct {    
union {        
	struct {            
		ParallelState can_id_1_status : 2;            
		ParallelState can_id_2_status : 2;            
		ParallelState can_id_3_status : 2;            
		ParallelState can_id_4_status : 2;        
		};        
	uint8_t status_byte;    
	};
} BatCanCommStatus;
#define CAN_ID_OFFSET(can_id) ((can_id - 1) * 2)
#define CAN_ID_MASK(can_id) (0b11 << CAN_ID_OFFSET(can_id))

// 定义并包状态
typedef enum {    
     NO_PACK_CONNECTION = 0,    
	 PACK_CONNECTED_CORRECTLY,    
	 PACK_PARALLEL_COMPLETED
} PackConState;

// 定义硬件 ID 接入状态
typedef enum {    
    PACK_1_NOT_CONNECTED = 0x00,   
	PACK_1_CONNECTED = 0x01,    
	PACK_2_NOT_CONNECTED = 0x00,    
	PACK_2_CONNECTED = 0x02,    
	PACK_3_NOT_CONNECTED = 0x00,    
	PACK_3_CONNECTED = 0x04,    
	PACK_4_NOT_CONNECTED = 0x00,    
	PACK_4_CONNECTED = 0x08,   
	PACK_1_CONNECTED_ERR = 0x10,        
	PACK_2_CONNECTED_ERR = 0x20,        
	PACK_3_CONNECTED_ERR = 0x40,       
	PACK_4_CONNECTED_ERR = 0x80	
} HardwareConState;
#if 0
// MOS状态位域定义
typedef union {
    struct {
        uint8_t discharge_mos:1;    // 低位
        uint8_t charge_mos:1;
        uint8_t pre_discharge_mos:1;
        uint8_t pre_charge_mos:1;
        uint8_t discharg_enable:1;
        uint8_t charg_enable:1;
        uint8_t para_dis_enable:1;         
		uint8_t para_chg_enable:1;
    } bits;
    uint8_t byte;
} MOSStatus;

// 电池包电池状态解析
typedef enum {
    BATTERY_NORMAL = 0,
    BATTERY_CHARGE_FAULT,
    BATTERY_DISCHARGE_FAULT,
    BATTERY_FAULT
} BatteryState;
#endif
// 并包信息组合结构体
typedef struct {
    // 基础状态信息  id:701 00 702 00
    //uint8_t life;                        //生命值 
    BatCanCommStatus  pack_con_state;    //并包状态
//    UartBmsProtectStatus_T ProtectStatus;
//	UartBmsAlarmStatus_T  AlarmStatus;
    UartBmsStatus_T mos_status;         // 电池状态
    int32_t Current;                    // 电流   //mA 负放电正充电    
    // 并包参数信息  id:701 01 702 01
    uint8_t  pack_con_Sta;            //BIT0:关机请求，1关机，2深度欠压，3欠压,4停止 CAN
    uint16_t total_voltage;           // 总电压
    uint16_t max_discharge_current;   // 最大允许放电电流 //10mA 0.01A
    uint16_t max_charge_current;      // 最大允许充电电流 //10mA 0.01A
    //uint16_t max_charge_vol;          // 最大允许充电电压  
    // id:701 02 702 02
    uint8_t soc;                     // 1%单位
    uint8_t soh;                     // 1%单位  
    //_BMS_MODE_T BmsMode;              //电池状态
	  uint8_t BmsMode;
    uint32_t remaining_capacity;      // 剩余容量
	//uint32_t rated_capacity;          // 额定容量
	// id:701 03 702 03
    //uint32_t full_charge_capacity;    // 满充容量
} BatteryPack;
#define MAX_PACKAGES  2
// 组合数组（最大4包）
MainDef BatteryPack combined_batteries[MAX_PACKAGES];
MainDef uint8_t BMS_Can_Id;
MainDef uint8_t parallel_logo;       ////1有并包0单包模式
MainDef HardwareConState hardware_id;      //硬件ID识别并包状态
MainDef uint8_t hd_connected_num;          //硬件检测到并包数
MainDef BatCanCommStatus parallel_states;   //CAN信息连接状态 
MainDef uint16_t can_rx_cnt[MAX_PACKAGES][4];
MainDef uint16_t can_rx_eor_cnt;
MainDef uint16_t mcu_can_rx_eor_cnt;

//MainDef MOSStatus para_mos_states;          //并包MOS状态请求

extern void handle_can_Para_frame(CanRxMessage * RxMsgPtr);
extern void para_handle(void);


#undef GLOBAL
#endif /* CANIF_H */

