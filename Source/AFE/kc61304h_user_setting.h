/*****************************************************************************
* Copyright(c) QCG, 2025. All rights reserved.
*
* QCG [R13] Source Code Reference Design
* File: user_setting.h
*
* This Source Code Reference Design for QCG [R13] access
* ("Reference Design") is solely for the use of PRODUCT INTEGRATION REFERENCE ONLY,
* and contains confidential and privileged information of QCG International
* Limited. QCG shall have no liability to any PARTY FOR THE RELIABILITY,
* SERVICEABILITY FOR THE RESULT OF PRODUCT INTEGRATION, or results from: (i) any
* modification or attempted modification of the Reference Design by any party, or
* (ii) the combination, operation or use of the Reference Design with non-QCG
* Reference Design. Use of the Reference Design is at user's discretion to qualify
* the final work result.
*****************************************************************************/

#ifndef _KC61304H_USER_SETTING_H_
#define _KC61304H_USER_SETTING_H_

/*****************************************************************************
 * Uset setting
 * add const #define here
 *****************************************************************************/
//Constant setting
//Configuration 0xC0  
// 2010+ 10mV unit; 低八位 阈值；高八位 时间-00:1s，01:2s，10:4s，11:8s
#define KC61304H_REG_OVCFG_DATA						(0x00A7U)  // 3670mV,1s; 
//Configuration 0xC1  
// bit0~6 ;范围为 1020mV ~ 3540mV，步长为 20.0mV;bit7-rsvd;
// bit8~10 设置过放延时确认时间。000:500ms，001:1s，010:2s，011:4s，100:8s，101:16s，110:32s，111:48s。
#define KC61304H_REG_UVCFG_DATA						(0x013AU)  // 2160mV,1s; 
//Configuration 0xC2   
// bit0~6 范围为 1mV ~ 127mV，步长为 1mV; 
// bit8~10  设置放电过流 1 延时确认时间。000:500ms，001:1s，010:2s，011:4s，100:8s，101:16s，110:32s，111:48s。
#define KC61304H_REG_OCD1CFG_DATA					(0x003CU)  // 120A*0.5mR = 60mV 0.5s    
//Configuration 0xC3  
// bit0~6 范围为 1mV ~ 127mV，步长为 1mV;  bit7-rsvd
// bit8~10  设置充电过流 1 延时确认时间。。000:250ms，001:0.5s，010:1s，011:2s，100:4s，101:8s，110:12s，111:16s。
// bit11:rsvd ;bit12~13  低温延时确认时间。00:1s，01:2s，10:4s，11:8s。
// bit14~15 充电过温和放电过温延时确认时间。00:1s，01:2s，10:4s，11:8s。
#define KC61304H_REG_OCC1CFG_DATA					(0x0128U)	// 80A*0.5mR=40mV 0.5S ;充电低温延时1s；充放电过温延时1s； 
//Configuration 0xC4
#define KC61304H_REG_OTCFG_DATA						(0x0000U) // 充电高温 55；放电高温60  ？？？暂时禁用
//Configuration 0xC5
#define KC61304H_REG_UTCFG_DATA						(0x0000U) // 充电低温 5；放电低温-20 ???  暂时禁用
//Configuration 0xC6
// bit0~4 放电短路阈值，10mV~475mV, step=15mV。  bit5~7-rsvd
// bit8~10  放电短路延时确认时间。150us~1000us, 步长为 125us.
// bit11~15:rsvd
#define KC61304H_REG_SCDCFG_DATA					(0x0208U) // 260A*0.5mR=130mV 400us
//Configuration 0xC7
 // bit0~4 放电过流 2 阈值，1mV~156mV，step=5mV。  bit5~7:rsvd
 // bit8~11 2ms，5ms，10ms，20ms，30ms，40ms，60ms，80ms，100ms，150ms，200ms，300ms，400ms，500ms，600ms，800ms。
#define KC61304H_REG_OCD2CFG_DATA					(0x040EU) // 142A*0.5mR = 71mV  30ms
//Configuration 0xC8
// 电流状态234mA,8串，充放电电流 不影响另外MOS。
#define KC61304H_REG_MISCFG_DATA					(0x0043U)
//Configuration 0xC9
// 硬件均衡配置 只有充电均衡，启动电压3200，压差20mV
#define KC61304H_REG_CBCFG_DATA						(0x0010U)
//Configuration 0xCA
// 唤醒源配置 切放电检测负载，切充电检测充电器，允许唤醒源：Wack、充电器、负载、充放电电流；
//#define KC61304H_REG_WKUPCFG_DATA					(0x00FFU)
#define KC61304H_REG_WKUPCFG_DATA					(0x0000U) // 实际没有配置；
//Configuration 0xD4
#define KC61304H_REG_IE0_DATA						(0xFFFFU) // 中断唤醒源，全开启；实际没有配置；
//Configuration 0xD5  // 标志位置位：负载接入、充电器接入、放电状态、充电状态、进入休眠、均衡、空闲---不开启
#define KC61304H_REG_IE1_DATA						(0x0000U) 

// Recovery for clear flags
#define KC61304H_OV_REC_TH							(3500)
#define KC61304H_OV_REC_DELAY						(2000)

#define KC61304H_UV_REC_TH							(2500)
#define KC61304H_UV_REC_DELAY						(2000)

#define KC61304H_CURR_REC_DELAY						(2000)

#define KC61304H_OTD_REC_TH							(650)
#define KC61304H_OTD_REC_DELAY						(2000)

#define KC61304H_UTD_REC_TH							(-210)
#define KC61304H_UTD_REC_DELAY						(2000)

#define KC61304H_OTC_REC_TH							(50)
#define KC61304H_OTC_REC_DELAY						(2000)

#define KC61304H_UTC_REC_TH							(50)
#define KC61304H_UTC_REC_DELAY						(2000)

//#define KC61304H_REQ_QUICK_SCAN

#endif


