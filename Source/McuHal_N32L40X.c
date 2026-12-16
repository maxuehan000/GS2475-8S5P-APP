/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : McuHal_N32L40X.c
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/13
  Last Modified :
  Description   : McuHal_N32L40X
  Function List :
  History       :
  1.Date        : 2022/9/13
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/

#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
#include "I2cSoftware.h"
#include "AdcConvert.h"
#include "SW_CAN_Protocol.h"

u32 BootGotoFlag;
/*****************************************************************************
 函 数 名  : Delay10us
 功能描述  : 10us延时程序
 输入参数  : u16 TimeTick
 返 回 值  :
*****************************************************************************/
void Delay10us(u32 uldelay)
{
	u32 i, j;

	for(i = 0; i < uldelay; i++) 		// 64M
	{
		for(j = 0; j < 160; j++)
		{
			;
		}
	}
}

/*****************************************************************************
 函 数 名  : Delay10us_INT
 功能描述  : 10us延时程序-中断函数中使用
 输入参数  : u16 TimeTick
 返 回 值  :
*****************************************************************************/
void Delay10us_INT(u32 uldelay)
{
	u32 i, j;

	for(i = 0; i < uldelay; i++)
	{
		for(j = 0; j < 160; j++)
		{
			;
		}
	}
}

void Delay1ms(u16 TimeTick)
{
	if(TimeTick < 1)
	{
		TimeTick++;
	}

	while(TimeTick--)
	{
		Delay10us(130);
	}
}

/*****************************************************************************
 函 数 名  : ClkInit
 功能描述  : 系统时钟、基准时钟TIMER0初始化
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void ClkInit(void)
{
#if 1
	/* Set SHE+PLL as system clock*/
	SystemInit();     // 修改系统时钟为外部8M+PLL==>64M时钟
	
	/* Get SystemCoreClock */
	SystemCoreClockUpdate();

	/* Setup SysTick Timer for 1 msec interrupts  */
	if(SysTick_Config(SystemCoreClock / 1000))
	{
		/* Capture error */
		while(1);
	}

	/* Enable PWR Clock */
	RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_PWR, ENABLE);
//	DBG_ConfigPeriph(DBG_IWDG_STOP, ENABLE);
	/* Enable GPIO clocks */
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA | RCC_APB2_PERIPH_GPIOB
		| RCC_APB2_PERIPH_GPIOC | RCC_APB2_PERIPH_GPIOD | RCC_APB2_PERIPH_AFIO, ENABLE);
	/* Enable DMA clocks */
	RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA, ENABLE);
	/* Enable ADC clocks */
	RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_ADC, ENABLE);
	/* RCC_ADCHCLK_DIV4 */
	ADC_ConfigClk(ADC_CTRL3_CKMOD_AHB, RCC_ADCHCLK_DIV4);
	/* Enable ADC 1M clock */
	RCC_ConfigAdc1mClk(RCC_ADC1MCLK_SRC_HSE, RCC_ADC1MCLK_DIV8);
	/* Enable TIM clocks */
	RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM3 | RCC_APB1_PERIPH_TIM5, ENABLE);
	/* Enable USART clocks */
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_UART5, ENABLE);
//	RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_USART2 | RCC_APB1_PERIPH_USART3, ENABLE);
	/* Enable I2C clocks */
	RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C1 | RCC_APB1_PERIPH_I2C2, ENABLE);
    /*!< SPI Periph clock enable */
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_SPI1, ENABLE);
    /*!< CAN Periph clock enable */
    //RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_CAN , ENABLE);

    /* Specifies the LPUART clock source, SYSCLK selected as LPUART clock */            
//    RCC_ConfigLPUARTClk(RCC_LPUARTCLK_SRC_SYSCLK);    
    /* Enable LPUART  Clock */
//    RCC_EnableRETPeriphClk(RCC_RET_PERIPH_LPUART, ENABLE); 
#endif		
#if 0
	RCC_ClocksType RCC_ClockFreq;
	RCC_GetClocksFreqValue(&RCC_ClockFreq);

	if(RCC_ClockFreq.SysclkFreq != 48000000)
	{
		while(1);
	}
#endif
}

/*****************************************************************************
 函 数 名  : WdtInit
 功能描述  : 看门狗初始化
 			 WdtInit(IWDG_PRESCALER_DIV128, 61)产生250MS的看门狗定时器
 			 WdtInit(IWDG_PRESCALER_DIV128, 61*4)产生1000MS的看门狗定时器
 			 软件仿真时需要禁止调用.
 输入参数  :
 返 回 值  :
*****************************************************************************/
void WdtInit(void)
{
	/* IWDG timeout equal to 1000 ms (the timeout may varies due to LSI frequency dispersion) */
	/* Enable write access to IWDG_PR and IWDG_RLR registers */
	IWDG_WriteConfig(IWDG_WRITE_ENABLE);
	/* IWDG counter clock: LSI/32 */
	IWDG_SetPrescalerDiv(IWDG_PRESCALER_DIV32);
	/* Set counter reload value to obtain 1000ms IWDG TimeOut.
	   Counter Reload Value = 1000ms/IWDG counter clock period
	                        = 1000ms / (LSI/32)
	                        = 1s / (LsiFreq/32)
	                        = LsiFreq/32 */
	IWDG_CntReload(40000 / 32);	// LSI 40KHz
	/* Reload IWDG counter */
	IWDG_ReloadKey();
	/* Enable IWDG (the LSI oscillator will be enabled by hardware) */
	IWDG_Enable();
}

