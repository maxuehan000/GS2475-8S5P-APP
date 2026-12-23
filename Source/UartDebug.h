/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : UartDebug.h
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/14
  Last Modified :
  Description   : UartDebug.c header file
  Function List :
  History       :
  1.Date        : 2022/9/14
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/

#ifndef __UARTDEBUG_H__
#define __UARTDEBUG_H__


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


// UART 通讯协议
#define UART_TIMEOUT                    5                   // 5*1ms = 20ms 帧内数据时间间隔不高于20ms
#define UART_CMD_DELAY              	10        			// 10*1ms = 10ms 命令回复延迟时间，确保单线通讯模式下数据正确
#define UART_SEND_DELAY					66

#define DATA_HEAD                       0xF1                // 帧头 Header
#define DATA_END                        0xF2                // 帧尾 End

#define ID_BROADCASE                    0x00                // 广播
#define ID_BMS                          0x01                // 电池包BMS
#define ID_NORMAL_CTRL                  0x02                // 通用控制板
#define ID_BLDC_CTRL                    0x03                // BLDC控制板
#define ID_NORMAL_CHG                   0x04                // 通用充电器
#define ID_SPEC_CHG                     0x05                // 特殊充电器
#define ID_KEY_CTRL                     0x06                // 按键板
#define ID_UI_CTRL                      0x07                // UI控制板
#define ID_PC                           0x08                // PC(ATE)

#define FUNC_PRODUCE                    0x10                // 生产信息类
#define FUNC_VOLTAGE                    0x20                // 电压信息类
#define FUNC_CURRENT                    0x30                // 电流信息类
#define FUNC_NTC                        0x40                // 温度信息类
#define FUNC_STATUS                     0x50                // 状态信息类
#define FUNC_CTRL                       0x60                // 控制管理类
#define FUNC_CALID                      0x70                // 校准管理类
#define FUNC_SETTING                    0x80                // 配置管理类

// 0x10 生产信息类
#define COMM_DATE                       0x00                // 读写产品生产日期
#define COMM_SN                         0x01                // 读写产品系列号
#define COMM_VERSION                    0x02                // 读写软件版本信息
#define COMM_HW_VER                     0x03
#define COMM_TD_CODE                    0x06                //读写二维码
#define COMM_RTC                   		0x0A                //读写RTC


// 0x20 电压信息类
#define COMM_TOTAL_VOL                  0x00                // 读写总电芯电压值
#define COMM_SINGLE_VOL                 0x01                // 读写单节电芯电压值
#define COMM_ALL_VOL                    0x02                // 读写全部各节电芯电压值
#define COMM_CHG_VOL                    0x03                // 读充电器的电压值
#define COMM_BAT_VOL                    0x04                // 读开机时的总电压值

// 0x30 电流信息类
#define COMM_CHG_CUR                    0x00                // 读取充电电流值
#define COMM_DISCHG_CUR1                0x01                // 读取马达1的电流值
#define COMM_DISCHG_CUR2                0x02                // 读取马达2的电流值
#define COMM_BAT_CUR                    0x03                // 读取马达2的电流值

// 0x40 温度信息类
#define COMM_PCM_NTC                    0x00                // 读取PCM温度值
#define COMM_MOS_NTC                    0x01                // 读取MOS温度值
#define COMM_PCM_NTC_K                  0x02                // 读取PCM温度值K
#define COMM_MOS_NTC_K                  0x03                // 读取MOS温度值K

// 0x50 状态信息类
#define COMM_STATUS						0x00				// 读取PCM状态信息
#define COMM_STATE						0x01				// 读取扩展状态信息
#define KEY_STATE						0x02				// 读取KEY信息
#define ALARM_STATUS                    0x03                //读取告警状态信息

#define COMM_WR_CYCLE					0xA3				// 写电池包循环次数
#define COMM_SET_CAP					0xB0				// 读取PCM额定容量
#define COMM_NOW_CAP					0xB1				// 读取PCM剩余容量
#define COMM_BAT_SOC					0xB2				// 读取电池包荷电状态(SOC)/SOS
#define COMM_CYCLE_CNT					0xB3				// 读取电池包循环次数
#define COMM_BAT_CELL					0xB4				// 读取电池包串数
#define COMM_BAT_MARGE					0xB5				// 读取电池包并数
#define COMM_BAT_SOCS					0xB6				// 读取电池包荷电状态(SOC)/SOS
#define COMM_CYCLE_CAP					0xB7				// 读取电池包循环容量

