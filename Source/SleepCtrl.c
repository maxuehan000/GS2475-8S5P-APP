/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : SleepCtr.c
  Version       : Initial Draft
  Author        : 60994
  Created       : 2022/10/28
  Last Modified :
  Description   :
  Function List :
  History       :
  1.Date        : 2022/10/28
    Author      : 60994
    Modification: Created file

*******************************************************************************/
#include "n32l40x.h"
#include "n32l40x_lptim.h"
#include "n32l40x_rcc.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
#include "SystemDefs.h"
#include "AdcConvert.h"
#include "SleepCtrl.h"
#include "BmsCtrl.h"
#include "Event.h"
#include "SocCalc.h"
#include "AfeFunctional.h"
#include "Discharge.h"
#include "Charge.h"
#if 0
// COM_WKUP: PA15
#define COM_WKUP_EXIT_PORT_SOURCE		GPIOA_PORT_SOURCE
#define COM_WKUP_EXIT_PIN_SOURCE	    GPIO_PIN_SOURCE15
#define COM_WKUP_EXIT_LINE				EXTI_LINE15
#define COM_WKUP_EXIT_IRQn				EXTI15_10_IRQn

// AFE_ALTN PB8 
#define AFE_ALTN_EXIT_PORT_SOURCE		GPIOB_PORT_SOURCE
#define AFE_ALTN_EXIT_PIN_SOURCE	    GPIO_PIN_SOURCE8
#define AFE_ALTN_EXIT_LINE				EXTI_LINE8
#define AFE_ALTN_EXIT_IRQn				EXTI9_5_IRQn

// KEY_DET: PC10
#define KEY_DET_EXIT_PORT_SOURCE		GPIOC_PORT_SOURCE
#define KEY_DET_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE10
#define KEY_DET_EXIT_LINE				EXTI_LINE10
#define KEY_DET_EXIT_IRQn				EXTI15_10_IRQn

// CHIN: PD9
#define CHIN_EXIT_PORT_SOURCE		    GPIOD_PORT_SOURCE
#define CHIN_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE9
#define CHIN_EXIT_LINE				    EXTI_LINE9
#define CHIN_EXIT_IRQn				    EXTI9_5_IRQn

// 485-WKUP: PD11
#define WKUP485_EXIT_PORT_SOURCE		GPIOD_PORT_SOURCE
#define WKUP485_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE11
#define WKUP485_EXIT_LINE				EXTI_LINE11
#define WKUP485_EXIT_IRQn				EXTI15_10_IRQn

// MCU_ID1: PD4
#define MCU_ID1_EXIT_PORT_SOURCE		GPIOD_PORT_SOURCE
#define MCU_ID1_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE4
#define MCU_ID1_EXIT_LINE				EXTI_LINE4
#define MCU_ID1_EXIT_IRQn				EXTI4_IRQn

// MCU_ID2: PD5
#define MCU_ID2_EXIT_PORT_SOURCE		GPIOD_PORT_SOURCE
#define MCU_ID2_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE5
#define MCU_ID2_EXIT_LINE				EXTI_LINE5
#define MCU_ID2_EXIT_IRQn				EXTI15_10_IRQn

// MCU_ID3: PD6
#define MCU_ID3_EXIT_PORT_SOURCE		GPIOD_PORT_SOURCE
#define MCU_ID3_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE6
#define MCU_ID3_EXIT_LINE				EXTI_LINE6
#define MCU_ID3_EXIT_IRQn				EXTI15_10_IRQn

// MCU_ID4: PD7
#define MCU_ID4_EXIT_PORT_SOURCE		GPIOD_PORT_SOURCE
#define MCU_ID4_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE7
#define MCU_ID4_EXIT_LINE				EXTI_LINE7
#define MCU_ID4_EXIT_IRQn				EXTI15_10_IRQn

// RS232-UART2-RX: PB7
#define RS232_UART2_RX_EXIT_PORT_SOURCE		    GPIOB_PORT_SOURCE
#define RS232_UART2_RX_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE7
#define RS232_UART2_RX_EXIT_LINE				EXTI_LINE7
#define RS232_UART2_RX_EXIT_IRQn				EXTI15_10_IRQn