void HwClrWdt(void)
{
	IWDG_ReloadKey();
}
#if 0
void AdcInit(void)
{
	ADC_InitType ADC_InitStructure;
	/* ADC configuration ------------------------------------------------------*/
	ADC_InitStructure.MultiChEn 	 = DISABLE;
	ADC_InitStructure.ContinueConvEn = DISABLE;
	ADC_InitStructure.ExtTrigSelect  = ADC_EXT_TRIGCONV_NONE;
	ADC_InitStructure.DatAlign		 = ADC_DAT_ALIGN_R;
	ADC_InitStructure.ChsNumber 	 = 1;
	ADC_Init(ADC, &ADC_InitStructure);

	/* Enable ADC */
	ADC_Enable(ADC, ENABLE);
	/* wait ADC is ready to use */
	while(!ADC_GetFlagStatusNew(ADC, ADC_FLAG_RDY));
	/* wait ADC is Power down ready */
	while(ADC_GetFlagStatusNew(ADC, ADC_FLAG_PD_RDY));
	/* Start ADC1 calibration */
	ADC_StartCalibration(ADC);
	/* Check the end of ADC1 calibration */
	while(ADC_GetCalibrationStatus(ADC));
}

/*****************************************************************************
 函 数 名  : ADRead
 功能描述  : AD读取函数，采10次，去最大、最小值，取8次平均
 输入参数  : u8 channel  AD通道
 返 回 值  : 读取的AD值
*****************************************************************************/
u16 ADRead(u8 channel)
{
	u8 i = 0;
	u16 value = 0;
	u16 Ad_MaxValue = 0;
	u16 Ad_MinValue = 0;
	u16 Ad_Sum = 0;

	// 采样10次,抛弃最大值和最小值,剩余8次求平均.
	Ad_MaxValue = 0;
	Ad_MinValue = 0x1000;
	Ad_Sum = 0;
	ADC_ConfigRegularChannel(ADC, channel, 1, ADC_SAMP_TIME_239CYCLES5);
	ADC_ClearFlag(ADC, ADC_FLAG_ENDC);
	ADC_ClearFlag(ADC, ADC_FLAG_STR);

	for(i = 0; i < 10; i++)
	{
		/* Start ADC Software Conversion */
		ADC_EnableSoftwareStartConv(ADC, ENABLE);

		while(ADC_GetFlagStatus(ADC, ADC_FLAG_ENDC) == 0);

		ADC_ClearFlag(ADC, ADC_FLAG_ENDC);
		ADC_ClearFlag(ADC, ADC_FLAG_STR);
		value = ADC_GetDat(ADC);

		if(value > Ad_MaxValue)
		{
			Ad_MaxValue = value;
		}

		if(value < Ad_MinValue)
		{
			Ad_MinValue = value;
		}

		Ad_Sum += value;
	}

	Ad_Sum = Ad_Sum - Ad_MaxValue - Ad_MinValue;
	value = Ad_Sum / 8;
	return value;
}
#endif
/*****************************************************************************
 函 数 名  : PortInit
 功能描述  : IO口配置初始化
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void PortInit(void)
{
	GPIO_InitType GPIO_InitStructure;

	GPIO_InitStruct(&GPIO_InitStructure);

	/* Pack_En PC13*/
	GPIO_InitStructure.Pin			  = EN_5V_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(EN_5V_Port, &GPIO_InitStructure);
    /* PC14-PC15 no use*/
    GPIO_InitStructure.Pin			  = GPIO_PIN_14|GPIO_PIN_15;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);
     /* PD14--OSC_IN; PD15 OSC_OUT*/
	 /* PC0 no use*/
    GPIO_InitStructure.Pin			  = GPIO_PIN_0;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);
     /* PC1-PC2-PC3 CELL NTC*/
    GPIO_InitStructure.Pin			  = GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Analog;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);
     /* PA0-PA1-PA2 NTC1~3_AD*/
    GPIO_InitStructure.Pin			  = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Analog;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
     /* PA3-NTC_EN*/
    GPIO_InitStructure.Pin			  = NTC_EN_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(NTC_EN_Port, &GPIO_InitStructure);
     /* PA4-PA5 no use*/
    GPIO_InitStructure.Pin			  = GPIO_PIN_4|GPIO_PIN_5;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
    /* PA6- OPA_CUR_Pin*/ 
    GPIO_InitStructure.Pin			  = OPA_CUR_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Analog;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(OPA_CUR_Port, &GPIO_InitStructure);
    /* PA7- VINP，采集电流负端*/ 
     GPIO_InitStructure.Pin			  = OPAMP_VP_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Analog;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(OPAMP_VP_Port, &GPIO_InitStructure);
     /* PC4- OPA_BIAS_Pin*/ 
    GPIO_InitStructure.Pin			  = OPA_BIAS_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(OPA_BIAS_Port, &GPIO_InitStructure);     
     /* PC5- VINM，采集电流正端*/ 
     GPIO_InitStructure.Pin			  = OPAMP_VN_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Analog;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(OPAMP_VN_Port, &GPIO_InitStructure);
      /* PB0- pack AD*/
    GPIO_InitStructure.Pin			  = Pack_AD_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Analog;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(Pack_AD_Port, &GPIO_InitStructure);
    /* PB1- ID_AD*/
    GPIO_InitStructure.Pin			  = ID_AD_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Analog;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(ID_AD_Port, &GPIO_InitStructure);
     /* PB2- ID_EN*/
    GPIO_InitStructure.Pin			  = ID_EN_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(ID_EN_Port, &GPIO_InitStructure);
    /* Configure  SCL PB10 as alternate function Open Drain */
	GPIO_InitStructure.Pin			  = I2C_AFE_SCL_PIN;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(I2C_AFE_SCL_PORT, &GPIO_InitStructure);
	/* Configure SDA PB11 as alternate function Open Drain */
	GPIO_InitStructure.Pin			  = I2C_AFE_SDA_PIN;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(I2C_AFE_SDA_PORT, &GPIO_InitStructure);
	/*PB12-  pack_EN*/ /*PB13-  PDSG*/
	GPIO_InitStructure.Pin			  = Pack_EN_Pin|PDSG_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
    /*PB14-  CAN_INT*/ 
	GPIO_InitStructure.Pin			  = CAN_IN_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_Pull_Up;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Input;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(CAN_IN_Port, &GPIO_InitStructure);
	/*PB15-  KEY*/ 
	GPIO_InitStructure.Pin			  = KEY_DET_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_Pull_Up;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Input;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(KEY_DET_Port, &GPIO_InitStructure);
	/* PC6 FUSE_BLOW_*/
    GPIO_InitStructure.Pin			  = FUSE_BLOW_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(FUSE_BLOW_Port, &GPIO_InitStructure);
      /* PC7-8 no use*/
    GPIO_InitStructure.Pin			  = GPIO_PIN_7|GPIO_PIN_8;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);
     /*PC9-  CHG_OV2_DET*/ 
	GPIO_InitStructure.Pin			  = CHG_OV2_Pin;
    GPIO_InitStructure.GPIO_Pull 	  = GPIO_Pull_Up;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Input;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(CHG_OV2_Port, &GPIO_InitStructure);
    /* PA8-9-10 no use*/
    GPIO_InitStructure.Pin			  = GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
    /* Configure PA11-- CAN RX */
    GPIO_InitStructure.Pin       = CAN_RX_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Input;
    GPIO_InitStructure.GPIO_Pull = GPIO_Pull_Up;
    GPIO_InitStructure.GPIO_Alternate = GPIO_AF1_CAN;
    GPIO_InitPeripheral(CAN_RX_Port, &GPIO_InitStructure);
    /* Configure PA12-- CAN TX */
    GPIO_InitStructure.Pin        = CAN_TX_Pin;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pull = GPIO_No_Pull;
    GPIO_InitPeripheral(CAN_TX_Port, &GPIO_InitStructure);
     /* PA13- SWDIO*/
     /* PA14- SWCLK*/
    /* PA15 CAN VDD*/
    GPIO_InitStructure.Pin			  = MCAN_VDD_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(MCAN_VDD_Port, &GPIO_InitStructure);
	/* PC10 LED*/
    GPIO_InitStructure.Pin			  = SYS_LED_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(SYS_LED_Port, &GPIO_InitStructure);
	/* PC11 AFE_INT*/
    GPIO_InitStructure.Pin			  = AFE_ALTN_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Input;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(AFE_ALTN_Port, &GPIO_InitStructure);
    /* Configure UART Tx PC12 as alternate function push-pull */
	GPIO_InitStructure.Pin			  = UART5_TX_Pin;
	GPIO_InitStructure.GPIO_Mode      = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Alternate = UART5_TX_AF; // 
	GPIO_InitPeripheral(UART5_TX_Port, &GPIO_InitStructure);
	/* Configure UART Rx PD2 as alternate function push-pull */
	GPIO_InitStructure.Pin			  = UART5_RX_Pin;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_Pull_Up;
	GPIO_InitStructure.GPIO_Mode      = GPIO_Mode_Input;
	GPIO_InitStructure.GPIO_Alternate = UART5_RX_AF; // 
	GPIO_InitPeripheral(UART5_RX_Port, &GPIO_InitStructure);

    /* Configure SPI -------------------------------------*/
    /*!< Configure sFLASH_SPI pins: PB3--SCK */
    GPIO_InitStructure.Pin        = W25_SPI_CLK_Pin;
    GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Alternate = GPIO_AF1_SPI1;
    GPIO_InitPeripheral(W25_SPI_Port, &GPIO_InitStructure);

    /*!< Configure sFLASH_SPI pins: PB4--MISO */
    GPIO_InitStructure.Pin = W25_SPI_MISO_Pin;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Input;
    GPIO_InitStructure.GPIO_Alternate = GPIO_AF1_SPI1;
    GPIO_InitPeripheral(W25_SPI_Port, &GPIO_InitStructure);

    /*!< Configure sFLASH_SPI pins: PB5--MOSI */
    GPIO_InitStructure.Pin       = W25_SPI_MOSI_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Alternate = GPIO_AF0_SPI1;
    GPIO_InitPeripheral(W25_SPI_Port, &GPIO_InitStructure);

    /*!< Configure sFLASH_CS_PIN pin: sFLASH Card PB6--CS pin */
    GPIO_InitStructure.Pin       = W25_SPI_CS_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF; // GPIO_AF0_SPI1;
    GPIO_InitPeripheral(W25_SPI_Port, &GPIO_InitStructure);
     /*!< PB7--SPI_WP */
    GPIO_InitStructure.Pin       = W25_WRITE_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
    GPIO_InitPeripheral(W25_WRITE_Port, &GPIO_InitStructure);
     /* PB8-9 no use*/
    GPIO_InitStructure.Pin			  = GPIO_PIN_8|GPIO_PIN_9;
	GPIO_InitStructure.GPIO_Pull 	  = GPIO_No_Pull;
	GPIO_InitStructure.GPIO_Mode	  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;
	GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
    
	/* Configure analog */
	/* Configure output PP */
	/* unused pin set default PP output -> 空余引脚 */
	/* Configure input float */
	/* Configure input pull up */
      
	/* Configure output ---------------------------------*/
		/* Pack_En PC13*/
        /* PA3-NTC_EN*/
        /* PC4- */ 
        /* PB2- ID_EN*/
        /*PB12-  MCU_OVP*/ /*PB13-  ????*/  /*PB15-  5V_EN*/
        /*!< Configure sFLASH_CS_PIN pin: sFLASH Card PB6--CS pin */
        /*!< PB7--SPI_WP */
	/* Configure input ----------------------------------*/
	   /* PC0-Pack_AD*/
       /* PA0-PA1-PA2 NTC1~3_AD*/
    MCAN_VDD_ON(); 
	PACK_EN_ON();
	NTC_EN_ON();  
	OPA_BIAS_ON();
	ID_PWR_ON();
	FUSE_BLOW_OFF();
	SYS_LED_OFF();
	CAN_5V_ON();
	W25_SPI_NSS();	
	PDSG_OFF();	
}
void PortSWDInit(void)
{
#ifndef KEIL_DEBUG
	GPIO_InitType GPIO_InitStructure;

	static u8 swd_init = 0;

	if (swd_init == 1)
		return;

    GPIO_InitStruct(&GPIO_InitStructure);
    
	/* SWD口配置依据项目实际配置，默认模式：输出低电平 */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.Pin       = SWDIO_PIN|SWCLK_PIN;
    GPIO_InitPeripheral(SWD_PORT, &GPIO_InitStructure);

	/************************  未使用引脚，必须设置固定电平(低) ***********************/
	/************************  未使用引脚，必须设置固定电平(低) ***********************/
    GPIO_ResetBits(SWD_PORT, SWDIO_PIN);
	GPIO_ResetBits(SWD_PORT, SWCLK_PIN);
	swd_init = 1;
#endif
}

