/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : AdcConvert.c
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/22
  Last Modified :
  Description   : ADC conversion with DMA function
  Function List :
  History       :
  1.Date        : 2022/9/22
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/

#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
#include "AdcConvert.h"
#include "kc61304h.h"
#include "DataFlash.h"

/*******************************************************************************/
#define ADC_NTC_FAULT_MAX			4080	// 126.5
#define ADC_NTC_FAULT_MIN			200		// -40.2

/*******************************************************************************/
#define ADC_CONVERT_TIME			10

#define ADC_VALUE_MAX				4096
#define ADC_VOLT_VDDA				3300
#define ADBIT                   	4096

#define PACK_VOL_GAIN				103/5	// 100k:5.1k

/*******************************************************************************/
const uint8_t ADC_CHANNEL_TABLE[ADC_INDEX_NUM] =
{
	ADC_CELL_NTC1, ADC_CELL_NTC2, ADC_CELL_NTC3,ADC_MOS_NTC1,ADC_MOS_NTC2,ADC_MOS_NTC3, ADC_OPA_CUR, ADC_ID_PWR, ADC_PACK_VOL
};

/*******************************************************************************/
static volatile uint8_t adcIsStop = 0;
static volatile uint16_t AdcConvertedTable[ADC_INDEX_NUM * ADC_CONVERT_TIME];