// LCD-UART2-RX: PB5
#define LCD_UART2_RX_EXIT_PORT_SOURCE		    GPIOB_PORT_SOURCE
#define LCD_UART2_RX_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE5
#define LCD_UART2_RX_EXIT_LINE				    EXTI_LINE5
#define LCD_UART2_RX_EXIT_IRQn				    EXTI15_10_IRQn

#endif
// IO_SWON: PA8
#define IO_SWON_EXIT_PORT_SOURCE		GPIOA_PORT_SOURCE
#define IO_SWON_EXIT_PIN_SOURCE	        GPIO_PIN_SOURCE8
#define IO_SWON_EXIT_LINE				EXTI_LINE8
#define IO_SWON_EXIT_IRQn				EXTI9_5_IRQn

// KEY_DET: PB5
#define KEY_DET_EXIT_PORT_SOURCE		GPIOB_PORT_SOURCE
#define KEY_DET_EXIT_PIN_SOURCE	        GPIO_PIN_SOURCE5
#define KEY_DET_EXIT_LINE				EXTI_LINE5
#define KEY_DET_EXIT_IRQn				EXTI9_5_IRQn

// R485_WKUP: PC6
#define COM_WKUP_EXIT_PORT_SOURCE		GPIOC_PORT_SOURCE
#define COM_WKUP_EXIT_PIN_SOURCE	    GPIO_PIN_SOURCE6
#define COM_WKUP_EXIT_LINE				EXTI_LINE6
#define COM_WKUP_EXIT_IRQn				EXTI9_5_IRQn

// BW-UART3-RX: PB11
#define BW_UART3_RX_EXIT_PORT_SOURCE		    GPIOB_PORT_SOURCE
#define BW_UART3_RX_EXIT_PIN_SOURCE			    GPIO_PIN_SOURCE11
#define BW_UART3_RX_EXIT_LINE				    EXTI_LINE11
#define BW_UART3_RX_EXIT_IRQn				    EXTI15_10_IRQn

// TB_LPUART-RX: PC5
#define TB_LPUART_RX_EXIT_PORT_SOURCE		    GPIOC_PORT_SOURCE
#define TB_LPUART_RX_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE5
#define TB_LPUART_RX_EXIT_LINE				    EXTI_LINE5
#define TB_LPUART_RX_EXIT_IRQn				    EXTI9_5_IRQn

//PDIS_INT: PB1
#define PDIS_INT_EXIT_PORT_SOURCE		    GPIOB_PORT_SOURCE
#define PDIS_INT_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE1
#define PDIS_INT_EXIT_LINE				    EXTI_LINE1
#define PDIS_INT_EXIT_IRQn				    EXTI1_IRQn
//CAN_WKUP: PB15
#define CAN_WKUP_EXIT_PORT_SOURCE		    GPIOB_PORT_SOURCE
#define CAN_WKUP_EXIT_PIN_SOURCE			GPIO_PIN_SOURCE15
#define CAN_WKUP_EXIT_LINE				    EXTI_LINE15
#define CAN_WKUP_EXIT_IRQn				    EXTI15_10_IRQn

typedef enum
{
	WAKEUP_BY_NONE,		// 未唤醒
	WAKEUP_BY_GPIO,		// 按键/IO中断唤醒
	WAKEUP_BY_TIMEOUT,	// 定时唤醒
}_WAKEUP_MODE_T;


volatile uint32_t EnterSleepDelay = 0;
volatile uint32_t EnterSleepDelay1 = 0;
static volatile uint8_t WakeUpSource;	// 唤醒源
static volatile uint8_t SleepState = 0;	// 休眠状态


/*******************************************************************************
 ** @ function name : WakeUpSource_Set
 ** @ Description   : 唤醒源设置
 ** @ Input param   : uint8_t value  
 ** @ Return Value  : 
*******************************************************************************/
void WakeUpSource_Set(uint8_t value)
{
    WakeUpSource = value;
}
uint8_t  WakeUpSource_Get(void)
{
    return WakeUpSource;
}
void WakeUpSource_Clear(void)
{
    WakeUpSource = WAKEUP_BY_NONE;
}