#if 0
/*****************************************************************************
 函 数 名  : PwmInit
 功能描述  : PWM初始化
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void PwmInit(void)
{
	OCInitType TIM_OCInitStructure;
	TIM_TimeBaseInitType TIM_TimeBaseStructure;

	TIM_InitTimBaseStruct(&TIM_TimeBaseStructure);
	/* TIMx configuration */
	TIM_TimeBaseStructure.ClkDiv    = 0x0;
	TIM_TimeBaseStructure.CntMode   = TIM_CNT_MODE_UP;
	
	TIM_TimeBaseStructure.Prescaler = PWM_CC_PSC;
	TIM_TimeBaseStructure.Period    = PWM_CC_PERIOD - 1;
	TIM_InitTimeBase(TIM5, &TIM_TimeBaseStructure);

	TIM_TimeBaseStructure.Prescaler = PWM_BZ_PSC;
	TIM_TimeBaseStructure.Period	= PWM_BZ_PERIOD - 1;
	TIM_InitTimeBase(TIM3, &TIM_TimeBaseStructure);

	TIM_InitOcStruct(&TIM_OCInitStructure);

	TIM_OCInitStructure.OcMode       = TIM_OCMODE_PWM1;
	TIM_OCInitStructure.Pulse        = 0;
	TIM_OCInitStructure.OutputState  = TIM_OUTPUT_STATE_ENABLE;
	
	/* CC_PWM configuration TIM5_CH4 */
	TIM_InitOc4(TIM5, &TIM_OCInitStructure);
	TIM_ConfigOc4Preload(TIM5, TIM_OC_PRE_LOAD_ENABLE);
	/* PWM_BZ configuration TIM3_CH2 */
	TIM_InitOc2(TIM3, &TIM_OCInitStructure);
	TIM_ConfigOc2Preload(TIM3, TIM_OC_PRE_LOAD_ENABLE);
	
    /* TIM3 counter enable */
	TIM_Enable(TIM3, ENABLE);
    /* TIM5 counter enable */
	TIM_Enable(TIM5, ENABLE);
	