#define COMM_TC_CAP						0xB8				// 读取总充电量
#define COMM_TD_CAP						0xB9				// 读取总放电量
#define COMM_UPDATE_FCC					0xBA				// 读取总学习次数
#define COMM_REALCAP_STUDY				0xBB				// 读取真实学习容量

#define COMM_BAT_MCUID					0xD0				// 读取电池包地址
#define COMM_BAT_AFE_S					0xD1				// 读取前端状态
#define COMM_BAT_ALARM_S				0xD2				// 读取警告状态
#define COMM_BAT_WORK_S				    0xD3				// 读取电池包工作状态
#define COMM_BAT_WORKMODE				0xD4				// 读取电池包工作模式
#define COMM_SYS_WORKMODE				0xD5				// 读取电柜工作模式
#define COMM_BAT_ONLINE				    0xD6				// 读取通讯方式
#define COMM_CHG_RATE				    0xD7				// 读取充电倍率
#define COMM_CHG_RATE_PWM				0xD8				// 读取充电PWM

// 0x60 控制管理类
#define COMM_CHG_MOS_ON                 0x00                // 开充电MOS
#define COMM_CHG_MOS_OFF                0x01                // 关充电MOS
#define COMM_DIS_MOS_ON                 0x02                // 开放电MOS
#define COMM_DISD_MOS_OFF               0x03                // 关放电MOS
#define COMM_SET_LED_ON                 0x06                // ALL LED ON
#define COMM_SET_LED_OFF                0x07                // ALL LED OFF
#define COMM_TURN_TEST_MODE             0x09                // 强制进入生产测试模式
#define COMM_RESET_FACTORY              0x0C                // EEPROM RESET恢复出厂设置
#define COMM_SET_POWER_OFF              0x0D                // POWER OFF
#define COMM_EXT_TEST					0x0E				// 退出测试模式
#define COMM_SET_RESET                  0x0F                // MCU RESET
#define COMM_READ_FLASH_CRC             0x5A                // 读取Flash地址内容对应的Checksum(CRC16-X-MODEM)
#define COMM_ENTER_SLEEP				0x5B				// 进入休眠模式(sleep模式)
#define COMM_WRITE_SOC                  0xE3    
#define COMM_CTRL_PACK_CAN              0xAA				// 电池组内CAN通讯
#define COMM_READ_LOG_NUM               0xD0				// 系统存储的log数据量
#define COMM_READ_INDEX_LOG             0xD1				// 读取系统存储的第n条log
#define COMM_READ_CLEAR_LOG             0xD2				// 清除系统存储
#define COMM_TEST_BQ_ERR                0xC0				// 测试内部通讯
#define COMM_TEST_BAL_NTC               0xC1                
#define COMM_RPO_CHG_MOS_ON             0x10                // 开预充电MOS
#define COMM_RPO_CHG_MOS_OFF            0x11                // 关预充电MOS
#define COMM_RPO_DIS_MOS_ON             0x12                // 开预放电MOS
#define COMM_RPO_DISD_MOS_OFF           0x13                // 关预放电MOS
#define COMM_BL_ODD_NUM                 0x14                // 均衡奇数节
#define COMM_BL_DOUBLE_NUM              0x15                // 均衡欧数节



// 0x70 校准管理类
#define COMM_CALIB_TOTAL_VOL            0x00                // 电芯总电压校准
#define COMM_CALIB_CELL_VOL             0x01                // 各节电芯电压校准
#define COMM_CALIB_CHG_CURRENT          0x02                // 充电电流校准
#define COMM_CALIB_DIS_CURRENT          0x03                // 放电电机电流校准
#define COMM_CALIB_BRUSH_CURRENT        0x04                // 放电地刷电流校准
#define COMM_CALIB_ZERO_CURRENT_BIAS    0x05                // 校准零漂
#define COMM_CALIB_VPACK_VOL            0x08                // P+电压(PACK端)校准
#define COMM_K_TOTAL_VOL                0x10                // 读取电芯总电压校准K值
#define COMM_K_CELL_VOL                 0x11                // 读取各节电芯电压校准K值
#define COMM_K_CHG_CURRENT              0x12                // 读取充电电流校准K值
#define COMM_K_DIS_CURRENT              0x13                // 读取放电电机电流校准K值
#define COMM_ZERO_CURRENT_BIAS          0x14              // 读取放电地刷电流校准K值
#define COMM_ZERO_CURRENT_OPA          0x15              // 运放零飘电流