/*******************************************************************************
 ** @ function name : SleepStateIs
 ** @ Description   : 读取休眠状态
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
uint8_t SleepStateIs(void)
{
    return SleepState;
}

/*******************************************************************************
 ** @ function name : SleepStateSet
 ** @ Description   : 设置休眠状态
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void SleepStateSet(uint8_t state)
{
    SleepState = state;
}


/*******************************************************************************
 ** @ function name : Callback_EXTI1_IRQn
 ** @ Description   : 外部中断1回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_EXTI1_IRQn(void)
{
    WakeUpSource_Set(WAKEUP_BY_GPIO);
}

/*******************************************************************************
 ** @ function name : Callback_EXTI1_IRQn
 ** @ Description   : 外部中断5回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_EXTI5_IRQn(void)
{
    WakeUpSource_Set(WAKEUP_BY_GPIO);
}
/*******************************************************************************
 ** @ function name : Callback_EXTI6_IRQn
 ** @ Description   : 外部中断7回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_EXTI6_IRQn(void)
{
    WakeUpSource_Set(WAKEUP_BY_GPIO);
}

/*******************************************************************************
 ** @ function name : Callback_EXTI7_IRQn
 ** @ Description   : 外部中断7回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_EXTI7_IRQn(void)
{
    //WakeUpSource_Set(WAKEUP_BY_GPIO);
}
/*******************************************************************************
 ** @ function name : Callback_EXTI8_IRQn
 ** @ Description   : 外部中断8回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_EXTI8_IRQn(void)
{
    //WakeUpSource_Set(WAKEUP_BY_GPIO);
}

/*******************************************************************************
 ** @ function name : Callback_EXTI9_IRQn
 ** @ Description   : 外部中断9回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_EXTI9_IRQn(void)
{
    //WakeUpSource_Set(WAKEUP_BY_GPIO);
}


/*******************************************************************************
 ** @ function name : Callback_EXTI10_IRQn
 ** @ Description   : 外部中断11回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_EXTI10_IRQn(void)
{
    //WakeUpSource_Set(WAKEUP_BY_GPIO);
}
/*******************************************************************************
 ** @ function name : Callback_EXTI11_IRQn
 ** @ Description   : 外部中断11回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_EXTI11_IRQn(void)
{
   // WakeUpSource_Set(WAKEUP_BY_GPIO);
}

/*******************************************************************************
 ** @ function name : Callback_EXTI15_IRQn
 ** @ Description   : 外部中断15回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_EXTI15_IRQn(void)
{
    WakeUpSource_Set(WAKEUP_BY_GPIO);
}

/*******************************************************************************
 ** @ function name : Callback_LPTIM_WKUP_IRQn
 ** @ Description   : 休眠定时器中断回调函数
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Callback_LPTIM_WKUP_IRQn(void)
{
#if 0
    static uint8_t Pin_state = 0;

    // 测试
    if(0 == Pin_state)
    {
        Pin_state = 1;
	    GPIO_WriteBit(GPIOD, GPIO_PIN_14,Bit_RESET);		// PD14(TP4)
    }
    else
    {
        Pin_state =0;
	    GPIO_WriteBit(GPIOD, GPIO_PIN_14,Bit_SET);		// PD14(TP4)
    }
#endif
}


/*******************************************************************************
 ** @ function name : WakeUp_LPTIMNVICInit
 ** @ Description   : LPTIM Interrupt Config
 ** @ Input param   : Interrupt enable or disable
 ** @ Return Value  :
*******************************************************************************/
void WakeUp_LPTIMNVICInit(FunctionalState Cmd)
{
    EXTI_InitType EXTI_InitStructure;
    NVIC_InitType NVIC_InitStructure;

   // RCC_EnableRETPeriphClk(RCC_RET_PERIPH_LPTIM,DISABLE);

    EXTI_ClrITPendBit(EXTI_LINE24);
    EXTI_InitStructure.EXTI_Line = EXTI_LINE24;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_InitPeripheral(&EXTI_InitStructure);

    /* Enable the RTC Alarm Interrupt */
    NVIC_InitStructure.NVIC_IRQChannel                   = LPTIM_WKUP_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = Cmd;
    NVIC_Init(&NVIC_InitStructure);
}