#if 0
	// Test code
	PWM_CC_DUTY(PWM_CC_PERIOD / 4);			// PA8
	PWM_BZ_DUTY(PWM_BZ_PERIOD / 4);			// PC9
#endif
}
#endif
#if 0
/*******************************************************************************
 ** @ function name : CaptureInit
 ** @ Description   : 定时器捕获时基
 ** @ Input param   : void  
 ** @ Return Value  : 
*******************************************************************************/
void CaptureInit(void)
{
	TIM_TimeBaseInitType TIM_TimeBaseStructure;
	TIM_ICInitType TIM_ICInitStructure;

	TIM_InitTimBaseStruct(&TIM_TimeBaseStructure);
	TIM_TimeBaseStructure.ClkDiv    = 0x0;
	TIM_TimeBaseStructure.CntMode   = TIM_CNT_MODE_UP;
	TIM_TimeBaseStructure.Prescaler = 32 - 1;
	TIM_TimeBaseStructure.Period	= 65535;
	TIM_InitTimeBase(TIM2, &TIM_TimeBaseStructure);

//	TIM_InitIcStruct(&TIM_ICInitStructure);
	TIM_ICInitStructure.Channel 	= TIM_CH_1;
	TIM_ICInitStructure.IcPolarity	= TIM_IC_POLARITY_RISING;
	TIM_ICInitStructure.IcSelection = TIM_IC_SELECTION_DIRECTTI;
	TIM_ICInitStructure.IcPrescaler = TIM_IC_PSC_DIV1;
	TIM_ICInitStructure.IcFilter	= 0x0;
	TIM_ConfigPwmIc(TIM2, &TIM_ICInitStructure);

	/* Select the TIM2 Input Trigger: TI1FP1 */
	TIM_SelectInputTrig(TIM2, TIM_TRIG_SEL_TI1FP1);
	/* Select the slave Mode: Reset Mode */
	TIM_SelectSlaveMode(TIM2, TIM_SLAVE_MODE_RESET);
	/* Enable the Master/Slave Mode */
	TIM_SelectMasterSlaveMode(TIM2, TIM_MASTER_SLAVE_MODE_ENABLE);

	/* TIM disable counter */
	TIM_Enable(TIM2, DISABLE);
}