// 0x80 配置管理类 
#define COMM_CFG_COV_P                  0xA0    // 读写充电过压保护参数
#define COMM_CFG_DUV_P                  0xA1    // 读写放电欠压保护参数
#define COMM_CFG_CPOV_P                 0xA2    // 读写充电整包过压保护参数
#define COMM_CFG_DPUV_P                 0xA3    // 读写放电整包欠压保护参数
#define COMM_CFG_COC_P                  0xA4    // 读写充电过流保护参数
#define COMM_CFG_DOC_P                  0xA5    // 读写放电过流保护参数
#define COMM_CFG_DOC_R                  0xA6    // 读写放电过流解除保护参数
#define COMM_CFG_MOT_P                  0xA7    // 读写Mos过温保护参数
#define COMM_CFG_COT_P                  0xA8    // 读写充电过温保护参数
#define COMM_CFG_CUT_P                  0xA9    // 读写充电低温保护参数
#define COMM_CFG_DOT_P                  0xAA    // 读写放电过温保护参数
#define COMM_CFG_DUT_P                  0xAB    // 读写放电低温保护参数
#define COMM_CFG_DDV_P                  0xAC    // 读写放电深度欠压保护参数
#define COMM_CFG_BAT_FP                 0xAD    // 读写电芯失效参数
#define COMM_CFG_NTC_FP                 0xAE    // 读写NTC失效保护参数
#define COMM_CFG_MOS_FP                 0xAF    // 读写mos失效保护参数
#define COMM_CFG_FCC                    0xB0    // 读写满充保护参数
#define COMM_CFG_BLA                    0xB1    // 读写均衡参数

#define COMM_CLEAR_STATUS                  0xE0    // 清除电池包状态位
//#define COMM_EN_BEZZER                  0xE0    // 读写使能蜂鸣器
#define COMM_EN_LED_R                   0xE1    // 读写使能运行灯
#define COMM_EN_LED_A                   0xE2    // 读写使能警告灯

MainDef volatile u8 UartLen;					// UART数据长度[模拟串口发送/接收]
MainDef volatile u8 Rx_UartLen;					// UART数据长度[实际处理串口数据]
MainDef volatile u8 Tx_UartLen;					// UART数据长度[实际处理串口数据]
MainDef volatile u8 UartBuf[250];				// UART数据缓存区
MainDef volatile u8 Rx_Flag;					// UART接收到有效数据头标识
MainDef volatile u8 Tx_Flag;					// UART接收到有效数据头标识
MainDef volatile u8 UartCmdActFlag;				// UART需处理指令标识
MainDef volatile u8 Uart_TimeoutCount;			// UART通信等待超时错误
MainDef volatile u8 IntTxBufLen;
MainDef volatile u8 *IntTxBuf;
MainDef volatile u16 UartDebugCnt;

#ifdef UART_DEBUG
extern void UartDebug(void);
#endif


extern void FuncCalib(u8 RW_Flag);
extern void FuncCtrl(void);
extern void FuncCurrent(void);
extern void FuncNtc(void);
extern void FuncProduce(u8 RW_Flag);
extern void FuncSetting(u8 RW_Flag);
extern void FuncStatus(void);
extern void FuncVoltage(void);
extern void UartBwCmdAct(void);
extern u8 UartDataParse(void);
extern uint8_t *UartInt32ToString(int32_t value, uint8_t radix);
extern void UartPutBufferTo(uint8_t *pBuf, uint8_t length);
extern void UartPutInt32To(int32_t value, uint8_t radix);
extern void UartPutStringTo(uint8_t *pStr);
extern void UartReceive(void);
extern void UartResetDebug(void);
extern void UartRxDecode(u8 rx_data);
extern void UartSend(void);
extern void UartSendByte(uint8_t txByte);
extern void UartStartDebug(void);
extern void UartStartSend(u8 *txbuf, u8 len);
extern void UartBwReceive_0(u8 rx_data);
extern void UartHosReceive(void);
extern void UartLPSend(void);
extern void UartLPStartSend(u8 *txbuf, u16 len);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __UARTDEBUG_H__ */

