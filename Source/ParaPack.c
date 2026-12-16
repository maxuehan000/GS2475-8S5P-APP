/**********************************************************************
                                                 CAN MODULE
 ***********************************************************************
 File Name: CanApp.c

 Description: This module is used to control get tx and rx application message to software buffers.

 Author                Date                      Vertion            Change
 xxl                    2017/12/11              V1.0               Create.
 xxl                    2018/02/24              V2.0               Allocate soft buffer for each tx mailbox.
***********************************************************************

***********************************************************************/
#define  _PARAPACK_C_

#include "ParaPack.h"
#include "SW_CAN_Protocol.h"
#include "dataflash.h"
#include "SocCalc.h"
#include "AfeFunctional.h"
#include "gotoboot.h"
#include "BmsCtrl.h"
#include "SystemDefs.h"
#include "Event.h"
#include "n32l40x.h"
#include "AdcConvert.h"
#include "Charge.h"
#include "Discharge.h"
#ifdef PARA_PACK_ON
// 设置指定 CAN ID 的通讯状态
static void set_can_id_status(BatCanCommStatus *status, uint8_t can_id, ParallelState state) 
{    
// 检查 CAN ID 是否有效    
   if (can_id < 1 || can_id > MAX_PACKAGES) 
	{        
	   return; // 忽略无效的 CAN ID   
	}   
// 清除原有状态    
    status->status_byte &= ~CAN_ID_MASK(can_id);    
// 设置新状态    
    status->status_byte |= (state << CAN_ID_OFFSET(can_id));
}
// 获取指定 CAN ID 的通讯状态
static ParallelState get_can_id_status(BatCanCommStatus status, uint8_t can_id) 
{    
// 检查 CAN ID 是否有效    
   if (can_id < 1 || can_id > MAX_PACKAGES) 
	{       
	   return PARALLEL_NOT_CONNECTED; 
// 返回默认状态    
    }   
// 提取指定 CAN ID 的状态    
    return (ParallelState)((status.status_byte >> CAN_ID_OFFSET(can_id)) & 0b11);
}
// 初始化所有 CAN ID 的通讯状态
static void reset_can_comm_status(BatCanCommStatus *status) 
{    
// 初始化为全 0（PARALLEL_NOT_CONNECTED）   
  status->status_byte = 0;
}
uint8_t para_id;
uint8_t para_merged;
uint16_t voltage_test;
// hardware ID检测函数 100mS调用一次
void hardware_id_detection(void) 
{
    uint16_t id_voltage = (u32)(AdcConvertedValue[ADC_INDEX_V_ID_PWR])*3300/(u32)4096;//4//voltage_test;
	static uint8_t count[6];
	HardwareConState hard_id;

    if (id_voltage >= 3100)          //单包 Can_Id=0
	{
        count[0]++;
        if (count[0] >= 3) 
		{
            BMS_Can_Id = 0;
			parallel_logo = 2;
			count[0] = 3;
			hard_id = PACK_1_NOT_CONNECTED;
			hd_connected_num = 0;
            for (uint8_t i = 1; i < 6; i++) count[i] = 0;
        }
    }
    else if (id_voltage >= 1480 && id_voltage < 1670) //单包 Can_Id=1 1
	{
        count[1]++;
        if (count[1] >= 3) 
		{
            BMS_Can_Id = 1;
			parallel_logo = 1;
			count[1] = 3;
			hard_id = PACK_1_CONNECTED;
            hd_connected_num = 1;
            for (uint8_t i = 0; i < 6; i++) if (i != 1) count[i] = 0;
        }
    }
    else if (id_voltage >= 1890 && id_voltage <2090) //单包 Can_Id=1 2
	{
        count[2]++;
        if (count[2] >= 3) 
		{
            BMS_Can_Id = 1;
			parallel_logo = 1;
			count[2] = 3;
			hard_id = PACK_1_CONNECTED;
            hd_connected_num = 1;
            for (uint8_t i = 0; i < 6; i++) if (i != 2) count[i] = 0;
        }
    }	
    else if (id_voltage >= 1290 && id_voltage < 1470) //双包 Can_Id=1 PACK2并入
	{
        count[3]++;
        if (count[3] >= 3) 
		{
            BMS_Can_Id = 1;
			parallel_logo = 1;
			count[3] = 3;
			hard_id = PACK_1_CONNECTED;
			hard_id	|=PACK_2_CONNECTED;
            hd_connected_num = 2;
            for (uint8_t i = 0; i < 6; i++) if (i != 3) count[i] = 0;
        }
    }
    else if (id_voltage >= 1680 && id_voltage < 1880) //双包 Can_Id=2 PACK1并入
	{
        count[4]++;
        if (count[4] >= 3) 
		{
            BMS_Can_Id = 2;
			parallel_logo = 1;
			count[4] = 3;
			hard_id = PACK_1_CONNECTED;
			hard_id	|=PACK_2_CONNECTED;
            hd_connected_num = 2;
            for (uint8_t i = 0; i < 6; i++) if (i != 4) count[i] = 0;
        }
    }
    // 处理其他电压（清除条件）
    else 
	{
        count[5]++;
        if (count[5] >= 3) 
		{
            BMS_Can_Id = 0;
			parallel_logo = 0;
			count[5] = 3;
            hard_id = PACK_1_NOT_CONNECTED;
            hd_connected_num = 0;
            for (uint8_t i = 0; i < 5; i++) count[i] = 0;
        }
    }
	if(BMS_Can_Id>0 && BMS_Can_Id<=MAX_PACKAGES && parallel_logo==1)
	{
	    hardware_id = hard_id;
	}
	else
	{
	   if(hardware_id != PACK_1_NOT_CONNECTED)
	   {
	       // BMS_Can_Id 无效，设置对应状态
	       for(uint8_t i=0;i<MAX_PACKAGES;i++) 
           {
			  memset((unsigned char *)&combined_batteries[i], 0, sizeof(combined_batteries));	
           }
		   reset_can_comm_status(&parallel_states);
		   hardware_id = PACK_1_NOT_CONNECTED;
	   }
	}
}    