volatile uint16_t AdcConvertedValue[ADC_INDEX_NUM];
extern t_KC61304H_CHIP qcgChip;
#if(MUL_BAG_ENABLE == 1)
uint16_t BatNtcTempMax = 2931;
uint16_t BatNtcTempMin = 2931;
#endif
/*******************************************************************************/
void AdcInit(void)
{
	uint8_t i;
	ADC_InitType ADC_InitStructure;
	DMA_InitType DMA_InitStructure;

	/* DMA channel1 configuration */
	DMA_DeInit(DMA_CH1);
	DMA_InitStructure.PeriphAddr     = (uint32_t)&ADC->DAT;
	DMA_InitStructure.MemAddr        = (uint32_t)AdcConvertedTable;
	DMA_InitStructure.Direction      = DMA_DIR_PERIPH_SRC;
	DMA_InitStructure.BufSize        = (ADC_INDEX_NUM * ADC_CONVERT_TIME);
	DMA_InitStructure.PeriphInc      = DMA_PERIPH_INC_DISABLE;
	DMA_InitStructure.DMA_MemoryInc  = DMA_MEM_INC_ENABLE;
	DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_SIZE_HALFWORD;
	DMA_InitStructure.MemDataSize    = DMA_MemoryDataSize_HalfWord;
	DMA_InitStructure.CircularMode   = DMA_MODE_CIRCULAR;
	DMA_InitStructure.Priority       = DMA_PRIORITY_HIGH;
	DMA_InitStructure.Mem2Mem        = DMA_M2M_DISABLE;
	DMA_Init(DMA_CH1, &DMA_InitStructure);
	DMA_RequestRemap(DMA_REMAP_ADC1, DMA, DMA_CH1, ENABLE);
	/* Enable DMA channel1 */
	DMA_EnableChannel(DMA_CH1, ENABLE);
	
	/* ADC configuration */
	ADC_InitStructure.MultiChEn      = ENABLE;
	ADC_InitStructure.ContinueConvEn = ENABLE;
	ADC_InitStructure.ExtTrigSelect  = ADC_EXT_TRIGCONV_NONE;
	ADC_InitStructure.DatAlign       = ADC_DAT_ALIGN_R;
	ADC_InitStructure.ChsNumber      = ADC_INDEX_NUM;
	ADC_Init(ADC, &ADC_InitStructure);

	/* ADC1 regular channel configuration */
	for(i = 0; i < ADC_INDEX_NUM; i++)
	{
		ADC_ConfigRegularChannel(ADC, ADC_CHANNEL_TABLE[i], 1 + i, ADC_SAMP_TIME_239CYCLES5);
	}

	/* Regular discontinuous mode channel number configuration */
//	ADC_ConfigDiscModeChannelCount(ADC, ADC_INDEX_NUM);
//	/* Enable regular discontinuous mode */
//	ADC_EnableDiscMode(ADC, ENABLE);
	/* Enable ADC external trigger conversion */
//	ADC_EnableExternalTrigConv(ADC, ENABLE);
	/* Clear ADC_FLAG_ENDC End of conversion flag */
//	ADC_ClearFlag(ADC, ADC_FLAG_ENDC);
//	ADC_ClearFlag(ADC, ADC_FLAG_STR);
	/* Enable EOC interrupt */
//	ADC_ConfigInt(ADC, ADC_INT_ENDC, ENABLE);
	/* Enable ADC DMA */
	ADC_EnableDMA(ADC, ENABLE);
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

void AdcConvertStop(void)
{
	adcIsStop = true;
	Delay10us(20);		// (10 us)*20 = 200 us -> (239.5+12.5)/(64/4)*8 <= 126 us
}

void AdcConvertStart(void)
{
	if(adcIsStop == false)
	{
		ADC_EnableSoftwareStartConv(ADC, ENABLE);
	}
}

/*****************************************************************************
 函 数 名  : ADRead_DMA
 功能描述  : AD读取函数，采10次，去最大、最小值，取8次平均
 输入参数  : u8 channel  AD通道
 返 回 值  : 读取的AD值
*****************************************************************************/
void AdcGetConvertedValue(void)
{
	uint8_t i;
	uint8_t index;
	uint16_t tempValue;
	uint16_t minValue;
	uint16_t maxValue;
	uint16_t sumValue;

	if(adcIsStop == true)
	{
//		adcIsStop = false;
//		AdcConvertStart();
		return;
	}

	for(index = 0; index < ADC_INDEX_NUM; index++)
	{
		minValue = ADC_VALUE_MAX;
		maxValue = 0;
		sumValue = 0;

		for(i = 0; i < ADC_CONVERT_TIME; i++)
		{
			tempValue = AdcConvertedTable[i * ADC_INDEX_NUM + index];
			tempValue &= (ADC_VALUE_MAX - 1);

			if(tempValue > maxValue)
			{
				maxValue = tempValue;
			}

			if(tempValue < minValue)
			{
				minValue = tempValue;
			}

			sumValue += tempValue;
		}

		sumValue = sumValue - maxValue - minValue;
		AdcConvertedValue[index] = sumValue / (ADC_CONVERT_TIME - 2);
	}
}


#define BAT_NTC_AD(R)				((u16)((unsigned long long int)R*(u32)ADBIT/(unsigned long long int)(R+4700)))

#define BAT_NTC_P120				BAT_NTC_AD(601)					// 120
#define BAT_NTC_P110				BAT_NTC_AD(762)					// 110
#define BAT_NTC_P100				BAT_NTC_AD(977)					// 100
#define BAT_NTC_P90					BAT_NTC_AD(1268)				// 90
#define BAT_NTC_P80					BAT_NTC_AD(1667)				// 80
#define BAT_NTC_P70					BAT_NTC_AD(2222)				// 70
#define BAT_NTC_P60					BAT_NTC_AD(3007)				// 60
#define BAT_NTC_P50					BAT_NTC_AD(4160)				// 50
#define BAT_NTC_P40					BAT_NTC_AD(5801)				// 40
#define BAT_NTC_P30					BAT_NTC_AD(8295)				// 30
#define BAT_NTC_P20					BAT_NTC_AD(12119)				// 20
#define BAT_NTC_P10					BAT_NTC_AD(18105)				// 10
#define BAT_NTC_P0					BAT_NTC_AD(27655)				// 0
#define BAT_NTC_N10 				BAT_NTC_AD(43485)				// -10
#define BAT_NTC_N20 				BAT_NTC_AD(70511)				// -20
#define BAT_NTC_N30 				BAT_NTC_AD(118449)				// -30
#define BAT_NTC_N40 				BAT_NTC_AD(206449)				// -40


#define MOS_NTC_AD(R) 				((u16)((unsigned long long int)R*(u32)ADBIT/(unsigned long long int)(R+4700)))
#define MOS_NTC_P120				MOS_NTC_AD(583)					// 120
#define MOS_NTC_P110				MOS_NTC_AD(742)					// 110
#define MOS_NTC_P100				MOS_NTC_AD(954)					// 100
#define MOS_NTC_P90					MOS_NTC_AD(1241)				// 90
#define MOS_NTC_P80					MOS_NTC_AD(1636)				// 80
#define MOS_NTC_P70					MOS_NTC_AD(2187)				// 70
#define MOS_NTC_P60					MOS_NTC_AD(2970)				// 60
#define MOS_NTC_P50					MOS_NTC_AD(4101)				// 50
#define MOS_NTC_P40					MOS_NTC_AD(5768)				// 40
#define MOS_NTC_P30					MOS_NTC_AD(8278)				// 30
#define MOS_NTC_P20					MOS_NTC_AD(12150)				// 20
#define MOS_NTC_P10					MOS_NTC_AD(18280)				// 10
#define MOS_NTC_P0					MOS_NTC_AD(28267)				// 0
#define MOS_NTC_N10 				MOS_NTC_AD(45067)				// -10
#define MOS_NTC_N20 				MOS_NTC_AD(74353)				// -20
#define MOS_NTC_N30 				MOS_NTC_AD(127475)				// -30
#define MOS_NTC_N40 				MOS_NTC_AD(228237)				// -40

#define TABLE_MAX		17 
/* K氏温度表，单位0.1K，摄氏温度 T = TempK - 2731。分别对应80、60、40、20、0、-20℃的K氏温度 */
const u16 TempKTable[TABLE_MAX] = 
{
    (120*10 + TMP_0C_01K), (110*10 + TMP_0C_01K), (100*10 + TMP_0C_01K), (90*10 + TMP_0C_01K),
	(80*10 + TMP_0C_01K),  (70*10 + TMP_0C_01K),  (60*10 + TMP_0C_01K),  (50*10 + TMP_0C_01K),
	(40*10 + TMP_0C_01K),  (30*10 + TMP_0C_01K),  (20*10 + TMP_0C_01K),  (10*10 + TMP_0C_01K),
	(0*10 + TMP_0C_01K),   (-10*10 + TMP_0C_01K), (-20*10 + TMP_0C_01K), (-30*10 + TMP_0C_01K),
	(-40*10 + TMP_0C_01K)
};

/* NTC对应阻值表，输入不同温度点下对应的阻值。分别对应80、60、40、20、0、-20℃的NTC阻值 */
const u16 AdcNtcTable[2][TABLE_MAX] = 
{   
{	BAT_NTC_P120, BAT_NTC_P110, BAT_NTC_P100, BAT_NTC_P90,
	BAT_NTC_P80,  BAT_NTC_P70,  BAT_NTC_P60,  BAT_NTC_P50,
	BAT_NTC_P40,  BAT_NTC_P30,  BAT_NTC_P20,  BAT_NTC_P10,
	BAT_NTC_P0,   BAT_NTC_N10,  BAT_NTC_N20,  BAT_NTC_N30,
	BAT_NTC_N40   }, 
{   MOS_NTC_P120, MOS_NTC_P110, MOS_NTC_P100, MOS_NTC_P90,
	MOS_NTC_P80,  MOS_NTC_P70,  MOS_NTC_P60,  MOS_NTC_P50,
	MOS_NTC_P40,  MOS_NTC_P30,  MOS_NTC_P20,  MOS_NTC_P10,
	MOS_NTC_P0,   MOS_NTC_N10,  MOS_NTC_N20,  MOS_NTC_N30,
	MOS_NTC_N40	},
};

/*****************************************************************************
 函 数 名  : AdcNtcToTempK
 功能描述  : NTC温度换算函数，查表法
 输入参数  : 
 			u16 AdcNtc: NTC的AD值 
 返 回 值  : 
 			u16，K氏温度返回值，0.1K
*****************************************************************************/
u16 AdcNtcToTempK(u8 NtcType, u16 AdcNtc)
{
	u8 i;
	u16 ad_diff, temp_dif, temp_k;
    if(NtcType>1)
        NtcType = 0;

	if (AdcNtc <= AdcNtcTable[NtcType][0])
		temp_k = TempKTable[0];	
	else
	{
		for (i = 1; i < TABLE_MAX; i++)
		{
			if(AdcNtc <= AdcNtcTable[NtcType][i])
				break;
		}

		if (i == TABLE_MAX)
			temp_k = TempKTable[TABLE_MAX-1];
		else
		{
			ad_diff = AdcNtc - AdcNtcTable[NtcType][i-1];
			temp_dif = (u16)((u32)ad_diff*(u32)(TempKTable[i-1] - TempKTable[i])/(u32)(AdcNtcTable[NtcType][i] - AdcNtcTable[NtcType][i-1]));
			temp_k = (TempKTable[i-1] - temp_dif);
		}
	}

	return temp_k;
}

void AdcTemperatureGet(void)
{
	uint8_t i;
	uint16_t NtcAd;
    uint32_t MinTemp = 0xFFFFFFFF;
    uint32_t MaxTemp = 0;
    
    NtcAd = AdcConvertedValue[ADC_INDEX_V1_CELL_NTC];
	NtcAd = (NtcAd > ADBIT)?0:NtcAd;
	BmsData.PackNtcK[0] = AdcNtcToTempK(0, NtcAd);
    
    NtcAd = AdcConvertedValue[ADC_INDEX_V2_CELL_NTC];
	NtcAd = (NtcAd > ADBIT)?0:NtcAd;
	BmsData.PackNtcK[1] = AdcNtcToTempK(0, NtcAd);
    
	NtcAd = AdcConvertedValue[ADC_INDEX_V3_CELL_NTC];
	NtcAd = (NtcAd > ADBIT)?0:NtcAd;
	BmsData.PackNtcK[2] = AdcNtcToTempK(0, NtcAd);

    for(i = 0;i < PACK_NTC_NUM;i++)
    {	
		if (MinTemp > BmsData.PackNtcK[i])
		{
			BmsData.PackNtcMinIndex= i;
			MinTemp = BmsData.PackNtcK[i];
		}
		if (MaxTemp < BmsData.PackNtcK[i])
		{
			MaxTemp = BmsData.PackNtcK[i];
			BmsData.PackNtcMaxIndex= i;
		}		
	}
	///////////////////////////////////////////////////////////
	NtcAd = AdcConvertedValue[ADC_INDEX_V1_MOS_NTC];
	NtcAd = (NtcAd > ADBIT)?0:NtcAd;
	BmsData.MosNtcK[0] = AdcNtcToTempK(1, NtcAd);
	
	NtcAd = AdcConvertedValue[ADC_INDEX_V2_MOS_NTC];
	NtcAd = (NtcAd > ADBIT)?0:NtcAd;
	BmsData.MosNtcK[1] = AdcNtcToTempK(1, NtcAd);
    
    NtcAd = AdcConvertedValue[ADC_INDEX_V3_MOS_NTC];
	NtcAd = (NtcAd > ADBIT)?0:NtcAd;
	BmsData.PreRNtcK = AdcNtcToTempK(1, NtcAd);						// 

    MinTemp = 0xFFFFFFFF;
    MaxTemp = 0;
    for(i = 0;i < MOS_NTC_NUM;i++)
    {
		if (MinTemp > BmsData.MosNtcK[i])
		{
			BmsData.MosNtcMinIndex= i;
			MinTemp = BmsData.MosNtcK[i];
		}
		if (MaxTemp < BmsData.MosNtcK[i])
		{
			MaxTemp = BmsData.MosNtcK[i];
			BmsData.MosNtcMaxIndex= i;
		}
	}
	
    #if(MUL_BAG_ENABLE == 1)
	    BatNtcTempMax =  MaxTemp;
	    BatNtcTempMin =  MinTemp;
    #endif
}

void AdcGetPackVol(void)
{
	u16 PackVolAD;
	
	PackVolAD = AdcConvertedValue[ADC_INDEX_V6_PACK];
	PackVol = (u16)((u32)PackVolAD * ADC_VOLT_VDDA / ADBIT * PACK_VOL_GAIN);	// 电阻分压比:100:5.1
    
    
    // 更新Vpack 注：AFE采样的端口电压精度更高，所以还是用AFE采端口电压
//	BmsData.PackVoltage = PackVol; 
//	BmsData.ChargerVoltage = BmsData.PackVoltage;
}

void AdcGetOpaCur(void)
{
	u32 CurAD;
    uint8_t i;
	uint8_t index;
	uint32_t tempValue;
	uint32_t minValue;
	uint32_t maxValue;
	uint32_t sumValue;
	for(index = 0; index < 10; index++)
	{
		minValue = 65536;
		maxValue = 0;
		sumValue = 0;
		for(i = 0; i < 10; i++)
		{
			tempValue = AdcConvertedValue[ADC_INDEX_OPA_CUR];
			tempValue &= (65536 - 1);
			if(tempValue > maxValue)
			{
				maxValue = tempValue;
			}
			if(tempValue < minValue)
			{
				minValue = tempValue;
			}
			sumValue += tempValue;
		}

		sumValue = sumValue - maxValue - minValue;
		CurAD = sumValue / (10 - 2);
	}
    OpaCur = (CurAD * OPA_CUR_GAIN); 									// =AD/4095*3300/25/0.5mO	
}

/* 
CAN ID范围
1.29V ~1.7V 并包pack1 
1.7V ~ 2.1V   并包pack2
单包状态 外部无电阻分压，直接短接
*/
u8 AdcGetIdNum(void)
{
	u16 CurAD;
	
	CurAD = AdcConvertedValue[ADC_INDEX_V5_ID_PWR];
	ZnyTest1 = CurAD;
    /* 1.29V ~1.7V或者单包状态下，返回1号的ID */
	if( CurAD <= 2100)							//   <1.7V     小于47K  
	{
		return 1;
	}
     /* 1.7V ~ 2.1V 返回2号包ID */
	else if(CurAD > 2100 && CurAD < 2610)					// 1.7~2.1v 47K~84K
	{
		return 2;
	}
	return 0;
}