/*******************************************************************************
 ** @ function name : WakeUp_LPTIMInit
 ** @ Description   : Before enter sleep，config LPTIM
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void WakeUp_LPTIMInit(FunctionalState State)
{
    if(ENABLE == State)
    {
        /* Enable the LSI source */
        RCC_EnableLsi(ENABLE);          // LSI:40KHZ
        RCC_ConfigLPTIMClk(RCC_LPTIMCLK_SRC_LSI);
        RCC_EnableRETPeriphClk(RCC_RET_PERIPH_LPTIM,ENABLE);

        /* Enable interrupt   */
        LPTIM_SetPrescaler(LPTIM,LPTIM_PRESCALER_DIV1);     // time(S) : 1/(40Khz/Prescaler)
        LPTIM_EnableIT_CMPM(LPTIM);

        /* config lptim ARR and compare register */
        LPTIM_Enable(LPTIM);
        LPTIM_SetAutoReload(LPTIM,20000);       // 16Bit         1/(40Khz/Prescaler)*20K = 0.5S
        LPTIM_StartCounter(LPTIM,LPTIM_OPERATING_MODE_CONTINUOUS);
        WakeUp_LPTIMNVICInit(ENABLE);
    }
    else
    {
        WakeUp_LPTIMNVICInit(DISABLE);
        LPTIM_Disable(LPTIM);
    }
}

/*******************************************************************************
 ** @ function name : WakeUp_ExtiInit
 ** @ Description   : 外部中断唤醒配置
 ** @ Input param   : FunctionalState State
 ** @ Return Value  :
*******************************************************************************/
void WakeUp_ExtiInit(FunctionalState State)
{
	NVIC_InitType NVIC_InitStructure;
	EXTI_InitType EXTI_InitStructure;
	EXTI_InitStruct(&EXTI_InitStructure);
#if 1
    /*Configure PDIS_INT: PB1 EXTI line*/
    GPIO_ConfigEXTILine(PDIS_INT_EXIT_PORT_SOURCE, PDIS_INT_EXIT_PIN_SOURCE);
    EXTI_ClrITPendBit(PDIS_INT_EXIT_LINE);
    EXTI_InitStructure.EXTI_Line    = PDIS_INT_EXIT_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = State;
    EXTI_InitPeripheral(&EXTI_InitStructure);
    /*Set PDIS_INT: PB1 input interrupt priority*/
    NVIC_InitStructure.NVIC_IRQChannel                   	= PDIS_INT_EXIT_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority 	= 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority   		= 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd              		= State;
    NVIC_Init(&NVIC_InitStructure);
#endif
    /*Configure CAN_WKUP: PB15 EXTI line*/
    GPIO_ConfigEXTILine(CAN_WKUP_EXIT_PORT_SOURCE, CAN_WKUP_EXIT_PIN_SOURCE);
    EXTI_ClrITPendBit(CAN_WKUP_EXIT_LINE);
    EXTI_InitStructure.EXTI_Line    = CAN_WKUP_EXIT_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = State;
    EXTI_InitPeripheral(&EXTI_InitStructure);
    /*Set CAN_WKUP: PB15 input interrupt priority*/
    NVIC_InitStructure.NVIC_IRQChannel                   	= CAN_WKUP_EXIT_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority 	= 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority   		= 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd              		= State;
    NVIC_Init(&NVIC_InitStructure);	

    /*Configure COM_WKUP: PC6 EXTI line*/
    GPIO_ConfigEXTILine(COM_WKUP_EXIT_PORT_SOURCE, COM_WKUP_EXIT_PIN_SOURCE);
    EXTI_ClrITPendBit(COM_WKUP_EXIT_LINE);
    EXTI_InitStructure.EXTI_Line    = COM_WKUP_EXIT_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = State;
    EXTI_InitPeripheral(&EXTI_InitStructure);
    /*Set COM_WKUP: PA15 input interrupt priority*/
    NVIC_InitStructure.NVIC_IRQChannel                   	= COM_WKUP_EXIT_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority 	= 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority   		= 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd              		= State;
    NVIC_Init(&NVIC_InitStructure);

    /*Configure KEY_DET: PB5 EXTI line*/
    GPIO_ConfigEXTILine(KEY_DET_EXIT_PORT_SOURCE, KEY_DET_EXIT_PIN_SOURCE);
    EXTI_ClrITPendBit(KEY_DET_EXIT_LINE);
    EXTI_InitStructure.EXTI_Line    = KEY_DET_EXIT_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = State;
    EXTI_InitPeripheral(&EXTI_InitStructure);
    /*Set KEY_DET: PC10 input interrupt priority*/
    NVIC_InitStructure.NVIC_IRQChannel                   	= KEY_DET_EXIT_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority	= 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority           = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                	= State;
    NVIC_Init(&NVIC_InitStructure);

	/*Configure BW_UART3-RX: PB11  EXTI line*/
	GPIO_ConfigEXTILine(BW_UART3_RX_EXIT_PORT_SOURCE, BW_UART3_RX_EXIT_PIN_SOURCE);
	EXTI_ClrITPendBit(BW_UART3_RX_EXIT_LINE);
	EXTI_InitStructure.EXTI_Line	= BW_UART3_RX_EXIT_LINE;
	EXTI_InitStructure.EXTI_Mode	= EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
	EXTI_InitStructure.EXTI_LineCmd = State;
	EXTI_InitPeripheral(&EXTI_InitStructure);
	/*Set LCD-UART2-RX: PB5 input interrupt priority*/
	NVIC_InitStructure.NVIC_IRQChannel						= BW_UART3_RX_EXIT_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority	= 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority			= 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd					= State;
	NVIC_Init(&NVIC_InitStructure);

	/*Configure TB_LPUART-RX: PC5  EXTI line*/
	GPIO_ConfigEXTILine(TB_LPUART_RX_EXIT_PORT_SOURCE, TB_LPUART_RX_EXIT_PIN_SOURCE);
	EXTI_ClrITPendBit(TB_LPUART_RX_EXIT_LINE);
	EXTI_InitStructure.EXTI_Line	= TB_LPUART_RX_EXIT_LINE;
	EXTI_InitStructure.EXTI_Mode	= EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
	EXTI_InitStructure.EXTI_LineCmd = State;
	EXTI_InitPeripheral(&EXTI_InitStructure);
	/*Set LCD-UART2-RX: PB5 input interrupt priority*/
	NVIC_InitStructure.NVIC_IRQChannel						= TB_LPUART_RX_EXIT_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority	= 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority			= 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd					= State;
	NVIC_Init(&NVIC_InitStructure);

}