void CaptureSetState(FunctionalState Cmd)
{
	if(Cmd != DISABLE)
	{
		/* Clear TIM2 Capture compare interrupt pending bit */
		TIM_ClrIntPendingBit(TIM2, TIM_INT_CC1);
		/* Clear TIM2 update interrupt */
		TIM_ClrIntPendingBit(TIM2, TIM_INT_UPDATE);
		/* Enable the CC1 Interrupt Request */
		TIM_ConfigInt(TIM2, TIM_INT_CC1, ENABLE);
		/* Enable the UPDATE Interrupt Request */
		TIM_ConfigInt(TIM2, TIM_INT_UPDATE, ENABLE);
		/* TIM enable counter */
		TIM_Enable(TIM2, ENABLE);
	}
	else
	{
		/* TIM disable counter */
		TIM_Enable(TIM2, DISABLE);
		/* Clear TIM2 Capture compare interrupt pending bit */
		TIM_ClrIntPendingBit(TIM2, TIM_INT_CC1);
		/* Clear TIM2 update interrupt */
		TIM_ClrIntPendingBit(TIM2, TIM_INT_UPDATE);
	}
}
#endif

void LPUartOpen(LPUART_Module *USARTn, u32 BaudRate)
{
    /* 不可配置参数: 8 位数据字长度、 1 个停止位和 1 个奇偶校验位 */
    
	LPUART_InitType LPUART_InitStructure;
	/* USART configuration */
	LPUART_InitStructure.BaudRate			= BaudRate;
	LPUART_InitStructure.Parity				= LPUART_PE_NO;
	LPUART_InitStructure.HardwareFlowControl = LPUART_HFCTRL_NONE;
	LPUART_InitStructure.Mode				= LPUART_MODE_RX | LPUART_MODE_TX;
    LPUART_InitStructure.RtsThreshold        = LPUART_RTSTH_FIFOFU;
	/* Configure USART */
	LPUART_Init( &LPUART_InitStructure);

}

void LPUartSetState(LPUART_Module *USARTn, FunctionalState Cmd)
{
	if(Cmd == ENABLE)
	{
		/* Enable USART Receive and Transmit interrupts */
		LPUART_ClrFlag(LPUART_FLAG_FIFO_OV);
		LPUART_ClrFlag(LPUART_FLAG_FIFO_FU);
		LPUART_ClrFlag(LPUART_FLAG_FIFO_HF);
		LPUART_ClrFlag(LPUART_FLAG_FIFO_NE);
		LPUART_ClrFlag(LPUART_FLAG_TXC);
	}

    /* Enable LPUART Receive and Transmit interrupts */    
    LPUART_ConfigInt(LPUART_INT_FIFO_NE, Cmd);    
    LPUART_ConfigInt(LPUART_INT_TXC, Cmd);	
}