void handle_can_Para_frame(CanRxMessage *RxMsgPtr) 
{
    if (RxMsgPtr == NULL) {
        return;
    }
	if(BMS_Can_Id<1 || BMS_Can_Id>MAX_PACKAGES){
       return;
	}
		
    //static uint8_t count[MAX_PACKAGES] = {0};
    uint8_t can_rx_id = RxMsgPtr->StdId & 0x07F;
    uint8_t can_rx_num = RxMsgPtr->Data[0];//(RxMsgPtr->StdId >> 4) & 0x0F;
//    uint8_t i;
		
//    uint8_t bms_index = BMS_Can_Id - 1;

    // 检查 can_rx_id 有效性
    if (can_rx_id < 1 || can_rx_id > MAX_PACKAGES||parallel_logo!=1) 
	{
       /*set_can_id_status(&parallel_states, bms_index+1, PARALLEL_FAULT);   //本包CAN ID冲突
		can_rx_eor_cnt = 0;
        for(i=0;i<MAX_PACKAGES;i++) {
			count[i] = 0;
        }*/	
        return;
    }
    uint8_t rx_index = can_rx_id - 1;

    if (can_rx_id != BMS_Can_Id) 
	{
        switch (can_rx_num) 
		{
            case 0: 
			{
				can_rx_cnt[rx_index][0] = 0;
                //count[rx_index] = (count[rx_index] < 3) ? count[rx_index] + 1 : 3;
			    //if (count[rx_index] >= 3) 
				{
                    //set_can_id_status(&parallel_states, can_rx_id, PARALLEL_CONNECTED);  //其它地址的CAN ID正确接入
					combined_batteries[rx_index].pack_con_state.status_byte = RxMsgPtr->Data[1];
					combined_batteries[rx_index].mos_status.Flag = ((uint16_t)RxMsgPtr->Data[3]<<8)+RxMsgPtr->Data[2];
					combined_batteries[rx_index].Current = ((uint32_t)RxMsgPtr->Data[7]<<24)+((uint32_t)RxMsgPtr->Data[6]<<16)+((uint32_t)RxMsgPtr->Data[5]<<8)+((uint32_t)RxMsgPtr->Data[4]);
                }
                break;
            }
            case 1: // 处理其他 can_rx_num...
            {
				can_rx_cnt[rx_index][1] = 0;
				combined_batteries[rx_index].pack_con_Sta = RxMsgPtr->Data[1];
				combined_batteries[rx_index].total_voltage = ((uint16_t)RxMsgPtr->Data[3]<<8)+RxMsgPtr->Data[2];
			    combined_batteries[rx_index].max_discharge_current = ((uint16_t)RxMsgPtr->Data[5]<<8)+RxMsgPtr->Data[4];
				combined_batteries[rx_index].max_charge_current = ((uint16_t)RxMsgPtr->Data[7]<<8)+RxMsgPtr->Data[6];
				break;
            }
            case 2: // 处理其他 can_rx_num...
            { 
				can_rx_cnt[rx_index][2] = 0;
				set_can_id_status(&parallel_states, can_rx_id, PARALLEL_CONNECTED);  //其它地址的CAN ID正确接入
				combined_batteries[rx_index].soc = RxMsgPtr->Data[1];
				combined_batteries[rx_index].soh = RxMsgPtr->Data[2];				
				combined_batteries[rx_index].BmsMode = RxMsgPtr->Data[3];//(_BMS_MODE_T)RxMsgPtr->Data[3];
				combined_batteries[rx_index].remaining_capacity = ((uint32_t)RxMsgPtr->Data[7]<<24)+((uint32_t)RxMsgPtr->Data[6]<<16)+((uint32_t)RxMsgPtr->Data[5]<<8)+((uint32_t)RxMsgPtr->Data[4]);				
				break;
            }
            /*case 3: // 处理其他 can_rx_num...
            {
				can_rx_cnt[rx_index][3] = 0;
			    combined_batteries[rx_index].full_charge_capacity = ((uint32_t)RxMsgPtr->Data[3]<<24)+((uint32_t)RxMsgPtr->Data[2]<<16)+((uint32_t)RxMsgPtr->Data[1]<<8)+((uint32_t)RxMsgPtr->Data[0]);
				combined_batteries[rx_index].remaining_capacity = ((uint32_t)RxMsgPtr->Data[7]<<24)+((uint32_t)RxMsgPtr->Data[6]<<16)+((uint32_t)RxMsgPtr->Data[5]<<8)+((uint32_t)RxMsgPtr->Data[4]);
				break;
            }*/			
			default: break;
        }
    } 
	else 
	{
        /*for(i=0;i<MAX_PACKAGES;i++) {
			count[i] = 0;
        }	
        set_can_id_status(&parallel_states, bms_index + 1, PARALLEL_FAULT); //本包CAN ID冲突
		can_rx_eor_cnt = 0;*/
    }
}
//并包定时每50mS轮询发送ID=0X70x,ID=0X71x,ID=0X72x,ID=0X73x,ID=0X74x共5帧信息X是ID地址
void para_can_LoadData(void)
{
    if(BMS_Can_Id > 0 && BMS_Can_Id <= MAX_PACKAGES && parallel_logo==1)
    {
	   if((PARALLEL_NOT_CONNECTED != get_can_id_status(combined_batteries[BMS_Can_Id-1].pack_con_state, BMS_Can_Id))
         && (combined_batteries[BMS_Can_Id-1].pack_con_Sta & 0x10) == 0x00)
	   {
			CanTxMessage TxMsg;
			static uint8_t id_num=0;
			// 初始化 CanTxMessage 结构体	
			TxMsg.StdId = 0x700U;
			TxMsg.StdId |= BMS_Can_Id;
			TxMsg.IDE = CAN_ID_STD;
			TxMsg.DLC = 8U;
			TxMsg.RTR   = CAN_RTRQ_DATA;
            for (uint8_t i = 0; i < 8; i++)            
			{			
			TxMsg.Data[i] = 0U;
            }
			// 根据 id_num 填充 Data 数组
		   switch(id_num)
		   {
			  case 0U:
				TxMsg.Data[0] = id_num;
				TxMsg.Data[1] = combined_batteries[BMS_Can_Id-1].pack_con_state.status_byte;
				combined_batteries[BMS_Can_Id-1].mos_status.Flag = UartBmsStatus.Flag;
				TxMsg.Data[2] = (uint8_t)(UartBmsStatus.Flag>>0);
				TxMsg.Data[3] = (uint8_t)(UartBmsStatus.Flag>>8);
				combined_batteries[BMS_Can_Id-1].Current = BmsData.Current;
				TxMsg.Data[4] = (uint8_t)(BmsData.Current>>0);
				TxMsg.Data[5] = (uint8_t)(BmsData.Current>>8);
				TxMsg.Data[6] = (uint8_t)(BmsData.Current>>16);				
				TxMsg.Data[7] = (uint8_t)(BmsData.Current>>24);		
				break;	
			  case 1U:
                TxMsg.Data[0] = id_num;
				TxMsg.Data[1] = combined_batteries[BMS_Can_Id-1].pack_con_Sta;
				combined_batteries[BMS_Can_Id-1].total_voltage = BmsData.BatteryVoltage;
				TxMsg.Data[2] = (uint8_t)(BmsData.BatteryVoltage>>0);//电池总压
				TxMsg.Data[3] = (uint8_t)(BmsData.BatteryVoltage>>8);//电池总压
			  	combined_batteries[BMS_Can_Id-1].max_discharge_current = BmsData.LmtDisCur;
				combined_batteries[BMS_Can_Id-1].max_charge_current = BmsData.LmtChgCur;
//				combined_batteries[BMS_Can_Id-1].max_charge_vol = BmsData.LmtChgVolt;
				TxMsg.Data[4] = (uint8_t)(BmsData.LmtDisCur>>0);
				TxMsg.Data[5] = (uint8_t)(BmsData.LmtDisCur>>8);
				TxMsg.Data[6] = (uint8_t)(BmsData.LmtChgCur>>0);
				TxMsg.Data[7] = (uint8_t)(BmsData.LmtChgCur>>8);				  								
				break;	
			  case 2U:
			  	TxMsg.Data[0] = id_num;
			  	combined_batteries[BMS_Can_Id-1].soc = SocAhCnt.SocDis;//
				TxMsg.Data[1] = (uint8_t)(SocAhCnt.SocDis>>0);
				combined_batteries[BMS_Can_Id-1].soh = SocAhCnt.Soh;//
				TxMsg.Data[2] = (uint8_t)(SocAhCnt.Soh>>0);//
				combined_batteries[BMS_Can_Id-1].BmsMode = (_BMS_MODE_T)BmsGetMode()|para_merged<<4|ParaData.BmsMode<<7;
		        TxMsg.Data[3] = (uint8_t)BmsGetMode()|para_merged<<4|ParaData.BmsMode<<7;	
				combined_batteries[BMS_Can_Id-1].remaining_capacity = SocDataStore.RemainCap;			  	
				TxMsg.Data[4] = (uint8_t)(SocDataStore.RemainCap>>0);
				TxMsg.Data[5] = (uint8_t)(SocDataStore.RemainCap>>8);
				TxMsg.Data[6] = (uint8_t)(SocDataStore.RemainCap>>16);
				TxMsg.Data[7] = (uint8_t)(SocDataStore.RemainCap>>24);				
				break;				
			  /*case 3U:
			  	combined_batteries[BMS_Can_Id-1].full_charge_capacity = SocDataStore.ActualCap;
				combined_batteries[BMS_Can_Id-1].remaining_capacity = SocDataStore.RemainCap;			  	
				TxMsg.Data[0] = (uint8_t)(SocDataStore.ActualCap>>0);
				TxMsg.Data[1] = (uint8_t)(SocDataStore.ActualCap>>8);
				TxMsg.Data[2] = (uint8_t)(SocDataStore.ActualCap>>16);
				TxMsg.Data[3] = (uint8_t)(SocDataStore.ActualCap>>24);
				TxMsg.Data[4] = (uint8_t)(SocDataStore.RemainCap>>0);
				TxMsg.Data[5] = (uint8_t)(SocDataStore.RemainCap>>8);
				TxMsg.Data[6] = (uint8_t)(SocDataStore.RemainCap>>16);
				TxMsg.Data[7] = (uint8_t)(SocDataStore.RemainCap>>24);
				break;*/				
			  default:break;
		   }
		   //TxMsg.StdId |= id_num<<4;
           CAN_TransmitMessage(SW_CAN_DEV, &TxMsg);
		   id_num++;
		   if(id_num>=3)
		   	id_num=0;
		
	   }
    }

}