// 备注说明1：AD口维持不变，继续保持浮空输入设置
// 备注说明2：PB2 (EN USB SW)设置为浮空输入模式
// 备注说明3：2路串口设置输出高电平模式
// 备注说明4：LCD通讯的3个口设置输出高电平模式
// 备注说明5：运放供电改用IO控制,休眠时设置输出拉低
// 备注说明6：SW_ECO开关短地时,自耗电约30uA,可将限流电阻R76改为1KΩ
/*******************************************************************************
 ** @ function name : SleepEnter_PortInit
 ** @ Description   : 进入sleep模式前，IO口配置
 ** @ Input param   : void  
 ** @ Return Value  : static
*******************************************************************************/
static void SleepEnter_PortInit(void)
{
	GPIO_InitType GPIO_InitStructure;

	GPIO_InitStruct(&GPIO_InitStructure);
#if 0
	/* Configure PWM -------------------------------------*/
	/* Configure CC_PWM PA3 TIM5_CH4 as alternate function push-pull */
	GPIO_InitStructure.Pin            = GPIO_PIN_3;
	GPIO_InitStructure.GPIO_Mode      = GPIO_Mode_Out_PP;
	GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
	/* Configure PWM_BZ PC7 TIM3_CH2 as alternate function push-pull */
	GPIO_InitStructure.Pin            = GPIO_PIN_7;
	GPIO_InitStructure.GPIO_Mode      = GPIO_Mode_Out_PP;
	GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);