/*****************************************************************************
 函 数 名  : UartInit
 功能描述  : Uart初始化
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void UartOpen(USART_Module *USARTn, u32 BaudRate)
{
	USART_InitType USART_InitStructure;
	/* USART configuration */
	USART_InitStructure.BaudRate			= BaudRate;
	USART_InitStructure.WordLength			= USART_WL_8B;
	USART_InitStructure.StopBits			= USART_STPB_1;
	USART_InitStructure.Parity				= USART_PE_NO;
	USART_InitStructure.HardwareFlowControl = USART_HFCTRL_NONE;
	USART_InitStructure.Mode				= USART_MODE_RX | USART_MODE_TX;
	/* Configure USART */
	USART_Init(USARTn, &USART_InitStructure);
	/* Enable USART Receive and Transmit interrupts */
//	USART_ConfigInt(USARTn, USART_INT_RXDNE, ENABLE);
//	USART_ConfigInt(USARTn, USART_INT_IDLEF, ENABLE);
//	USART_ConfigInt(USARTn, USART_INT_TXDE, ENABLE);
//	USART_ConfigInt(USARTn, USART_INT_TXC, ENABLE);
	/* Enable the USART */
//	USART_Enable(USARTn, ENABLE);
}

void UartSetState(USART_Module *USARTn, FunctionalState Cmd)
{
	if(Cmd == ENABLE)
	{
		/* Enable USART Receive and Transmit interrupts */
		USART_ClrFlag(USARTn, USART_FLAG_TXC);
		USART_ClrFlag(USARTn, USART_FLAG_RXDNE);
	}

	USART_ConfigInt(USARTn, USART_INT_RXDNE, Cmd);
	USART_ConfigInt(USARTn, USART_INT_TXC, Cmd);
	/* Enable the USART */
	USART_Enable(USARTn, Cmd);
}



void UartInit(void)
{
	// USART5
	UartOpen(UART_DEBUG_PERIPH, 115200);
	UartSetState(UART_DEBUG_PERIPH, ENABLE);
}

//#ifdef RTC_PCF85063A
#if 1
/*****************************************************************************
 函 数 名  : I2CInit
 功能描述  : I2C初始化
 输入参数  : void
 返 回 值  :
*****************************************************************************/
static void I2CInit(void)
{
	I2C_SoftInit();
}
#endif
/**
 * @brief  DeInitializes the peripherals used by the SPI  driver.
 */
void SpiDeInit(SPI_Module* SPIx)
{
    GPIO_InitType GPIO_InitStructure;

    /*!< Disable the SPI  */
    SPI_Enable(SPIx, DISABLE);

    /*!< DeInitializes the SPI */
    SPI_I2S_DeInit(SPIx);
    
    /*!< DeInitializes the SPI IO */
	GPIO_InitStruct(&GPIO_InitStructure);
	
    /*!< Configure SPI pins: SCK */
    GPIO_InitStructure.Pin       = GPIO_PIN_5;
    GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);

    /*!< Configure SPI pins: MISO */
    GPIO_InitStructure.Pin = GPIO_PIN_6;
    GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);

    /*!< Configure SPI pins: MOSI */
    GPIO_InitStructure.Pin = GPIO_PIN_7;
    GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);

    /*!< Configure CS_PIN pin: CS pin */
    GPIO_InitStructure.Pin = GPIO_PIN_4;
    GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
    
}

/**
 * @brief  Initializes the peripherals used by the SPI  driver.
 */
void SpiInit(SPI_Module* SPIx)
{
    SPI_InitType SPI_InitStructure;

    /*!< SPI configuration */
    SPI_InitStructure.DataDirection = SPI_DIR_DOUBLELINE_FULLDUPLEX;
    SPI_InitStructure.SpiMode       = SPI_MODE_MASTER;
    SPI_InitStructure.DataLen       = SPI_DATA_SIZE_8BITS;
    SPI_InitStructure.CLKPOL        = SPI_CLKPOL_HIGH;
    SPI_InitStructure.CLKPHA        = SPI_CLKPHA_SECOND_EDGE;
    SPI_InitStructure.NSS           = SPI_NSS_SOFT;

    // 32M/2
    SPI_InitStructure.BaudRatePres = SPI_BR_PRESCALER_32;

    SPI_InitStructure.FirstBit = SPI_FB_MSB;
    SPI_InitStructure.CRCPoly  = 7;
    SPI_Init(SPIx, &SPI_InitStructure);

    /*!< Enable the SPI  */
    SPI_Enable(SPIx, ENABLE);
    
}
/*****************************************************************************
 函 数 名  : HwIntDisable
 功能描述  : 中断关闭
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void HwIntDisable(void)
{
	// disable interrupts
	__disable_irq();
}

/*****************************************************************************
 函 数 名  : HwIntEnable
 功能描述  : 中断开启
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void HwIntEnable(void)
{
	__enable_irq();
}

/*****************************************************************************
 函 数 名  : HwMcuReset
 功能描述  : MCU软件复位
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void HwMcuReset(void)
{
	__disable_irq();
	NVIC_SystemReset();
}

#if 0
/*****************************************************************************
 函 数 名  : CompInit
 功能描述  : 内部比较器设置
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void CompInit(void)
{
	COMP_InitType COMP_Initial;
	/* Set dac2. Enable Vref(3.3V/6bit:64) */
	COMP_SetRefScl(32, true,  0, false);
	COMP_StructInit(&COMP_Initial);
	COMP_Initial.InpSel     = COMP2_CTRL_INPSEL_PA3;
	COMP_Initial.InmSel     = COMP2_CTRL_INMSEL_VREF_VC2;
	COMP_Initial.SampWindow = 18;	// (0~31)
	COMP_Initial.Thresh     = 12;	// Thresh should be greater than half of SampWindow
	COMP_Init(COMP2, &COMP_Initial);
	COMP_SetIntEn(COMP_INTEN_CMP2IEN);
	/* enable comp2 */
	COMP_Enable(COMP2, ENABLE);
}
#endif