//更新电池包并包状态：（由硬件ID和CAN信息）
void para_states_load(void)
{
    uint8_t i;
	if(mcu_can_rx_eor_cnt<100)
	  mcu_can_rx_eor_cnt++;	
	if (BMS_Can_Id > 0 && BMS_Can_Id <= MAX_PACKAGES) 
	{		   
        for(i=0;i<MAX_PACKAGES;i++)
	    {
	        //超时处理
	        if(i != (BMS_Can_Id-1))
	        {
	            for(uint8_t j=0;j<3;j++)
	            {
	                can_rx_cnt[i][j]++;
					if(can_rx_cnt[i][j]>50)      //100ms*50=5S
					{
					   can_rx_cnt[i][j] = 50;
					   if(((hardware_id>>i) & 0x01) == 0x01)
					   {
					      set_can_id_status(&parallel_states, i+1, PARALLEL_FAULT);
					   }
					   else
					   {
						  if(PARALLEL_CONNECTED==get_can_id_status(parallel_states, i+1))
		                     set_can_id_status(&parallel_states, i+1, PARALLEL_NOT_CONNECTED);
					   }
					}
	            }
	         }
			//硬件ID接入且CAN ID正确接入则并包正确接入
			if((((hardware_id>>i) & 0x01) == 0x01)       
			 &&(PARALLEL_CONNECTED == get_can_id_status(parallel_states, i+1)))	
			{
			    if(PARALLEL_NOT_CONNECTED == get_can_id_status(combined_batteries[BMS_Can_Id-1].pack_con_state, i+1))
			      set_can_id_status(&combined_batteries[BMS_Can_Id-1].pack_con_state, i+1, PARALLEL_CONNECTED);
			}
			else
			{
			    set_can_id_status(&combined_batteries[BMS_Can_Id-1].pack_con_state, i+1, PARALLEL_NOT_CONNECTED);
				memset((unsigned char *)&combined_batteries[i], 0, sizeof(combined_batteries[i]));
			}
	   }
   }
   //本包CAN ID与收到ID不冲突则且硬件并包模式本包CAN ID正确接入
   if(parallel_logo==1 && BMS_Can_Id > 0 && BMS_Can_Id <= MAX_PACKAGES)
   {		
		can_rx_eor_cnt++;
		if(can_rx_eor_cnt>2)      //100ms*20=2S
		{
		   can_rx_eor_cnt = 2;
		   if(PARALLEL_CONNECTED!=get_can_id_status(parallel_states, BMS_Can_Id))
	         set_can_id_status(&parallel_states, BMS_Can_Id, PARALLEL_CONNECTED);
		}
   	}
    else
	{
		if(can_rx_eor_cnt==0)      //100ms*20=2S
		{
		   can_rx_eor_cnt = 0;
		   if(PARALLEL_NOT_CONNECTED!=get_can_id_status(parallel_states, BMS_Can_Id))
	         set_can_id_status(&parallel_states, BMS_Can_Id, PARALLEL_NOT_CONNECTED);
		}
		else
		{
		   can_rx_eor_cnt--;
		}
	}

}
#if 0
// 检查所有电池包的 MOS 状态标志是否为 0x30
uint8_t check_all_mos_status_flags() 
{    
   for (uint8_t i= 0; i < MAX_PACKAGES; i++) 
   {       
   	  if ((combined_batteries[i].mos_status.Flag & 0x0C0) != 0x0C0) 
	  {            
	     return 0;        
	  }    
   }    
   return 1;
}
// 检查所有电池包之间的电压差是否在 1000mV 以内
uint8_t check_all_voltage_differences() 
{    
    for (uint8_t i = 0; i < MAX_PACKAGES; i++) 
	{        
	   for (uint8_t j = i + 1; j < MAX_PACKAGES; j++) 
		{            
		   if (!(((combined_batteries[i].total_voltage + 1000) > combined_batteries[j].total_voltage) 
			&&((combined_batteries[j].total_voltage + 1000) > combined_batteries[i].total_voltage)))
			{                
			  return 0;            
			}        
		}    
	}    
return 1;
}
// 检查是否处于充电状态
uint8_t handle_charging_condition() 
{    
    for (uint8_t i = 0; i < MAX_PACKAGES; i++) 
	{        
	if (combined_batteries[i].mos_status.Chging) 
		{            
		  return 1;        
		}    
	}    
   return BatStatus.Bit.ChgIN;
}
// 充电中处理逻辑
void handle_charging() 
{    
   uint8_t is_charging = 0;    
    for (uint8_t i = 0; i < MAX_PACKAGES; i++) 
	{        
	    if (combined_batteries[i].mos_status.Chging) 
		{            
		is_charging = 1;            
		break;        
		}    
	}    
    if (is_charging || BatStatus.Bit.ChgIN) 
	{        
	    for (uint8_t i = 0; i < MAX_PACKAGES; i++) 
		{            
		    if (BMS_Can_Id == i + 1) 
			{                
			uint8_t max_voltage_index = 0;                
			for (uint8_t j = 0; j < MAX_PACKAGES; j++) 
			{                    
				if (combined_batteries[j].total_voltage > combined_batteries[max_voltage_index].total_voltage) 
					{                       
					max_voltage_index = j;                    
					}               
			}                
			if (i == max_voltage_index) 
			{                    
				UartBmsStatus.ParaDchenable = 0;                    
				UartBmsStatus.ParaChgenable = 1;                
			} 
			else
			{                    
				UartBmsStatus.ParaDchenable = 1;                    
				UartBmsStatus.ParaChgenable = 1;                
			}                
			break;            
			}        
		}    
	}
}
// 非充电中处理逻辑
void handle_non_charging() 
{    
    for (uint8_t i = 0; i < MAX_PACKAGES; i++) 
	{        
	   if (BMS_Can_Id == i + 1) 
		{            
			uint8_t max_voltage_index = 0;            
			for (uint8_t j = 0; j < MAX_PACKAGES; j++) 
			{                
			   if (combined_batteries[j].total_voltage > combined_batteries[max_voltage_index].total_voltage) 
				{                    
				max_voltage_index = j;                
				}            
			}            
		   if (i == max_voltage_index) 
			{                
			UartBmsStatus.ParaDchenable = 1;                
			UartBmsStatus.ParaChgenable = 1;            
			} 
		    else 
			{                
			UartBmsStatus.ParaDchenable = 1;                
			UartBmsStatus.ParaChgenable = 0;            
			}            
			break;        
		}    
	}
}