#endif 
	
    PACK_EN_OFF();
    //OPA_BIAS_OFF();
    ID_PWR_OFF();
    FUSE_BLOW_OFF();
    CAN_5V_OFF();
    SYS_LED_OFF();
    W25X40_HW_LOCK();	
    NTC_EN_OFF();
#if 0
	/* Configure input ----------------------------------*/
	/* Configure IO_SWON as input pin with pull-up function */
	GPIO_InitStructure.Pin       = GPIO_PIN_8;//GPIO_PIN_15 ;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Input;
	GPIO_InitStructure.GPIO_Pull = GPIO_Pull_Up;
	//GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
	/* Configure PDIS_INT IO_S_INIT ALERT 2nD_DET CAN_WKUP as input pin with pull-up function */
	GPIO_InitStructure.GPIO_Pull = GPIO_Pull_Up;
	GPIO_InitStructure.Pin       = GPIO_PIN_1|GPIO_PIN_5|GPIO_PIN_9|GPIO_PIN_12|GPIO_PIN_15;//GPIO_PIN_8  ;
	GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
 	/* Configure R485_WKUP as input pin with pull-up function */
	GPIO_InitStructure.Pin       = GPIO_PIN_6;//GPIO_PIN_10;
	GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);
#endif
#if 0
	// 485-COM1-LPUART配置：(PC4/PC5)
	/* Configure LPUART Tx PC4 as alternate function push-pull */
	GPIO_InitStructure.Pin			  = GPIO_PIN_4;
	GPIO_InitStructure.GPIO_Pull = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode      = GPIO_Mode_Out_PP;
	GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOC, GPIO_PIN_4);      // set Tx PP-out low
	/* Configure LPUART Rx PC5 as alternate function push-pull */
	GPIO_InitStructure.Pin			  = GPIO_PIN_5;
	GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOC, GPIO_PIN_5);      // set Tx PP-out low

	/* Configure USART3 Rx PB11 as alternate function push-pull */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Input;
    GPIO_InitStructure.GPIO_Pull = GPIO_Pull_Up;
	GPIO_InitStructure.Pin			  = GPIO_PIN_11;
	GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
	// MCAN配置：(PA11/PA12)
	/* Configure MCAN Tx P12 as alternate function push-pull */
	GPIO_InitStructure.Pin			  = GPIO_PIN_12;
	GPIO_InitStructure.GPIO_Pull = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode      = GPIO_Mode_Out_PP;
	GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOA, GPIO_PIN_12);      // set Tx PP-out low
	/* Configure MCAN Rx PA11 as alternate function push-pull */
	GPIO_InitStructure.Pin			  = GPIO_PIN_11;
	GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOA, GPIO_PIN_11);      // set Tx PP-out low
#endif  
}

/*******************************************************************************
 ** @ function name : SleepEnter_ClkInit
 ** @ Description   : 进入sleep 模式前，时钟配置
 ** @ Input param   : void  
 ** @ Return Value  : 
*******************************************************************************/
void SleepEnter_ClkInit(void)
{
	/* Enable DMA clocks */
	RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA, DISABLE);
	/* Enable ADC clocks */
	RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_ADC, DISABLE);
	/* Enable TIM clocks */
	RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM3 | RCC_APB1_PERIPH_TIM5, DISABLE);
	/* Enable USART clocks */
	//RCC_EnableAPB2PeriphClk( RCC_APB2_PERIPH_UART4, DISABLE);
	//RCC_EnableAPB1PeriphClk( RCC_APB1_PERIPH_USART3, DISABLE);
    
	//RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_USART1, DISABLE);
	//RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_USART2, DISABLE);	RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM3 | RCC_APB1_PERIPH_TIM5, ENABLE);
	/* Enable USART clocks */
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_USART1 | RCC_APB2_PERIPH_UART4, DISABLE);
	RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_USART2 | RCC_APB1_PERIPH_USART3, DISABLE);
	
    /* Specifies the LPUART clock source, SYSCLK selected as LPUART clock */            
    RCC_ConfigLPUARTClk(RCC_LPUARTCLK_SRC_SYSCLK);    
    /* Enable LPUART  Clock */
    RCC_EnableRETPeriphClk(RCC_RET_PERIPH_LPUART, DISABLE); 
	
	/* Enable I2C clocks */
	RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C1 | RCC_APB1_PERIPH_I2C2, DISABLE);
    /*!< SPI Periph clock enable */
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_SPI1, DISABLE);
    /*!< CAN Periph clock enable */
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_CAN , DISABLE);
}