/*****************************************************************************
 函 数 名  : IntPriorityInit
 功能描述  : 中断优先级设置
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void InterruptConfig(void)
{
	NVIC_InitType NVIC_InitStructure;
	
	NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
#if 0	
	/* Enable the USART1 Interrupt */
	NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_Init(&NVIC_InitStructure);

	/* Enable the USART2 Interrupt */
	NVIC_InitStructure.NVIC_IRQChannel                   = USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_Init(&NVIC_InitStructure);
#endif
	/* Enable the USART5 Interrupt */
	NVIC_InitStructure.NVIC_IRQChannel                   = UART5_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_Init(&NVIC_InitStructure);
#if 0
	/* Enable the UART4 Interrupt */
	NVIC_InitStructure.NVIC_IRQChannel                   = UART4_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_Init(&NVIC_InitStructure);
#endif	
	/* Enable the LPUART Interrupt */
//	NVIC_InitStructure.NVIC_IRQChannel                   = LPUART_IRQn;
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
//	NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
//	NVIC_Init(&NVIC_InitStructure);

	/* Enable the ADC Interrupt */
	NVIC_InitStructure.NVIC_IRQChannel                   = ADC_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_Init(&NVIC_InitStructure);

}

/*****************************************************************************
 函 数 名  : HwDataUnlock
 功能描述  : 写数据前需执行解锁
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void HwDataUnlock(void)
{
//	AdcConvertStop();
	__disable_irq();
	/* Unlocks the FLASH Program Erase Controller */
	FLASH_Unlock();
}

/*****************************************************************************
 函 数 名  : HwDataLock
 功能描述  : 写数据完成后需执行上锁保护
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void HwDataLock(void)
{
	/* Locks the FLASH Program Erase Controller */
	FLASH_Lock();
	__enable_irq();
}
u8 HwDataRead(u32 Addr, u32 *pData, u16 Len)
{
	u16 i;
	volatile u32* AddrPt;

	if ((Addr&0x0000003) != 0)
	{
		return ERROR;				// request address align 4
	}

	if ((Addr+Len*4) > FLASH_DATA_SIZE)
	{
		return ERROR;				// request data area right
	}

	AddrPt = (u32 *)(FLASH_DATA_BASE_ADDR + Addr);
	for (i=0; i<Len; i++)
	{
		*pData = *AddrPt;
		pData++;
		AddrPt++;
	}

	return SUCCESS;
}

u8 HwDataReadRandom(u32 Addr, u32 *pData, u16 Len)
{
	u16 i;
	volatile u32* AddrPt;

	if ((Addr&0x0000003) != 0)
	{
		return ERROR;				// request address align 4
	}

	AddrPt = (u32 *)Addr;

	for (i=0; i<Len; i++)
	{
		*pData = *AddrPt;
		pData++;
		AddrPt++;
	}

	return SUCCESS;
}

u8 HwDataPageWrite(u32 Addr, u32 *pData, u16 Len)
{
	u8 ret, trycnt;
	u16 i;	
	u32 ProAddr;

	/* check input info */
	if ((Addr&(FLASH_PAGE_SIZE-1)) != 0)
	{
		return ERROR;				// request address if page first address
	}

	if ((Addr+Len*4) > FLASH_DATA_SIZE)
	{
		return ERROR;				// request data area right
	}

	ProAddr = FLASH_DATA_BASE_ADDR + Addr;

	/* do erase */
	trycnt = 0;
	do
	{
		ret = FLASH_EraseOnePage(ProAddr);
	}
	while((ret!=FLASH_COMPL) && (trycnt++<5));
	
	if (ret != FLASH_COMPL)
		return ERROR;

	/* do program */
	for (i=0; i<Len; i++)
	{
		trycnt = 0;
		do
		{
			ret = FLASH_ProgramWord(ProAddr, *pData);
			
			__NOP();__NOP();__NOP();__NOP();
			
			if (*(__IO u32*)ProAddr != *pData)
			{
				ret = FLASH_ERR_EV;
			}
		}while((ret!=FLASH_COMPL) && (trycnt++<5));
		
		if (ret != FLASH_COMPL)
			return ERROR;
		
		ProAddr += 4;
		pData++;
	}
	
	return SUCCESS;
}

