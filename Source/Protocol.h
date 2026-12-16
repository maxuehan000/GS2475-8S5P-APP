/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : Protocol.h
  Version       : Initial Draft
  Author        : 2615E
  Created       : 2023/3/1
  Last Modified :
  Description   : 
  Function List :
  History       :
  1.Date        : 2023/3/1
    Author      : 2615E
    Modification: Created file

*******************************************************************************/


#ifndef __PROTOCOL_H__
#define __PROTOCOL_H__
#include "n32l40x.h"
#include "SystemDefs.h"


#ifdef __MAIN_DEF__
	#define MainDef
#else
	#define MainDef extern
#endif


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

typedef enum
{
	PROTOCOL_NONE,      // 派能协议
	PROTOCOL_PAINENG,      // 派能协议
	PROTOCOL_NUM
}_PROTOCOL_TYPR_T;


/*******************************************************************************/
/* CAN 结构 */
typedef struct
{    
    uint32_t StdId;
    uint32_t ExtId;
    uint8_t IDE;
    uint8_t RTR;
    uint8_t DLC;
}_CAN_TX_MAS_T;



/*******************************************************************************/
#define PAINENG_MASTER_ID305        0x305   // 派能协议ID

#define PAINENG_SLAVE_ID359         0x359   // 派能协议BMS-ID
#define PAINENG_SLAVE_ID351         0x351   // 派能协议BMS-ID
#define PAINENG_SLAVE_ID355         0x355   // 派能协议BMS-ID
#define PAINENG_SLAVE_ID356         0x356   // 派能协议BMS-ID
#define PAINENG_SLAVE_ID35C         0x35C   // 派能协议BMS-ID
#define PAINENG_SLAVE_ID35E         0x35E   // 派能协议BMS-ID
#define PAINENG_SLAVE_NUM           6       // 派能协议BMS-ID数量


MainDef const _CAN_TX_MAS_T CanTxMas[] = 
{
    {PAINENG_SLAVE_ID359, 0x00,CAN_Standard_Id, CAN_RTRQ_Data, 0x08},
    {PAINENG_SLAVE_ID351, 0x00,CAN_Standard_Id, CAN_RTRQ_Data, 0x08},
    {PAINENG_SLAVE_ID355, 0x00,CAN_Standard_Id, CAN_RTRQ_Data, 0x08},
    {PAINENG_SLAVE_ID356, 0x00,CAN_Standard_Id, CAN_RTRQ_Data, 0x08},
    {PAINENG_SLAVE_ID35C, 0x00,CAN_Standard_Id, CAN_RTRQ_Data, 0x08},
    {PAINENG_SLAVE_ID35E, 0x00,CAN_Standard_Id, CAN_RTRQ_Data, 0x08},
};






#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __PROTOCOL_H__ */


/************************ (C) Blueway Electronics Co. *****END OF FILE*********/