/*******************************************************************************
 ** @ function name : SleepEnter_Ctrl
 ** @ Description   : 进入休眠前配置
 ** @ Input param   : void
 ** @ Return Value  : uint8_t : false:进入休眠配置失败    true:进入休眠配置成功
*******************************************************************************/
 void SleepEnter_Ctrl(void)
{
    SleepEnter_ClkInit();
    SleepEnter_PortInit();
    
    WakeUp_LPTIMInit(ENABLE);
    WakeUp_ExtiInit(ENABLE);
}

/*******************************************************************************
 ** @ function name : SleepExit_Ctrl
 ** @ Description   : 退出休眠配置
 ** @ Input param   : void
 ** @ Return Value  : uint8_t : false:退出休眠配置失败    true:退出休眠配置成功
*******************************************************************************/
void SleepExit_Ctrl(void)
{
    WakeUp_ExtiInit(DISABLE);
    WakeUp_LPTIMInit(DISABLE);
    
    // 重新初始化硬件配置和变量参数：
	HwMcuInit();						// Mcu硬件初始化
	AdcConvertStart();					// ADC_DMA启动
}
/*******************************************************************************
 ** @ function name : SleepLoop_Ctrl
 ** @ Description   : 休眠闭环控制
 ** @ Input param   : void
 ** @ Return Value  : void
*******************************************************************************/
 void SleepLoop_Ctrl(void)
{
	uint8_t SecCount = 0;
	uint16_t MinCount = 0;
	
	SecCount = 0;
	MinCount = 0;
	WakeUpSource_Clear();
    while(WakeUpSource_Get()== WAKEUP_BY_NONE)
    {
        HwClrWdt();
        PWR_EnterSTOP2Mode(PWR_STOPENTRY_WFI,PWR_CTRL3_RAM1RET);    // 进入休眠 PWR_CTRL3_RAM1RET
		//PWR_EnterSLEEPMode(0,PWR_STOPENTRY_WFI);
        __NOP(); __NOP(); __NOP(); __NOP(); __NOP();    			// 退出休眠时增加nop延时后再进行喂狗
		HwClrWdt();
        
		//SOC_CalcSlpTime(2);
		if(GET_KEY_DET()||GET_485_WKUP()||GET_CAN_WKUP()||GET_PDIS_INT())//电平唤醒
		{
			WakeUpSource_Set(WAKEUP_BY_GPIO);
		}        
		SecCount++;
		if(SecCount >= 120)											// 120*0.5s=1min
		{
		    // 定时唤醒估算SOC
			//SOC_CalcSlpTime(240);									// 1min/250ms = 240;
			SecCount = 0;
			MinCount++;
			if(MinCount >= SLEEP_MAX_COUNT)							// 休眠最大时长:120Min = 2Hour
			{
				WakeUpSource_Set(WAKEUP_BY_TIMEOUT);
			}
		}
    }
}