static u32 FlashPGBuf[FLASH_PAGE_SIZE/4];
u8 HwDataPageWriteRandom(u32 Addr, u32 *pData, u16 Len)
{
    u8 ret, trycnt;
    u16 i, num;	
    u32 ProAddr, PageAddr;

#if 0
    /* check input info */
    if ((Addr&(FLASH_PAGE_SIZE/2-1)) != 0)      // 首地址应为页起始地址or半页地址
    {
        return ERROR;				// request address if page first address
    }
#endif

#if 1
    if ((Len*4) > FLASH_PAGE_SIZE)			
    {
        return ERROR;				// request data area right
    }
#endif

#if 1
	/* check same data to return */
	ret = 0;
    for (i=0; i<Len; i++)
    {
        if (*(__IO u32*)(Addr+i*4) != *(pData+i))
        {
        	ret = 1;
            break;
        }
    }
    if (ret == 0)
    {
    	return SUCCESS;
    }
#endif

	/* update buf data */
	PageAddr = Addr&(~((u32)FLASH_PAGE_SIZE-1));
	for (i=0; i<FLASH_PAGE_SIZE/4; i++)
	{
		FlashPGBuf[i] = *(__IO u32*)(PageAddr+i*4);
	}
	i = (Addr-PageAddr)/4;
	num = i+Len;
	for (; i<num; i++)
	{
		FlashPGBuf[i] = *pData;
		pData++;
	}

    /* do erase */
    trycnt = 0;
    do
    {
        ret = FLASH_EraseOnePage(PageAddr);
    }
    while((ret!=FLASH_COMPL) && (trycnt++<5));
    
    if (ret != FLASH_COMPL)
		return ERROR;    

    /* do program */
    ProAddr = PageAddr;
    for (i=0; i<FLASH_PAGE_SIZE/4; i++)
    {
        trycnt = 0;
        do
        {
            ret = FLASH_ProgramWord(ProAddr, FlashPGBuf[i]);
            
            __NOP();__NOP();__NOP();__NOP();
            
            if (*(__IO u32*)ProAddr != FlashPGBuf[i])
            {
                ret = FLASH_ERR_EV;
            }
        }while((ret!=FLASH_COMPL) && (trycnt++<5));
        
        if (ret != FLASH_COMPL)
            return ERROR;
        
        ProAddr += 4;
    }
    
    return SUCCESS;
}

#if 0
u8 HwDataRead(u32 Addr, u32 *pData, u16 Len)
{
	u16 i;
	volatile u32 *AddrPt;

	if((Addr & 0x0000003) != 0)
	{
		return ERROR;		// request address align 4
	}

	AddrPt = (u32 *)Addr;

	for(i = 0; i < Len; i++)
	{
		*pData = *AddrPt;
		pData++;
		AddrPt++;
	}

	return SUCCESS;
}

u8 HwDataPageWrite(u32 Addr, u32 *pData, u16 Len)
{
	u8 ret, trycnt;
	u16 i;
	u32 ProAddr;

	/* check input info */
	if((Addr & (FLASH_PAGE_SIZE - 1)) != 0)
	{
		return ERROR;	// request address if page first address
	}

	if((Len * 4) > FLASH_PAGE_SIZE)
	{
		return ERROR;	// request data area right
	}

	ProAddr = Addr;
	/* do erase */
	trycnt = 0;

	do
	{
		ret = FLASH_EraseOnePage(ProAddr);
	}
	while((ret != FLASH_COMPL) && (trycnt++ < 5));

	if(ret != FLASH_COMPL)
	{
		return ERROR;
	}

	/* do program */
	for(i = 0; i < Len; i++)
	{
		trycnt = 0;

		do
		{
			ret = FLASH_ProgramWord(ProAddr, *pData);
			__NOP();
			__NOP();
			__NOP();
			__NOP();

			if(*(__IO u32 *)ProAddr != *pData)
			{
				ret = FLASH_ERR_EV;
			}
		}
		while((ret != FLASH_COMPL) && (trycnt++ < 5));

		if(ret != FLASH_COMPL)
		{
			return ERROR;
		}

		ProAddr += 4;
		pData++;
	}

	return SUCCESS;
}
#endif


void HwCompOpamInit(void)
{
#if 1
	OPAMP_InitType OPAMP_Initial;    
    OPAMP_StructInit(&OPAMP_Initial);
    
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_OPAMP, ENABLE); 
    
    OPAMP_Initial.Mod   = OPAMP_CS_EXT_OPAMP;
//    OPAMP_Initial.Gain  = OPAMP_CS_PGA_GAIN_16;
//    OPAMP_Init(OPAMP1, &OPAMP_Initial);
    OPAMP_Init(OPAMP2, &OPAMP_Initial);
    
    OPAMP_SetVpSel(OPAMP2, OPAMP2_CS_VPSEL_PA7);
    OPAMP_SetVmSel(OPAMP2, OPAMP2_CS_VMSEL_PC5);
	OPAMP_SetVpSecondSel(OPAMP2, OPAMP2_CS_VPSSEL_NC);
	OPAMP_SetVmSecondSel(OPAMP2, OPAMP2_CS_VMSSEL_FLOAT); //?????????????

    OPAMP_Enable(OPAMP2, ENABLE);
#endif
}
/*****************************************************************************
 函 数 名  : HwMcuInit
 功能描述  : MCU硬件模块初始化总入口
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void HwMcuInit(void)
{
	ClkInit();
#ifndef KEIL_DEBUG
	WdtInit();
#endif
	PortInit();
	AdcInit();
	I2CInit();
	UartInit();
	SpiInit(SPI1);	
	HwCompOpamInit();		
	InterruptConfig();
	SwCanInit();
}