void para_Process_handle(void) 
{    
	if (PARALLEL_MERGED != get_can_id_status(combined_batteries[BMS_Can_Id - 1].pack_con_state, BMS_Can_Id)) 
	{        
		if (check_all_mos_status_flags()) 
		{            
			if (check_all_voltage_differences()) 
			{                
				UartBmsStatus.ParaDchenable = 1;                
				UartBmsStatus.ParaChgenable = 1;                
				set_can_id_status(&combined_batteries[BMS_Can_Id - 1].pack_con_state, BMS_Can_Id, PARALLEL_MERGED);            
			}             
			// 充电中            
			else if (handle_charging_condition()) 
			{                
				handle_charging();            
			}             
			// 不在充电中            
			else 
			{                
				handle_non_charging();            
			}        
		}    
	} 
	else 
	{        
		// 可以在这里添加处理逻辑    
	}
}
#endif
void para_Process_handle(void)
{
   static uint8_t count[6];
   
  if(((combined_batteries[0].mos_status.Flag & 0x0C0)==0x0C0)
  	&&((combined_batteries[1].mos_status.Flag & 0x0C0)==0x0C0))
  	{
  	    if(para_merged == 0)
  	    {
	  	  //电压接近
	  	   if(((combined_batteries[0].total_voltage + 500) > combined_batteries[1].total_voltage)
		   	&&((combined_batteries[1].total_voltage + 500) > combined_batteries[0].total_voltage)
		   	&&combined_batteries[0].total_voltage>8000)
		   {
		       UartBmsStatus.ParaDchenable = 1;
		       UartBmsStatus.ParaChgenable = 1;
			   para_merged = 1;
			   count[0] = 0;
		   } 
		    //充电中
		   else if(ParaData.BmsMode)
		   {
		       count[1] = 0;
		       if(combined_batteries[BMS_Can_Id-1].total_voltage > combined_batteries[para_id].total_voltage
						 &&combined_batteries[para_id].total_voltage>8000)
		       { 
		           //当前包高压包	           
		           UartBmsStatus.ParaDchenable = 0;
		           UartBmsStatus.ParaChgenable = 1; 
				   para_merged = 2;
			   }
			   else
			   {
			      if(combined_batteries[BMS_Can_Id-1].total_voltage < combined_batteries[para_id].total_voltage
					&& combined_batteries[BMS_Can_Id-1].total_voltage>8000)
			      {			   
				       //当前包低压包		       
				       UartBmsStatus.ParaDchenable = 1;
				       UartBmsStatus.ParaChgenable = 1;
					   para_merged = 3; 
			      }
			   }
		   }
		   //不在充电中
		   else
		   {
		       count[2] = 0;
		       if(combined_batteries[BMS_Can_Id-1].total_voltage > combined_batteries[para_id].total_voltage
						 && combined_batteries[para_id].total_voltage>8000)
		       { 
		           //当前包高压包
			       UartBmsStatus.ParaDchenable = 1;
			       UartBmsStatus.ParaChgenable = 1;
				   para_merged = 4;
			   }
			   else
			   {
			      if(combined_batteries[BMS_Can_Id-1].total_voltage < combined_batteries[para_id].total_voltage
					&& combined_batteries[BMS_Can_Id-1].total_voltage>8000)
			      {
					  //当前包低压包		       
				       UartBmsStatus.ParaDchenable = 1;
				       UartBmsStatus.ParaChgenable = 0; 
					   para_merged = 5;
			      }
			   }	       
		   }	   
  	    }
		else if(para_merged == 1)
		{
	  	   if(((combined_batteries[0].total_voltage + 500) < combined_batteries[1].total_voltage)
		   	||((combined_batteries[1].total_voltage + 500) < combined_batteries[0].total_voltage))
	  	   	{
	  	   	   if(count[0]>=20)
	  	   	   {
	  	   	       para_merged = 0;
	  	   	   }
			   else
			   {
			      count[0]++;
			   }
	  	   	}
		    else{
               count[0] = 0;
			}
		}
		else if(para_merged == 2||para_merged == 3)
		{
		   if(!ParaData.BmsMode)
		   {
		       para_merged = 0;
		   }
		   else
		   {
		  	   if((((combined_batteries[0].total_voltage + 500) > combined_batteries[1].total_voltage)
			   	&&((combined_batteries[1].total_voltage + 500) > combined_batteries[0].total_voltage)
			   	&& combined_batteries[BMS_Can_Id-1].total_voltage>8000)
			   	|| (combined_batteries[BMS_Can_Id-1].total_voltage < combined_batteries[para_id].total_voltage
			   	   && combined_batteries[BMS_Can_Id-1].total_voltage>8000 && para_merged == 2)) 
			   {
			       if(count[1]>=20)
			       {
				   	  count[1] = 20;
					  count[0] = 0;
			          UartBmsStatus.ParaDchenable = 1;
			          UartBmsStatus.ParaChgenable = 1;
				      para_merged = 1;
			       	}
				   else{
				   	  count[1]++;
				   	}
			   }
			   else{
                   count[1] = 0;
			   }
		   }
		}
		else if(para_merged == 4||para_merged == 5)
		{
		   if(ParaData.BmsMode)
		   {
		       para_merged = 0;
		   }
		   else
		   {
		  	   if((((combined_batteries[0].total_voltage + 500) > combined_batteries[1].total_voltage)
			   	&&((combined_batteries[1].total_voltage + 500) > combined_batteries[0].total_voltage)
			   	&& combined_batteries[para_id].total_voltage > 8000)
                || (combined_batteries[BMS_Can_Id-1].total_voltage > combined_batteries[para_id].total_voltage
                   && combined_batteries[para_id].total_voltage > 8000 && para_merged == 5))
			   {
			       if(count[2]>=20)
			       {
				   	  count[2] = 20;
					  count[0] = 0;
			          UartBmsStatus.ParaDchenable = 1;
			          UartBmsStatus.ParaChgenable = 1;
				      para_merged = 1;
			       	}
				   else{
				   	  count[2]++;
				   	}				   
			   }
			   else{
                  count[2] = 0;
			   }
		   }
		}		
  	}
    else 
    {
	    para_merged = 0;  
		if((combined_batteries[BMS_Can_Id-1].mos_status.Flag & 0x0C0)==0x00)
		{
	       //UartBmsStatus.ParaDchenable = 0;
	       //UartBmsStatus.ParaChgenable = 0;	    
		}  
	    //另外包故障，本包单独可工作
	    else if((combined_batteries[para_id].mos_status.Flag & 0x0C0)==0x00)
		{
		   if(BmsIsShutdown()==0)
	       {
	           UartBmsStatus.ParaDchenable = 1;
	           UartBmsStatus.ParaChgenable = 1;
		   }   
		}
		else if(((combined_batteries[BMS_Can_Id-1].mos_status.Flag & 0x0C0)==0x0C0)
	           &&(combined_batteries[para_id].mos_status.Chgenable == 0)
	           &&(combined_batteries[para_id].mos_status.Dchenable == 1))
		{
		    UartBmsStatus.ParaDchenable = 1;
		    //充电中
		   if(ParaData.BmsMode)
		   {
		       UartBmsStatus.ParaChgenable = 1;
		   }
		   else
		   {
	          UartBmsStatus.ParaChgenable = 0;
		   }
		}
		else if(((combined_batteries[BMS_Can_Id-1].mos_status.Flag & 0x0C0)==0x0C0)
	           &&(combined_batteries[para_id].mos_status.Chgenable == 1)
	           &&(combined_batteries[para_id].mos_status.Dchenable == 0))
		{
	       UartBmsStatus.ParaDchenable = 1;
	       UartBmsStatus.ParaChgenable = 1;	
		}
		else if(((combined_batteries[para_id].mos_status.Flag & 0x0C0)==0x0C0)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Chgenable == 1)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Dchenable == 0))
		{
		   UartBmsStatus.ParaDchenable = 0;
		    //充电中
		   if(ParaData.BmsMode)
		   {
		       UartBmsStatus.ParaChgenable = 1;
		   }
		   else
		   {
	          UartBmsStatus.ParaChgenable = 0;
#ifdef PARA_UV_CFET_MOS_ON				 
			  if(BatStatus.Bit.DisDeepUV)
			  {
			     CFET_MOS_Ctrl(1);
				 if(BmsGetMode()==BMS_MODE_CHG)
				 {
				    DFET_MOS_Ctrl(1);
				 } 
				 else
				 {
				    DFET_MOS_Ctrl(0);
				 }	
			  }
#endif				 
		   }	   
		}
		else if(((combined_batteries[para_id].mos_status.Flag & 0x0C0)==0x0C0)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Chgenable == 0)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Dchenable == 1))
		{
	       UartBmsStatus.ParaDchenable = 1;
	       UartBmsStatus.ParaChgenable = 0;	
		}
		else if((combined_batteries[para_id].mos_status.Chgenable == 1)
			   &&(combined_batteries[para_id].mos_status.Dchenable == 0)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Chgenable == 1)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Dchenable == 0))
		{
	       UartBmsStatus.ParaDchenable = 0;
	       UartBmsStatus.ParaChgenable = 1;	
		}
		else if((combined_batteries[para_id].mos_status.Chgenable == 0)
			   &&(combined_batteries[para_id].mos_status.Dchenable == 1)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Chgenable == 0)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Dchenable == 1))
		{
	       UartBmsStatus.ParaDchenable = 1;
	       UartBmsStatus.ParaChgenable = 0;	
		}
		else if((combined_batteries[para_id].mos_status.Chgenable == 1)
			   &&(combined_batteries[para_id].mos_status.Dchenable == 0)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Chgenable == 0)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Dchenable == 1))
		{
	       UartBmsStatus.ParaChgenable = 0;
		    //充电中
		   if(ParaData.BmsMode)
		   {
		       UartBmsStatus.ParaDchenable = 0;
		   }
		   else
		   {
	          UartBmsStatus.ParaDchenable = 1;
		   }	   
		}
		else if((combined_batteries[para_id].mos_status.Chgenable == 0)
			   &&(combined_batteries[para_id].mos_status.Dchenable == 1)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Chgenable == 1)
	           &&(combined_batteries[BMS_Can_Id-1].mos_status.Dchenable == 0))
		{
	       UartBmsStatus.ParaDchenable = 0;	
		    //充电中
		   if(ParaData.BmsMode)
		   {
		       UartBmsStatus.ParaChgenable = 1;
		   }
		   else
		   {
	          UartBmsStatus.ParaChgenable = 0;
#ifdef PARA_UV_CFET_MOS_ON			  
			  if(BatStatus.Bit.DisDeepUV)
			  {
			     CFET_MOS_Ctrl(1);
				 if(BmsGetMode()==BMS_MODE_CHG)
				 {
				    DFET_MOS_Ctrl(1);
				 } 
				 else
				 {
				    DFET_MOS_Ctrl(0);
				 }					 
			  }
#endif			  
		   }	   
		}	
		else
		{
	       //UartBmsStatus.ParaDchenable = 0;
	       //UartBmsStatus.ParaChgenable = 0;
		}
    }	
}
/*****************************************************************************/
void ParaChgDisCheck(void)
{
	static u8 ChgPlugCurCnt = 0;
	static u16 ChgMoveCnt = 0;
	static u8 ChgPlInCnt = 0;
	static u8 ChgPlOutCnt = 0;
	static u8 DisCurCnt = 0;
//BmsData.PackVoltage = 25000;
	/* 检测到放电电流，默认充电器拔出 */
	if(ParaData.Current < (-CHG_PLIN_CUR))
	{
		DisCurCnt++;
		if(DisCurCnt > DIS_PLOUT_TIME)
		{
			ParaData.BmsMode = 0;    //非充电状态
		}
	}
	else
	{
		DisCurCnt = 0;
	}
			
	/* charger 检测要在充电MOS关断的时候才有用 */
	if(!combined_batteries[0].mos_status.ChgMos && !combined_batteries[0].mos_status.PreChg
	&& !combined_batteries[1].mos_status.ChgMos && !combined_batteries[1].mos_status.PreChg)
	{
		ChgPlugCurCnt = 0;
		ChgMoveCnt = 0;
		
		if((BmsData.PackVoltage > combined_batteries[0].total_voltage + CHGR_PLIN_VOL)
			&&(BmsData.PackVoltage > combined_batteries[1].total_voltage +CHGR_PLIN_VOL)
			&&(BmsData.PackVoltage > BmsData.LmtChgVolt))//28800
		{
			ChgPlInCnt ++;	
			ChgPlOutCnt = 0;
			if(ChgPlInCnt > CHG_PLININ_TIME)
			{
			    if(ParaData.BmsMode == 0)
			    { 
                    ParaData.BmsMode = 1;	//充电状态								
			    }
			}
		}
		else
		{
			ChgPlInCnt  =0;	
			ChgPlOutCnt ++;
			if(ChgPlOutCnt > CHG_PLIN_TIME)
			{
				ParaData.BmsMode = 0;
			}
				
		}
	}
	else
	{
		ChgPlInCnt = 0;
		ChgPlOutCnt = 0;
		/* 充电MOS开启，通过充电电流检测异常 */
		if(ParaData.Current > CHG_PLIN_CUR)
		{
			ChgPlugCurCnt++;
			ChgMoveCnt = 0;
			
			if(ChgPlugCurCnt > CHG_PLININ_TIME)//CHG_PLIN_TIME
			{
				ParaData.BmsMode = 1;
			}
		}
		else
		{
			ChgPlugCurCnt = 0;
			ChgMoveCnt++;
			if(ChgMoveCnt > CHG_PLOUT_TIME)
			{
				ParaData.BmsMode = 0;
			}
		}
	}
}
void para_con_load(void)
{
     static uint8_t parashut_cnt=0,canshut_cnt=0;
	 
     combined_batteries[BMS_Can_Id-1].pack_con_Sta = 0;
     if(BmsIsShutdown() && parashutdown)
	 	combined_batteries[BMS_Can_Id-1].pack_con_Sta |= 0x01;
	 if(BmsIsShutdown())
	 	combined_batteries[BMS_Can_Id-1].pack_con_Sta |= 0x02;
	 if(BatStatus.Bit.DisDeepUV)
	 	combined_batteries[BMS_Can_Id-1].pack_con_Sta |= 0x04;
	 if(BatStatus.Bit.DisUnderVol)
	 	combined_batteries[BMS_Can_Id-1].pack_con_Sta |= 0x08;
     if((combined_batteries[para_id].pack_con_Sta & 0x01) == 0x01)    //收到下电请求
     {
         BmsSetShutdown(true);
		 combined_batteries[BMS_Can_Id-1].pack_con_Sta |= 0x10;       //停止Can发送
     }
	 if((combined_batteries[BMS_Can_Id-1].pack_con_Sta & 0x01) == 0x01)
	 {
         if(parashut_cnt>=10)
         {
             combined_batteries[BMS_Can_Id-1].pack_con_Sta |= 0x10;
         }
		 else
		 {
		    parashut_cnt++;
		 }		
	 }
	 else{
         parashut_cnt = 0;
	 }
	 if(((combined_batteries[BMS_Can_Id-1].pack_con_Sta & 0x08) == 0x08 && !BatStatus.Bit.ChgIN 
	     &&(combined_batteries[para_id].pack_con_Sta & 0x08) == 0x08 && !ParaData.BmsMode)
	  || ((combined_batteries[BMS_Can_Id-1].pack_con_Sta & 0x02) == 0x02
	     &&(combined_batteries[para_id].pack_con_Sta & 0x02) == 0x02))
	 {
         if(canshut_cnt>=30)
         {
             BmsSetShutdown(true);
             parashutdown = 1;
         }
		 else
		 {
		    canshut_cnt++;
		 }	 
	 }
	 else
	 {
	     canshut_cnt = 0;
	 }
	 
}
void para_data_handle(void)
{
    ParaData.UartParaStatus.Flag = 0;
	if(1==parallel_logo && hd_connected_num>=2)
    {
        ParaData.UartParaStatus.Para  = 1;
	 	if (BMS_Can_Id > 0 && BMS_Can_Id <= 2) //MAX_PACKAGES
		{		
		    ParaData.Current = combined_batteries[0].Current+combined_batteries[1].Current;
			
			if(combined_batteries[0].mos_status.Alarm)
			  ParaData.UartParaStatus.Pack1Alarm  = 1;	
			if(combined_batteries[1].mos_status.Alarm)
			  ParaData.UartParaStatus.Pack2Alarm  = 1;	
			if(combined_batteries[0].mos_status.Protect)
			  ParaData.UartParaStatus.Pack1Protect  = 1;	
			if(combined_batteries[1].mos_status.Protect)
			  ParaData.UartParaStatus.Pack2Protect  = 1;
		    if(PARALLEL_NOT_CONNECTED == get_can_id_status(combined_batteries[BMS_Can_Id-1].pack_con_state, 1))
			  ParaData.UartParaStatus.Pack1Err  = 1;	
		    if(PARALLEL_NOT_CONNECTED == get_can_id_status(combined_batteries[BMS_Can_Id-1].pack_con_state, 2))
			  ParaData.UartParaStatus.Pack2Err  = 1;
			
            ParaData.max_discharge_current = 0;
			ParaData.max_charge_current = 0;
			if(combined_batteries[0].mos_status.Dchenable && combined_batteries[0].mos_status.ParaDchenable)
			   ParaData.max_discharge_current += combined_batteries[0].max_discharge_current;
			if(combined_batteries[1].mos_status.Dchenable && combined_batteries[1].mos_status.ParaDchenable)
			   ParaData.max_discharge_current += combined_batteries[1].max_discharge_current;
			if(combined_batteries[0].mos_status.Chgenable && combined_batteries[0].mos_status.ParaChgenable)
			   ParaData.max_charge_current += combined_batteries[0].max_charge_current;
			if(combined_batteries[1].mos_status.Chgenable && combined_batteries[1].mos_status.ParaChgenable)
			   ParaData.max_charge_current += combined_batteries[1].max_charge_current;
			
			ParaData.max_charge_vol = BmsData.LmtChgVolt; 
			ParaChgDisCheck();
			if(ParaData.BmsMode)
				BatStatus.Bit.ChgIN = 1;
	 	}	
	}
    else
	{
	   ParaData.BmsMode = BmsGetMode();
	   ParaData.Current = BmsData.Current;
	   ParaData.max_charge_current = BmsData.LmtChgCur;
	   ParaData.max_discharge_current = BmsData.LmtDisCur;
	   ParaData.max_charge_vol = BmsData.LmtChgVolt; 
	}
}
#endif
//检测BMS_Can_Id和并包状态，并包电池包数据，完成并包和总信息处理,100ms
void para_handle(void)
{
#ifdef PARA_PACK_ON	
    uint8_t i;
    static uint8_t para_err_flag=0,para_landle_cnt=0;
//    static BatCanCommStatus pack_con_state_bak;

    if(BMS_Can_Id > 0 && BMS_Can_Id <= MAX_PACKAGES && parallel_logo==1)// 2个电池包并
    {
		if(BMS_Can_Id == 1)
		{
		   para_id = 1;
		}		 
		else
		{
		   para_id = 0;
		}
    }
	hardware_id_detection();
	para_states_load();
	para_can_LoadData();

	if(1==parallel_logo && hd_connected_num>=2)
    {
       para_landle_cnt = 0;
	   para_err_flag = 0;
	    for(i=0;i<2;i++)//hd_connected_num
	    {    
			if(PARALLEL_NOT_CONNECTED == get_can_id_status(combined_batteries[BMS_Can_Id-1].pack_con_state, i+1))
			{
			   para_err_flag = 1;		   
			}
	    }
		//并包错误
		if(para_err_flag)
		{
		   BatStatus.Bit.paraerr = 1;
		   if(((combined_batteries[BMS_Can_Id-1].mos_status.Flag & 0x0C0)!=0x0C0)
		   	|| para_merged != 1)
		   	{
			   UartBmsStatus.ParaDchenable = 0;
			   UartBmsStatus.ParaChgenable = 0;
			   para_merged = 0;
		   	}
#ifdef PARA_UV_CFET_MOS_ON					
			 CFET_MOS_Ctrl(0);
			 DFET_MOS_Ctrl(0);		
#endif				
		   //if(PARALLEL_MERGED == get_can_id_status(combined_batteries[BMS_Can_Id-1].pack_con_state, BMS_Can_Id))
		   //  set_can_id_status(&combined_batteries[BMS_Can_Id-1].pack_con_state, BMS_Can_Id, PARALLEL_CONNECTED);
		}
		else
		{
		    //并包没错误开始并入
		    BatStatus.Bit.paraerr = 0;
		    para_Process_handle();
		}
        para_con_load();
	}
	else
	{
	    if(0==parallel_logo||1==parallel_logo)
	    {
		    if(para_landle_cnt>=10)
		    {
				UartBmsStatus.ParaDchenable = 1;
				UartBmsStatus.ParaChgenable = 1;
				BatStatus.Bit.paraerr = 0;
		    }
			else
			{
			   para_landle_cnt++;
			}
	    }
		else
		{
			UartBmsStatus.ParaDchenable = 0;
			UartBmsStatus.ParaChgenable = 0;
			BatStatus.Bit.paraerr = 1;
		}
	}	
	para_data_handle();
	
#ifdef PARA_UV_CFET_MOS_ON	
	if(!BatStatus.Bit.DisDeepUV||UartBmsStatus.ParaChgenable)
	{
	   CFET_MOS_Ctrl(0);
	   if(DisCtrl_Step!=2 && DisCtrl_Step!=1)
	   	 DFET_MOS_Ctrl(0);
	}  
#endif	
#else
			UartBmsStatus.ParaDchenable = 1;
			UartBmsStatus.ParaChgenable = 1;
	    BatStatus.Bit.paraerr = 0; 
	   ParaData.BmsMode = BmsGetMode();
	   ParaData.Current = BmsData.Current;
	   ParaData.max_charge_current = BmsData.LmtChgCur;
	   ParaData.max_discharge_current = BmsData.LmtDisCur;
	   ParaData.max_charge_vol = BmsData.LmtChgVolt; 		
#endif	
}