/*******************************************************************************
 ** @ function name : SleepEnter_Check
 ** @ Description   : 进入sleep模式检测
 ** @ Input param   : void  
 ** @ Return Value  : 
*******************************************************************************/
void SleepEnter_Check(void)								// Tick 100 ms
{
    if(TBUartTimer == 0)
    {
        HostOnlineSet(false);
    }
    /* 主控/电池主机通讯，不进入休眠 */
    if(true == HostIsOnline())//||(true ==MasterIsOnline()))
    {
        EnterSleepDelay = 0;
		EnterSleepDelay1 = 0;
        //SleepStateSet(false);
    }

    /* 充放电模式下不进入休眠 */
    if((BmsGetMode() == BMS_MODE_DSG)||(BmsGetMode()== BMS_MODE_CHG))
    {
        EnterSleepDelay = 0;
		EnterSleepDelay1 = 0;
    }	
    if(qcgChip.cb_status)
    {
        EnterSleepDelay = 0;
		EnterSleepDelay1 = 0;
    }		
    /* upgrade: keep awake, never shutdown/sleep during CAN upgrade */
    if(BMS_IS_UPGRADING())
    {
        EnterSleepDelay = 0;
		EnterSleepDelay1 = 0;
    }
    if(BatStatus.Bit.DisUnderVol)
    {
        EnterSleepDelay1++;
        //if(EnterSleepDelay <= (SLEEP_DELAY - WAKEUP_TIME))
 		//      EnterSleepDelay = SLEEP_DELAY - WAKEUP_TIME;
    }
	else
	{
	   EnterSleepDelay1 = 0;
	}
#if 0
    /* ATE测试模式下,不进入休眠 */
	if(BmsIsFactoryTest())
	{
		EnterSleepDelay = 0;
	    if(BmsIsSleep())
	    {
            SleepStateSet(true);
            return;
	    }
	}
#endif
    /* 有休眠标识时，不检测 */
	//if(true == SleepStateIs())
	if(true == BmsIsShutdown())
	{
		return;
	}
    
	EnterSleepDelay++;
	if(EnterSleepDelay >= SLEEP_DELAY)
	{
		//SleepStateSet(true);
		BmsSetShutdown(true);
		parashutdown = 1;
	}
	if(EnterSleepDelay1>=WAKEUP_TIME)	// 3000*0.1S = 300s
	{
	   BmsSetShutdown(true);
	}
}
/*******************************************************************************
 ** @ function name : Sleep_Schedule
 ** @ Description   : 休眠任务调度
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void Sleep_Schedule(void)
{
    if(BmsIsShutdown())
    {
        return;
    }
    
	SleepEnter_Check();										// 检测是否符合进入sleep条件
#if 0
    if(true == SleepStateIs())
    {
        /*if (BatStatus.Bit.BqSleep)
        {
			do
			{*/
			   #if 0
				if(BatStatus.Bit.Chg)
				{
				    CFET_MOS_Ctrl(1);
					PreChgFlag = CHG_MOS_IDLE;
			    }	
				else{
                    CFET_MOS_Ctrl(0);
				}	
			    if(BatStatus.Bit.Dis)
				{
				    DFET_MOS_Ctrl(1);
					DisCtrl_Step=0;
			    }	
				else{
                    DFET_MOS_Ctrl(0);
				}
				#endif
//				CFETOFF_OFF();
//				DFETOFF_OFF();
//			    Bq76942_AllFet_Off();
				HwClrWdt();
                #if(MUL_BAG_ENABLE == 1)
                if(!BatStatus.Bit.DetIn)		// 无在位信号时，清除激活标识
                {
                    BatStatus.Bit.Active = 0;	// 休眠时清激活标识
                }
                #endif
		    	BmsSetMode(BMS_MODE_SLEEP);
		        BmsSetSleep(true);
		    	SleepEnter_Ctrl();				// 进入休眠前的配置
		    	SleepLoop_Ctrl();				// 休眠期间:Mcu休眠中
		    	SleepExit_Ctrl();				// 退出休眠后的配置
				//Bq76942_DeepSleepState(0);	// 退出DeepSleep模式
				AfeSetMosfet(ON_DSG_CHG); //Bq76942_AllFet_On();
				if(WakeUpSource_Get() != WAKEUP_BY_TIMEOUT) 		// 按键或I/O中断唤醒
				{
					EnterSleepDelay = 0;
				}
				else
				{
					EnterSleepDelay = SLEEP_DELAY - WAKEUP_TIME;	// 超时1Hour唤醒10s后继续休眠
				}
				SleepStateSet(false);								// 退出休眠:清除休眠状态
			/*}while(BatStatus.Bit.BqSleep);	// 主控IC退出SLEEP前,先让BQ退出SLEEP模式	    	
		}
		else
		{   
		    //Bq76942_AllFet_Off();
			Bq76942_DeepSleepState(1);	// 主控IC进入SLEEP模式前,先让BQ进入SLEEP模式
		}*/ 		
    }
#endif		
}

/************************ (C) Blueway Electronics Co. *****END OF FILE*********/


