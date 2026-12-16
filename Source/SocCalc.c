
#include "SocCalc.h"
#include "SleepCtrl.h"
#include "BmsCtrl.h"
#include "DataFlash.h"

typedef struct
{
    unsigned char	FlagDir;      
    unsigned long 	DeltaValue;    
    unsigned long 	AhIntglBak;    
    unsigned char 	FlagAhIntglBak; 
    unsigned short 	TimeInterval;   
    unsigned char 	EstmatType;
    unsigned char 	Cnt;
	  volatile unsigned char OcvOnce;
	unsigned char 	DisSmoothFlag;
	unsigned long 	CurrFrostCap;
	
	unsigned long NoUse;
} str_SOCSmooth;

str_SOCSmooth		SOCSmooth;

str_SocInputData 	SocInputData;
str_SocAhCnt		SocAhCnt;
str_SocDataStore	SocDataStore;
str_SocDataStore	SocDataStoreFlash;

//static unsigned long 	SlpTime = 0;
static unsigned long 	ChgCapmAh = 0;
//static unsigned long 	SelfLoss = 0;
unsigned char 	StudyFlag = 0;
static unsigned long 	ChgAhCnt = 0;
static unsigned long 	DchAhCnt = 0;
static unsigned long 	ChgAhAcc = 0;
static unsigned long 	chgAhAccBak = 0;
static unsigned long 	DchAhAcc = 0;
static unsigned long 	DchAhAccBak = 0;
static unsigned short 	sTempSoc = 0;

#define MIN_SOH_VALUE 60//80
#define CYCLE_SOH_NUM 10//5
#define MAX_CYC_VALUE  2000//1400      //依CYC_VALUE数据修改
#define MIN_CYC_VALUE  200//140
unsigned short    CYC_VALUE[CYCLE_SOH_NUM]  = {  200,  400, 600,  800, 1000, 1200, 1400, 1600, 1800, 2000};
//unsigned short    CYC_VALUE[8]  = {  140,  280, 420,  560,  700,  840,  980, 1400};
//unsigned short PctCYC_VALUE[8]  = {10000, 9900,9800, 9600, 9400, 9200, 8900, 8000}; 
unsigned short PctCYC_VALUE[CYCLE_SOH_NUM]  = {10000, 9800, 9500, 9200, 8800, 8400,8000, 7400, 6800, 6000};

#if 0
unsigned short    SOC_VALUE[13]  = {   0,   50,  100,  150,  200,  300,  400, 500, 600, 700, 800, 900,1000};
unsigned short    OCV_VALUE[13]  = {3060, 3433, 3486, 3526, 3562, 3621, 3669,3726,3815,3952,4075,4189,4287}; 
#endif

#define SOC_DIR_MINUS            0
#define SOC_DIR_PLUS             1

#define ADDR_BAT_SOC			((unsigned long)0x0800F400)

//#define SOC_CURRENT_MDF_CAY		// 使能电流因子修正SOC
#define SOC_VOLTAGE_MDF_CAY		// 使能电压修正SOC
#define SOC_TEMP_MDF_CAY		// 使能温度修正SOC


unsigned char SocUvLock = 0;
unsigned short VOL_2_HIGH = 3600;

#define SmoothCurr		300	//300mA	// 该值*1等于实际电流
#define SmoothVolt		20//mV  //修正电压阈值


#define VOL_1_HIGH  	3500
//#define VOL_2_HIGH  	3430
#define VOL_3_HIGH  	3540
#define VOL_L_HIGH  	3550


#define SOC_1_HIGH  	960
#define SOC_2_HIGH  	990
#define SOC_3_HIGH  	999
#define SOC_L_HIGH  	500

#define TYPE_NULL		0
#define TYPE_1_HIGH  	1
#define TYPE_2_HIGH  	2
#define TYPE_3_HIGH  	3
#define TYPE_L_HIGH  	4

#define VOL_1_LOW  		2870
#define VOL_2_LOW		2800
#define VOL_3_LOW		2800
#define VOL_L_LOW		3000

#define SOC_1_LOW		60
#define SOC_2_LOW		30
#define SOC_3_LOW		10
#define SOC_L_LOW		500

#define TYPE_1_LOW		5
#define TYPE_2_LOW		6
#define TYPE_3_LOW		7
#define TYPE_L_LOW		8
#define TYPE_OCV		9

#define CV_CutCurr		2000

#define StdCur			1000	
#define SlpLoss			900	
#define StdLoss			2000	
#define OcvTime			3600	

#define SOC_mAH_FACTOR			((unsigned long)(14400)) 	
#define AH_ABNORMAL_VALUE       500     


#define BatMinSOH		60
#define BatMaxCycle 	3000

#define TIME_20S		80
#define TIME_10S		40
#define TIME_5S			20
#define TIME_4S			16
#define TIME_3S			12
#define TIME_2S			8
#define TIME_1S			4
unsigned long TempSocCap = 0;

#ifdef SOC_TEMP_MDF_CAY
u16  TEMP_VALUE[7] =  {2731+200,2731+100,2731+50,2731+0,2731-50,2731-100,2731-200};//温度值 //
u16  PCTT_VALUE[7] =  {1000,1030,1070,1120,1180,1260,1400};                         //修正比例//
/**
 * 根据温度值进行线性插值计算修正比例
 * @param temp 输入的温度值
 * @return 插值计算得到的修正比例值
 */
u16 Temp_Pctt(u16 temp) 
{
    unsigned char i;
    
    // 如果温度值大于最大温度值，返回最大温度对应的修正比例
    if (temp >= TEMP_VALUE[0]) {
        return PCTT_VALUE[0];
    }
    
    // 如果温度值小于最小温度值，返回最小温度对应的修正比例
    if (temp <= TEMP_VALUE[6]) {
        return PCTT_VALUE[6];
    }
    
    // 查找温度值所在的区间
    for (i = 0; i < 6; i++) {
        if (temp >= TEMP_VALUE[i+1] && temp <= TEMP_VALUE[i]) {
            // 线性插值计算
            // PCTT = PCTT[i+1] + (temp - TEMP[i+1]) * (PCTT[i] - PCTT[i+1]) / (TEMP[i] - TEMP[i+1])
             u16 delta_temp = TEMP_VALUE[i] - TEMP_VALUE[i+1];
             u16 delta_pctt = PCTT_VALUE[i+1] - PCTT_VALUE[i];
             u16 temp_diff = temp - TEMP_VALUE[i+1];
            
            // 为避免整数除法截断误差，先乘后除
            return PCTT_VALUE[i+1] - (temp_diff * delta_pctt) / delta_temp;
        }
    }
    
    // 如果没有找到合适的区间，返回默认值（实际上不会执行到这里）
    return PCTT_VALUE[0];
}

unsigned long update_llwd_by_temp(u16 temp, unsigned long delta_ah)
{
    static u16 accumulator = 0;  // 静态累积器，保留小数部分
    u16 adjustment = 0;
    // 获取温度百分比
    u16 temp_soc_pct = Temp_Pctt(temp);
    
    if (temp_soc_pct > 1000) 
    {
        // 使用64位整数避免乘法溢出
        u32 temp = (u32)delta_ah * temp_soc_pct;
        
        // 计算调整量（增量）
        u16 new_value = temp / 1000;
        adjustment = new_value - delta_ah;
        
        // 计算小数部分的等效整数
        u16 fractional = temp % 1000;
        
        // 累积小数部分
        accumulator += fractional;
        
        // 当累积值超过1000时，增加调整量
        if (accumulator >= 1000) {
            adjustment += 1;                   // 增加整数部分
            accumulator %= 1000;               // 保留剩余小数部分
        }
        
        return delta_ah + adjustment;
    }
    
    // 如果温度百分比不超过1000，返回原值
    return delta_ah;
}

#endif

#ifdef SOC_CURRENT_MDF_CAY
#define CUR_MDF_THD		20000	//mA	分辨率*4
unsigned char Curr_VALUE[3] = 	{ 20,  32, 48};/*电流值A,分辨率*1,20 32 48*/
unsigned char  PctC_VALUE[3] =  { 0, 20, 40};
/*--------------------------------------
名	称:	Soc_CurrMdf

功	能:	计算电流增益

参	数:	IntCurr	(unit:A)

返回值:	unit:0.001
--------------------------------------*/
unsigned char Soc_CurrMdf(unsigned short IntCurr)
{
	unsigned char i, result = 0;
	unsigned short wtmp;

	if(IntCurr <= Curr_VALUE[0])
	{
		result = PctC_VALUE[0];
	}
	else if(IntCurr >= Curr_VALUE[2])
	{
		result = PctC_VALUE[2];
	}
	else
	{
		for(i = 1; i < 3; i++)
		{
			if(IntCurr <= Curr_VALUE[i])
			{
				wtmp = (unsigned short)(PctC_VALUE[i] - PctC_VALUE[i - 1]) * 1000 / (Curr_VALUE[i] - Curr_VALUE[i - 1]);
				result = PctC_VALUE[i - 1] + (unsigned char)(wtmp * (IntCurr - Curr_VALUE[i - 1]) / 1000);
				break;
			}
		}
	}
	return result;
}
#endif

#ifdef SOC_VOLTAGE_MDF_CAY

static unsigned short SocMdfPct = 100;

typedef struct
{
    unsigned char  Soc;        /* OCV表: soc值 */
    unsigned short Vol;        /* OCV表: 开路电压值 */
} SOC_2_OCV;

//注意与函数SOC_CalcOcvPct(void)里面的边界值保持一致；
//考虑计算值大于92时，查表值的偏离范围，20~92之间的空白区；
static SOC_2_OCV SocOcvRealTbl[6][4][10] =
{
  { //放电>40度 充电>58度
	  { {1,2500}, {5,3060}, {10,3161}, {15,3170}, {20,3196}, {85,3393},{90,3398},{95,3408},{98,3438},{100,3620} },	  //放<4A充>20A 
	  { {1,2500}, {5,3050}, {10,3151}, {15,3162}, {20,3190}, {85,3383},{90,3387},{95,3395},{98,3421},{100,3620} },	  //放<21A 电充升0.5
	  { {1,2500}, {5,3045}, {10,3137}, {15,3152}, {20,3180}, {85,3373},{90,3376},{95,3382},{98,3404},{100,3620} },	  //放<31A
	  { {1,2500}, {5,2935}, {10,3057}, {15,3094}, {20,3135}, {85,3663},{90,3365},{95,3369},{98,3387},{100,3620} }	  //
  },
  {  //放电>25度 充电>46度
	  { {1,2500}, {5,3046}, {10,3149}, {15,3183}, {20,3209}, {85,3398},{90,3405},{95,3417},{98,3449},{100,3620} },	  //放<4A  包充升10
	  { {1,2500}, {5,3000}, {10,3115}, {15,3157}, {20,3184}, {85,3387},{90,3392},{95,3401},{98,3430},{100,3620} },	  //放<21A 
	  { {1,2500}, {5,2950}, {10,3081}, {15,3122}, {20,3159}, {85,3376},{90,3379},{95,3385},{98,3411},{100,3620} },	  //放<31A
	  { {1,2500}, {5,2855}, {10,3010}, {15,3075}, {20,3115}, {85,3365},{90,3366},{95,3369},{98,3392},{100,3620} }	  //
  },
  {	//放电>21度充电33度	
	  { {1,2500}, {5,2954}, {10,3039}, {15,3053}, {20,3114}, {85,3418},{90,3429},{95,3455},{98,3502},{100,3620} },	  //放<4A 0.5C
	  { {1,2500}, {5,2723}, {10,2808}, {15,2856}, {20,2904}, {85,3406},{90,3415},{95,3434},{98,3482},{100,3620} },	  //放<21A
	  { {1,2500}, {5,2593}, {10,2707}, {15,2792}, {20,2859}, {85,3394},{90,3401},{95,3422},{98,3467},{100,3620} },	  //放<31A
	  { {1,2500}, {5,2587}, {10,2687}, {15,2772}, {20,2839}, {85,3377},{90,3382},{95,3414},{98,3442},{100,3620} }	  //
  },
  {	//放电>12度充电22度	
	  { {1,2500}, {5,2884}, {10,3029}, {15,3043}, {20,3074}, {85,3460},{90,3478},{95,3508},{98,3538},{100,3620} },	  //放<4A 0.5C
	  { {1,2500}, {5,2673}, {10,2766}, {15,2808}, {20,2851}, {85,3446},{90,3457},{95,3490},{98,3520},{100,3620} },	  //放<21A 0.33C
	  { {1,2500}, {5,2568}, {10,2675}, {15,2740}, {20,2800}, {85,3434},{90,3444},{95,3472},{98,3507},{100,3620} },	  //放<31A 0.2C
	  { {1,2500}, {5,2563}, {10,2655}, {15,2720}, {20,2780}, {85,3413},{90,3420},{95,3464},{98,3484},{100,3620} }	  //
  },  
  { //放电>-3，15充电15度		                                                    
    { {1,2500}, {5,2720}, {10,2850}, {15,2958}, {20,3027}, {85,3498},{90,3518},{95,3548},{98,3588},{100,3620} },	//放<4A 0.5C
	{ {1,2500}, {5,2608}, {10,2687}, {15,2754}, {20,2806}, {85,3474},{90,3490},{95,3520},{98,3560},{100,3620} },	//放<21A0.33C
	 { {1,2500}, {5,2552}, {10,2606}, {15,2653}, {20,2696}, {85,3448},{90,3472},{95,3492},{98,3537},{100,3620} },	//放<31A0.2C
	 { {1,2500}, {5,2547}, {10,2600}, {15,2646}, {20,2688}, {85,3422},{90,3454},{95,3484},{98,3514},{100,3620} }	  	//
  } ,
  { //放电>-20，充电0度		                                                    
    { {1,2500}, {5,2660}, {10,2790}, {15,2898}, {20,2987}, {85,3533},{90,3549},{95,3571},{98,3600},{100,3620} },	//放2.5A充0.5C
	{ {1,2500}, {5,2578}, {10,2657}, {15,2714}, {20,2776}, {85,3507},{90,3526},{95,3553},{98,3588},{100,3620} },	//放充0.33C
	{ {1,2500}, {5,2542}, {10,2576}, {15,2623}, {20,2666}, {85,3481},{90,3503},{95,3535},{98,3578},{100,3620} },	//放充0.2C
	{ {1,2500}, {5,2532}, {10,2566}, {15,2613}, {20,2656}, {85,3455},{90,3480},{95,3517},{98,3568},{100,3620} }	  	//放充
  }   
};

/*****************************************************************************
 函 数 名  : SOC_CalcVoltSoc
 功能描述  : 基于不同放电倍率的电压数据，线性查表获得对应的电压点修正SOC
 输入参数  : void
 返 回 值  : 电压修正SOC
*****************************************************************************/
unsigned char SOC_CalcVoltSoc(unsigned short OcvVol)
{
	unsigned char i,k;
	unsigned char j;
	unsigned char soc;
	unsigned short delta_vol;

	if(OcvVol <= 2500)				   // 防止超范围 欠压SOC=1		//注意这个值要和表格里面第一个值对应
	{
		soc = 1;
	}
	else if(OcvVol >= 3620) 		   // 防止超范围 过压SOC=100	//注意这个3450要和表格里面最后一个值对应
	{
		soc = 100;
	}
	else
	{
		if(SocInputData.Mode == BM_CHGING)
		{
			if(SocInputData.AbsCur > 10000) 	//20A
			{
				i = 0;
			}
			else if(SocInputData.AbsCur > 6000)	//12A
			{
				i = 1;
			}
			else if(SocInputData.AbsCur > 2000)	//4A
			{
				i = 2;
			}			
			else	
			{
				i = 3;
			}
			if(SocInputData.MaxT >= 2731+580)  //55
			{
			   k = 0;
			}
			else if(SocInputData.MaxT >= 2731+460)  //46
			{
			   k = 1;  
			}
			else if(SocInputData.MaxT >= 2731+330)  //25
			{
			   k = 2;  
			}
			else if(SocInputData.MaxT > 2731+220)  //15
			{
			   k = 3;  
			}
			else if(SocInputData.MaxT > 2731+150)  //10
			{
			   k = 4;  
			}			
			else                                  //0
			{
			   k = 5;
			}
			
		}
		else
		{
            if(SocInputData.AbsCur < 2000)	//4A
            {
                i = 0;
            }
            else if(SocInputData.AbsCur < 10500)	//20A
            {
                i = 1;
            }
            else if(SocInputData.AbsCur < 20000)	//30A
            {
                i = 2;
            }
            else		//40A
            {
                i = 3;
            }

			if(SocInputData.MinT > 2731+400)
			{
			   k = 0;
			}
			else if(SocInputData.MinT > 2731+250)
			{
			   k = 1;  
			}
			else if(SocInputData.MinT > 2731+210)
			{
			   k = 2;  
			}
			else if(SocInputData.MinT > 2731+120)
			{
			   k = 3;  
			}
			else if(SocInputData.MinT > 2731-30)
			{
			   k = 4;  
			}			
			else
			{
			   k = 5;
			}			
		}

		for(j = 1; j < 10; j++)
		{
			if(OcvVol == SocOcvRealTbl[k][i][j].Vol)
			{
				soc = SocOcvRealTbl[k][i][j].Soc;
				break;
			}
			else if((OcvVol > SocOcvRealTbl[k][i][j - 1].Vol) && (OcvVol < SocOcvRealTbl[k][i][j].Vol))
			{
				delta_vol = (unsigned short)((unsigned long)1000*(SocOcvRealTbl[k][i][j].Soc - SocOcvRealTbl[k][i][j - 1].Soc) / (SocOcvRealTbl[k][i][j].Vol - SocOcvRealTbl[k][i][j - 1].Vol));
				soc = SocOcvRealTbl[k][i][j - 1].Soc + (unsigned char)((unsigned long)(OcvVol - SocOcvRealTbl[k][i][j - 1].Vol) * delta_vol / 1000);
				break;
			}
		}
	}
	return soc;
}
#if 0
unsigned char SOC_CalcVoltSoc(unsigned short OcvVol)
{
    unsigned char i;
    unsigned char j;
    unsigned char soc;
    unsigned short delta_vol;

    if(OcvVol <= 2500)                 // 防止超范围 欠压SOC=1		//注意这个值要和表格里面第一个值对应
    {
        soc = 1;
    }
    else if(OcvVol >= 3580)            // 防止超范围 过压SOC=100	//注意这个3450要和表格里面最后一个值对应
    {
        soc = 100;
    }
    else
    {
        if(SocInputData.Mode == BM_CHGING)
        {
            if(SocInputData.AbsCur > 20000)		//7A  PD+DC~9A
            {
                i = 0;
            }
            else if(SocInputData.AbsCur > 10000)	//4.5A	DC~6A //注意这个1125要和充电时允许电压校准的最小值对应
            {
                i = 1;
            }
            else	//PD~3A  不会触发这个
            {
                i = 2;
            }
		}
		else
        {
            if(SocInputData.AbsCur < 11000)	//10A
            {
                i = 0;
            }
            else if(SocInputData.AbsCur < 21000)	//20A
            {
                i = 1;
            }
            else if(SocInputData.AbsCur < 31000)	//30A
            {
                i = 2;
            }
            else		//40A
            {
                i = 3;
            }
        }

        for(j = 1; j < 10; j++)
        {
            if(OcvVol == SocOcvRealTbl[i][j].Vol)
            {
                soc = SocOcvRealTbl[i][j].Soc;
                break;
            }
            else if((OcvVol > SocOcvRealTbl[i][j - 1].Vol) && (OcvVol < SocOcvRealTbl[i][j].Vol))
            {
            	delta_vol = (unsigned short)((unsigned long)1000*(SocOcvRealTbl[i][j].Soc - SocOcvRealTbl[i][j - 1].Soc) / (SocOcvRealTbl[i][j].Vol - SocOcvRealTbl[i][j - 1].Vol));
	            soc = SocOcvRealTbl[i][j - 1].Soc + (unsigned char)((unsigned long)(OcvVol - SocOcvRealTbl[i][j - 1].Vol) * delta_vol / 1000);
                break;
            }
        }
    }
    return soc;
}
#endif
/*****************************************************************************
 函 数 名  : SOC_CalcOcvPct
 功能描述  : 1
 输入参数  : void
 返 回 值  : Void
*****************************************************************************/
void SOC_CalcOcvPct(void)
{
    unsigned char SocOcv,i;
	//static unsigned char TempCnt = 0;
    static unsigned short Max_V[4],Min_V[4],AvgMaxV,AvgMinV;

	Max_V[0] = SocInputData.MaxVolt;
	Min_V[0] = SocInputData.MinVolt;

	for(i=1;i<4;i++)
	{
		Max_V[i] = Max_V[i-1];
		Min_V[i] = Min_V[i-1];
	}

	SocMdfPct = 100;

#if 0
	if(TempCnt++ < 4)
	{
		return;
	}
	TempCnt = 0;
#endif

	if(Max_V[3] < 1800 || Max_V[3] > 3800 || Min_V[3] < 1800 || Min_V[3] > 3800)
	{
		return;
	}

	AvgMaxV = (Max_V[0]+Max_V[1]+Max_V[2]+Max_V[3])>>2;
	AvgMinV = (Min_V[0]+Min_V[1]+Min_V[2]+Min_V[3])>>2;

    if(SocInputData.Mode == BM_CHGING)
    {
	    SocOcv = SOC_CalcVoltSoc(AvgMaxV);        // 获得充电时OCV值
    }
    else
    {
	    SocOcv = SOC_CalcVoltSoc(AvgMinV);        // 获得放电时OCV值
    }

    if((((SocOcv >= 85) && (SocOcv <= 100))
        || ((SocAhCnt.SocDis >= 85) && (SocAhCnt.SocDis <= 100)))
       && (SocInputData.Mode == BM_CHGING)
       && (SocInputData.AbsCur >= CV_CutCurr))//充电，并且电流大于CV截止电流
    {
        SocMdfPct = ((unsigned short)101 - SocAhCnt.SocDis)*100/(101 - SocOcv);
    }
    else if((((SocOcv > 0) && (SocOcv <= 20))
             || ((SocAhCnt.SocDis > 0) && (SocAhCnt.SocDis <= 20)))
            && (SocInputData.Mode != BM_CHGING))//放电
    {
        SocMdfPct = (SocAhCnt.SocDis + 1)*100/(SocOcv + 1);
    }
	else
	{
		SocMdfPct = 100;
	}
	
	SOCSmooth.NoUse = SocMdfPct;
}
#endif


unsigned short SOC_Pre = 0;

/* 定时存储SOC，空间换次数 */
#define DF_SOC_ADDR     (0x08000000 + 122*1024)
#define FLASH_PAGE_SIZE_SOC 2048
uint8_t DataTimingFlashBuf[FLASH_PAGE_SIZE_SOC];
typedef union 
{
    unsigned long ul;
    unsigned char  uc[4];
}FlashData_T;
FlashData_T FlashData;

uint16_t CalcSocCrc(uint8_t *pBuf, uint16_t Size)
{
    uint16_t i = 0, CrcCheckSum = 0;

    for (i = 4; i < Size; i++)
    {
        CrcCheckSum += pBuf[i];
    }

    CrcCheckSum += 0xA56E;		/* CheckSum：累加和+0xA56E */

    return CrcCheckSum;
}

ErrorStatus FlashWrite4Byte(uint32_t WriteAddr, uint8_t *pBuffer, unsigned short NumByteToWrite, uint8_t NewFlag)
{
	uint16_t i;
	uint8_t retryCount;
	uint8_t result;

	HwDataUnlock();
	
	/* Erase */
	if(NewFlag)
	{
		if(FLASH_COMPL != FLASH_EraseOnePage(WriteAddr))
		{
			return ERROR;
		}
	}
	
	/* Program */
	for(i = 0; i < (NumByteToWrite/4); i++)
	{
		retryCount = 0;

		FlashData.uc[0] = pBuffer[4*i+0];
		FlashData.uc[1] = pBuffer[4*i+1];
		FlashData.uc[2] = pBuffer[4*i+2];
		FlashData.uc[3] = pBuffer[4*i+3];

		do
		{
			result = FLASH_ProgramWord(WriteAddr + i * 4, FlashData.ul);
			__NOP();
			__NOP();
			__NOP();
			__NOP();
			/* Verify */
			DataFlashRead((WriteAddr + i * 4),FlashData.uc,4);
			
			if(FlashData.ul != FlashData.ul)
			{
				result = FLASH_ERR_EV;
			}
		}
		while((result != FLASH_COMPL) && (retryCount++ < 5));

		if(result != FLASH_COMPL)
		{
			return ERROR;
		}
	}
	
	HwDataLock();
	
	return SUCCESS;
}

void SocDataTimingSave(void)
{
    uint16_t Byte4Size, Index_i, Index_j;

    SocDataStore.Head = 0x55AA;
    SocDataStore.End = 0xAA55;

    if (SocAhCnt.SocDis == 0)
    {
        SocDataStore.Soc0Flag = 0x5A;
    }
    else if (SocAhCnt.SocDis == 1)
    {
        SocDataStore.Soc0Flag = 0xA5;

        if (SocDataStore.RemainCap < SocDataStore.ActualCap * 6 / 1000)
        {
            SocDataStore.RemainCap = SocDataStore.ActualCap * 6 / 1000;
        }
    }
    else
    {
        SocDataStore.Soc0Flag = 0;
    }

    SocDataStore.Crc = CalcSocCrc((uint8_t *)&SocDataStore, sizeof(SocDataStore) - 2);

    Byte4Size = sizeof(SocDataStore) / 4; //使用4字节写，将写结构SocDataStoreFlash 4字节对齐

    if (sizeof(SocDataStore) % 4)
    {
        Byte4Size += 1;
    }

    Byte4Size *= 4;
	
	DataFlashRead(DF_SOC_ADDR,(uint8_t *)&DataTimingFlashBuf,FLASH_PAGE_SIZE_SOC);

    for (Index_i = 0; Index_i < FLASH_PAGE_SIZE_SOC / Byte4Size; Index_i++)
    {
        if (DataTimingFlashBuf[Index_i * Byte4Size] == 0xFF || DataTimingFlashBuf[Index_i * Byte4Size + 1] == 0xFF)
        {
            break;
        }
    }

    for (Index_j = 0; Index_j < sizeof(SocDataStore); Index_j++)
    {
        DataTimingFlashBuf[Index_j] = *(((uint8_t *)&SocDataStore) + Index_j);
    }

    if (Index_i == FLASH_PAGE_SIZE_SOC / Byte4Size) //最后一页则重新写
    {
		FlashWrite4Byte(DF_SOC_ADDR, (uint8_t *)DataTimingFlashBuf,Byte4Size,1);
    }
    else
    {
		FlashWrite4Byte((DF_SOC_ADDR+Index_i*Byte4Size), (uint8_t *)DataTimingFlashBuf,Byte4Size,0);
    }
}

void SocDataTimingRead(void)
{
    uint16_t Byte4Size, Index_i, Index_j;

    Byte4Size = sizeof(SocDataStoreFlash) / 4; //使用4字节写，将写结构SocDataStoreFlash 4字节对齐

    if (sizeof(SocDataStoreFlash) % 4)
    {
        Byte4Size += 1;
    }
    Byte4Size *= 4;

	DataFlashRead(DF_SOC_ADDR,(uint8_t *)&DataTimingFlashBuf,FLASH_PAGE_SIZE_SOC);

    for (Index_i = 0; Index_i < FLASH_PAGE_SIZE_SOC / Byte4Size; Index_i++)
    {
        if (DataTimingFlashBuf[Index_i * Byte4Size] == 0xFF || DataTimingFlashBuf[Index_i * Byte4Size + 1] == 0xFF)
        {
            break;
        }
    }

    if (Index_i == 0)
    {
        for (Index_j = 0; Index_j < sizeof(SocDataStoreFlash); Index_j++)
        {
            *(((uint8_t *)&SocDataStoreFlash) + Index_j) = 0;
        }
    }
    else
    {
        for (Index_j = 0; Index_j < sizeof(SocDataStoreFlash); Index_j++)
        {
            *(((uint8_t *)&SocDataStoreFlash) + Index_j) = DataTimingFlashBuf[(Index_i - 1) * Byte4Size + Index_j];
        }
    }
}

//检测到SOC变化超过5%，则进行数据存储
void SOC_DataSaveTiming(uint8_t DeltaSOC)
{
    static uint8_t SaveFlag = 0;
    static uint8_t WaitTime = 0;

    if (SocAhCnt.SocDis < SOC_Pre)
    {
        if ((SOC_Pre - SocAhCnt.SocDis) > DeltaSOC)
        {
            SaveFlag = 0x5A;
        }
        else
        {
            return;
        }
    }
    else
    {
        if ((SocAhCnt.SocDis - SOC_Pre) > DeltaSOC)
        {
            SaveFlag = 0x5A;
        }
        else
        {
            return;
        }
    }

    if (SaveFlag == 0x5A)
    {
        if (SocInputData.AbsCur < 500)
        {
            WaitTime++;
        }
        else
        {
            WaitTime = 0;
        }

        if (WaitTime > 20)	// 20*250ms=5S
        {
            SaveFlag = 0;
            SocDataTimingSave();
            //SOC_DataSave(0xAA);
            SOC_Pre = SocAhCnt.SocDis;
            WaitTime = 0;
        }
    }
    else
    {
        WaitTime = 0;
    }
}

/*--------------------------------------
名	称:	SOC_Input

功	能:	SOC模块参数输入

参	数:	void

返回值:	void
--------------------------------------*/
void SOC_Input(void)
{
    if (BmsData.Current < 30 && BmsData.Current > -30)
    {
        SocInputData.Cur = 0;
    }
    else
    {
        SocInputData.Cur = BmsData.Current;
    }

    if ((EnterSleepDelay > (SLEEP_DELAY - 30)) && (SocInputData.Cur < 200))
    {
        SocInputData.Cur = 0;
    }

    SocInputData.AbsCur = (unsigned long)(ABS(SocInputData.Cur));
	SocInputData.DisCur = BmsData.DisChargeCurrent;
	SocInputData.MinT = BmsData.PackNtcK[BmsData.PackNtcMinIndex];
	SocInputData.MaxT = BmsData.PackNtcK[BmsData.PackNtcMaxIndex];
    SocInputData.MaxVolt = BmsData.CellVoltage[BmsData.CellVoltageMaxIndex];//BatData.VolMax;
    SocInputData.MinVolt = BmsData.CellVoltage[BmsData.CellVoltageMinIndex];//BatData.VolMin;
    SocInputData.AvgVolt = BmsData.CellVoltageAvg;
    SocInputData.SumVolt = BmsData.BatteryVoltage;

    /*SocInputData.MaxT = (unsigned char)(tempConvert(NtcBatRmax) / 10 - 10);*/
    /*SocInputData.MinT = (unsigned char)(tempConvert(NtcBatRmin) / 10 - 10);*/

    if (BatStatus.Bit.DisDeepUV || BatStatus.Bit.DisUnderVol)
    {
        SocUvLock = 1;
    }
	else{
       	SocUvLock = 0;
	}

    if (BmsGetMode() == BMS_MODE_CHG)
    {
        SocInputData.Mode = BM_CHGING;
        SocUvLock = 0;
    }
    else
    {
        SocInputData.Mode = BM_NOTCHG;
    }
    //SocInputData.Mode = BM_CHGING;
    if (BatStatus.Bit.ChgOverVol || BatStatus.Bit.ChgFull/* || BatStatus.Bit.ChgPackOverVol*/)
    {
        SocInputData.Mode = BM_CHG_COMPLETE;
    }

    if (SocUvLock)
    {
        SocInputData.Mode = BM_DCH_COMPLETE;
    }

    if (BmsData.BatValidFlag)
    {
        SocInputData.ValidFlag = 1;
    }
}
#if 0
#define BatMinSOH_1		60
#define BatMaxCycle_1 	8000

/*--------------------------------------
名	称:	SOC_SOHCalc

功	能:	计算SOH数值

参	数:	void

返回值:	void
--------------------------------------*/
static void SOC_SOHCalc(void)
{
    volatile unsigned short temp;
    volatile unsigned char sohtemp;
    //static unsigned short CycleBak = 0x7FFF;

    if (CycleBak != SocDataStore.BattCycleCnt)
    {
        temp = (unsigned short)1000 * (100 - BatMinSOH_1) / BatMaxCycle_1;
        sohtemp = (unsigned char)(temp * SocDataStore.BattCycleCnt / 1000);

        if (sohtemp > 100)
        {
            sohtemp = 100;
        }

        SocAhCnt.Soh = (unsigned char)100 - sohtemp;

        if (SocAhCnt.Soh < BatMinSOH_1)
        {
            SocAhCnt.Soh = BatMinSOH_1;
        }

        CycleBak = SocDataStore.BattCycleCnt;
    }
}
#endif
#if 1
const u8 Cycle2Soh[CYCLE_SOH_NUM] = 
{
	//0, 1, 1, 2, 2,2,3,3,3,3			// 200-400-600-800-1000-1200-1400-1600-1800-2000 cycle SOH decent
	0, 2, 3, 3, 4,4,4,6,6,8			// 200-400-600-800-1000-1200-1400-1600-1800-2000 cycle SOH decent
};

static void SOC_SOHCalc(void)
{
	u8 n, index, calnum, soh;
	static unsigned short CycleBak,SohCalcFlag;
	
    if ((CycleBak != SocDataStore.BattCycleCnt)|| 0==SohCalcFlag)
    {
		index = SocDataStore.BattCycleCnt/MIN_CYC_VALUE;
		calnum = SocDataStore.BattCycleCnt - (u16)MIN_CYC_VALUE*index;

		if (index >= CYCLE_SOH_NUM)
		{
			soh = MIN_SOH_VALUE;
		}
		else 
		{
			soh = 100;
			
			for (n=0; n<index; n++)
			{
				soh -= Cycle2Soh[n];
			}
			soh -= (u16)calnum*Cycle2Soh[n]/MIN_CYC_VALUE;
		}
		SohCalcFlag = 1;
		SocAhCnt.Soh = soh;
        CycleBak = SocDataStore.BattCycleCnt;
    }	
}
#endif
/*--------------------------------------
名	称:	SOC_DataReset

功	能:	SOC数据复位

参	数:	void

返回值:	void
--------------------------------------*/
void SOC_DataReset(void)
{
    memset((unsigned char *)&SocDataStore, 0, sizeof(SocDataStore));
    SocDataStore.RatedCap = INIT_CAP;
    SocDataStore.ActualCap = SocDataStore.RatedCap;
    SocDataStore.RemainCap = (unsigned long)INIT_CAP * INIT_SOC / 1000;
    SOCSmooth.OcvOnce = 1;
    SocDataStore.BattCycleCnt = 0;
    SocDataStore.BattCycleCap = SocDataStore.BattCycleCnt;
	SocDataStore.CapStudyCnt = 0;
	HwDataUnlock();
	FLASH_EraseOnePage(DF_SOC_ADDR);
	HwDataLock();
    SocDataTimingSave();
}

/*--------------------------------------
名	称:	SOC_DataRead

功	能:	SOC数据读取

参	数:	void

返回值:	void
--------------------------------------*/
unsigned char SOC_DataRead(void)
{
    SocDataTimingRead();

    if (SocDataStoreFlash.Crc == CalcSocCrc((unsigned char *)&SocDataStoreFlash, sizeof(SocDataStoreFlash) - 2))
    {
        memcpy((unsigned char *)&SocDataStore.RemainCap, (unsigned char *)&SocDataStoreFlash.RemainCap, sizeof(SocDataStoreFlash) - 6);
        return 1;
    }
    else
    {
        return 0;
    }
}

/*--------------------------------------
名	称:	SOC_Init

功	能:	SOC模块初始化

参	数:	void

返回值:	void
--------------------------------------*/
void SOC_Init(void)
{
    memset((unsigned char *)&SocInputData, 0, sizeof(SocInputData));
    memset((unsigned char *)&SocAhCnt, 0, sizeof(SocAhCnt));
    memset((unsigned char *)&SOCSmooth, 0, sizeof(SOCSmooth));
    memset((unsigned char *)&SocInputData, 0, sizeof(SocInputData));
	CycleBak = 0x7fff;
    if (SOC_DataRead() == 0)
    {
        memset((unsigned char *)&SocDataStore, 0, sizeof(SocDataStore));
        SocDataStore.RatedCap = INIT_CAP;
        SocDataStore.ActualCap = SocDataStore.RatedCap;
        SocDataStore.RemainCap = (unsigned long)INIT_CAP * INIT_SOC / 1000;
        SOCSmooth.OcvOnce = 1;
        SocDataStore.BattCycleCnt = 0;
        SocDataStore.BattCycleCap = SocDataStore.BattCycleCnt;
    }

    /* 典型值防错，兜底防护 */
    if ((SocDataStore.RatedCap != INIT_CAP)
            || (SocDataStore.ActualCap > (INIT_CAP * 12 / 10))
            || (SocDataStore.ActualCap < (INIT_CAP * 2 / 10)))
    {
        //memset((unsigned char *)&SocDataStore, 0, sizeof(SocDataStore));
        SocDataStore.RatedCap = INIT_CAP;
        SocDataStore.ActualCap = SocDataStore.RatedCap;
        SocDataStore.RemainCap = (unsigned long)INIT_CAP * INIT_SOC / 1000;
        //SOCSmooth.OcvOnce = 1;
        //SocDataStore.BattCycleCnt = 68;
        //SocDataStore.BattCycleCap = SocDataStore.BattCycleCnt;
    }

    SocAhCnt.Soc = (unsigned short)(SocDataStore.RemainCap * 1000U / SocDataStore.ActualCap);

    /* 只改变显示SOC分辨率为1%，且逢0.5%进1%，否则不变*/
    if ((SocAhCnt.Soc % 10U) >= 5U)
    {
        SocAhCnt.SocDis = (unsigned char)(SocAhCnt.Soc / 10U);
        SocAhCnt.SocDis += 1U;
    }
    else
    {
        SocAhCnt.SocDis = (unsigned char)(SocAhCnt.Soc / 10U);
    }

    SOC_Pre = SocAhCnt.SocDis;
    SOC_SOHCalc();

#if 0
    SocDataStore.RatedCap = 3800;
    SocDataStore.ActualCap = 3800;
    SocDataStore.RemainCap = 3000;
    SocDataStore.BattCycleCnt = 10;
    SocDataStore.BattCycleCap = SocDataStore.BattCycleCnt;
#endif
}

/*--------------------------------------
名	称:	SOC_CalcSlpTime

功	能:	计算系统低功耗运行时间

参	数:	time(unit:250mS)

返回值:	void
--------------------------------------*/
void SOC_CalcSlpTime(unsigned char time)
{
    if (SocInputData.SlpTime < 0xffffff00)
    {
        SocInputData.SlpTime += time;
    }
}
/*--------------------------------------
名	称:	SOC_SelfLoss

功	能:	添加自身功耗

参	数:	void

返回值:	void
--------------------------------------*/
static void SOC_SelfLoss(void)
{
    volatile unsigned short delta_mAh = 0;

//    /*--step1: 计算板子自身功耗--*/
//    if (SlpTime)
//    {
//        if (SlpTime > 1200) //假设每5min起来一次
//        {
//            SlpTime = 1200;
//        }
//        SelfLoss += (SlpTime * SlpLoss / 1000);
//        SlpTime = 0;
//    }
//    else
//    {
//        SelfLoss += (StdLoss / 1000);
//    }
    if(SocInputData.AbsCur <= 150)
    {
       SocInputData.AbsCur = 7; // 少补一些。
    }

    /*--step2: 处理当前电流与自身功耗--*/
	//请注意，充满模式和放空模式跟充电模式和非充电模式冲突
	//假如在放空模式还没清掉的情况下充电，此时SOC是不会增加的
	//满充标志在的时候一般是不允许充电的，所以没问题
    if (SocInputData.Mode == BM_CHGING)
    {
//        if (SocInputData.AbsCur > SelfLoss)
//        {
//            SocInputData.AbsCur -= SelfLoss;
//            SelfLoss = 0U;
//        }
//        else
//        {
//            SelfLoss -= SocInputData.AbsCur;
//            SocInputData.AbsCur = 0U;
//        }

        ChgAhCnt += SocInputData.AbsCur;
    }
    else
    {
//        if (SelfLoss <= SOC_mAH_FACTOR)
//        {
//            SocInputData.AbsCur += SelfLoss;
//            SelfLoss = 0;
//        }
//        else
//        {
//            SocInputData.AbsCur += SOC_mAH_FACTOR;
//            SelfLoss -= SOC_mAH_FACTOR;
//        }

        DchAhCnt += SocInputData.AbsCur;
    }

    /*--step3: 更新充放电容量数据--*/
    if (SocInputData.Mode == BM_CHGING)
    {
        if (ChgAhCnt >  SOC_mAH_FACTOR)
        {
            delta_mAh = ChgAhCnt / SOC_mAH_FACTOR;
            ChgAhAcc += delta_mAh; //Acc charge Ah;unit:1mAh
            ChgAhCnt = ChgAhCnt % SOC_mAH_FACTOR;
        }

        if (ChgAhAcc > 0xFFFF0000)
        {
            ChgAhAcc = 0xFFFF0000;
        }
    }
    else
    {
        if (DchAhCnt > SOC_mAH_FACTOR)
        {
            delta_mAh = DchAhCnt / SOC_mAH_FACTOR;
            DchAhAcc += delta_mAh; //Acc discharge Ah;unit:1mAh
            DchAhCnt = DchAhCnt % SOC_mAH_FACTOR;
        }

        if (DchAhAcc > 0xFFFF0000)
        {
            DchAhAcc = 0xFFFF0000;
        }
    }
}
/*--------------------------------------
名	称:	SOC_GetActCapPct

功	能:	通过循环次数计算容量百分比

参	数:	Cycle

返回值:	pct(0.01/%)
--------------------------------------*/
unsigned short  SOC_GetActCapPct(unsigned short Cycle)
{
	unsigned char i = 0;
	unsigned short result = 0;
	unsigned long wtmp = 0;

	if(Cycle <= CYC_VALUE[0])
	{
		result = PctCYC_VALUE[0];
	}
	else if(Cycle >= CYC_VALUE[CYCLE_SOH_NUM-1])
	{
		result = PctCYC_VALUE[CYCLE_SOH_NUM-1];
	}
	else
	{
		for(i = 1; i < CYCLE_SOH_NUM; i++)
		{
			if(Cycle <= CYC_VALUE[i])
			{
				wtmp = (unsigned long)(PctCYC_VALUE[i - 1] - PctCYC_VALUE[i]) * 100 / (CYC_VALUE[i] - CYC_VALUE[i - 1]);
				result = PctCYC_VALUE[i - 1] - (unsigned short)(wtmp * (Cycle - CYC_VALUE[i - 1]) / 100);
				break;
			}
		}
	}
#if 1
   wtmp = result;
   if(SocDataStore.RealStudyCap >320)
   {
       wtmp = (wtmp*850)/1000;
   }
   else if(SocDataStore.RealStudyCap >300)
   {
      wtmp = (wtmp*920)/1000;
   }
   else if(SocDataStore.RealStudyCap >250)
   {
      wtmp = (wtmp*970)/1000;
   }
   else
   {
     
   } 
   result = wtmp;
#endif
	return result;
}
/*--------------------------------------
名	称:	SOC_CalcActCap

功	能:	根据循环次数计算容量

参	数:	void

返回值:	void
--------------------------------------*/
void SOC_CalcActCap(void)
{
    volatile unsigned short temp;
    temp = SOC_GetActCapPct(SocDataStore.BattCycleCnt);
	SocDataStore.ActualCap = (unsigned long)(SocDataStore.RatedCap * temp / 10000);
    SocDataStore.RemainCap = (unsigned long)(SocDataStore.ActualCap * sTempSoc / 1000);
}

/*--------------------------------------
名	称:	SOC_CapStudy

功	能:	容量学习

参	数:	void

返回值:	void
--------------------------------------*/
static void SOC_CapStudy(void)
{
    volatile unsigned long Temp_Cap = 0;
    static unsigned char NotChgCnt = 0;

    if ((SocDataStore.BattCycleCnt > SocDataStore.BattCycleCap) && (StudyFlag == 0))
    {
        if (SocDataStore.BattCycleCnt - SocDataStore.BattCycleCap >= 20)
        {
            SOC_CalcActCap();
            SocDataStore.BattCycleCap = SocDataStore.BattCycleCnt;
        }
    }

    if (((SocInputData.Mode == BM_DCH_COMPLETE) || (SocAhCnt.SocDis == 1)) && (StudyFlag == 0))
    {
        StudyFlag = 1;

        if (SocInputData.Mode == BM_DCH_COMPLETE)
        {
            ChgCapmAh = 0;
        }
        else
        {
            ChgCapmAh = SocDataStore.ActualCap / 100;
        }
    }

    if ((SocInputData.Mode == BM_CHG_COMPLETE) && (StudyFlag == 1)
            && (ChgCapmAh >= SocDataStore.ActualCap * 9 / 10)
            && (ChgCapmAh <= SocDataStore.ActualCap * 11 / 10))
    {
//        if (ChgCapmAh > SocDataStore.ActualCap * 103 / 100)
//        {
//            SocDataStore.ActualCap += (SocDataStore.ActualCap * 3U / 100);
//        }
//        else if (ChgCapmAh < SocDataStore.ActualCap * 97U / 100)
//        {
//            SocDataStore.ActualCap -= (SocDataStore.ActualCap * 3U / 100);
//        }
//        else
//        {
//            SocDataStore.ActualCap = ChgCapmAh;
//        }

        // 限制满充容量不超过额定容量5%
        if (SocDataStore.ActualCap > SocDataStore.RatedCap * 105 / 100)
        {
            SocDataStore.ActualCap =  SocDataStore.RatedCap * 105 / 100;
        }

//        if (SocDataStore.BattCycleCnt <= MAX_CYC_VALUE) //循环次数小于2000次时，学习的容量不允许小于根据循环次数计算的容量
//        {
//            Temp_Cap = (unsigned long)(SocDataStore.RatedCap * SOC_GetActCapPct(SocDataStore.BattCycleCnt) / 10000);

//            if (SocDataStore.ActualCap < Temp_Cap)
//            {
//                SocDataStore.ActualCap = Temp_Cap;
//            }
//        }
//        else//循环次数大于2000次时，学习的容量不允许大于额定60%
//        {
//            Temp_Cap = SocDataStore.RatedCap * 3 / 5;

//            if (SocDataStore.ActualCap > Temp_Cap)
//            {
//                SocDataStore.ActualCap = Temp_Cap;
//            }
//        }
        StudyFlag = 0;
		SocDataStore.CapStudyCnt++;
        SocDataStore.BattCycleCap = SocDataStore.BattCycleCnt;
        SocDataStore.RemainCap = SocDataStore.ActualCap;
    }

    if (SocInputData.Mode == BM_NOTCHG)
    {
        if (NotChgCnt < 5)
        {
			NotChgCnt++;
		}
		else
        {
            StudyFlag = 0;
            ChgCapmAh = 0;
        }
    }
    else
    {
        NotChgCnt = 0;
    }
}
/*--------------------------------------
名	称:	SOC_EstmatPre

功	能:	计算待修正参数

参	数:	void

返回值:	void
--------------------------------------*/
static void SOC_EstmatPre(void)
{
    static unsigned char UpCnt[4], DownCnt[4],ReDownCnt[4];
//	static unsigned short dSOC = 0;
	
	short High_Volt2 = VOL_2_HIGH;
	if(SocInputData.MaxT <= 2731+150)
		High_Volt2 = 3610;
	short High_Volt1 = VOL_1_HIGH;
	if(SocInputData.MaxT <= 2731+330)
		High_Volt1 = 3580;
	short How_Volt2 = VOL_2_LOW;
	short How_Volt1 = VOL_1_LOW;
	if(SocInputData.MinT <= 2731+250)
	{
       How_Volt2 = DIS_UNDER_VOL+25;
	   How_Volt1 = DIS_UNDER_VOL+45;
	}

	/*考虑满充标志清除较慢的情况?-满充标志清除之前一直显示100?*/
    if (SocInputData.Mode == BM_CHG_COMPLETE)
    {
        sTempSoc = 1000;
        SocDataStore.RemainCap = SocDataStore.ActualCap;
        SOCSmooth.DeltaValue = 0;
		SOCSmooth.DisSmoothFlag = 0x5A;
//		dSOC = 0;
		TempSocCap = 0;
//		dTempSocFlag = 0;
		SOCSmooth.CurrFrostCap = 0;
    }/*考虑过放标志清除较慢的情况?-过放标志清除之前一直显示0?*/
    else if (SocInputData.Mode == BM_DCH_COMPLETE)
    {
        sTempSoc = 0;
        SocDataStore.RemainCap = 0;
        SOCSmooth.DeltaValue = 0;
		SOCSmooth.DisSmoothFlag = 0xA5;
		SOCSmooth.CurrFrostCap = 0;
    }

	if(sTempSoc > 20 && sTempSoc < 980)
	{
		SOCSmooth.DisSmoothFlag = 0;
	}

	if(((SOCSmooth.DisSmoothFlag == 0x5A)&&(sTempSoc>=980))
		||((SOCSmooth.DisSmoothFlag == 0xA5)&&(sTempSoc<=20)))
	{
        SOCSmooth.DeltaValue = 0;
        SOCSmooth.EstmatType = 0;
		return;
	}

#if 0
	//在BQ计算的SOC等于50%时，校准一下MCU的SOC；
    if ((SocInputData.BqSoc == 50)&&(SocInputData.BqOcvFlag != 0x5A)&&(SOCSmooth.EstmatType != TYPE_OCV))
    {
	    if (SocInputData.BqSoc > (SocAhCnt.SocDis + 3))
	    {
	        SOCSmooth.DeltaValue = SocDataStore.ActualCap * (SocInputData.BqSoc - SocAhCnt.SocDis) / 100;
	        SOCSmooth.FlagDir = SOC_DIR_PLUS;
		    SOCSmooth.EstmatType = TYPE_OCV;
	    }
	    else if ((SocInputData.BqSoc + 3) < SocAhCnt.SocDis)
	    {
	        SOCSmooth.DeltaValue = SocDataStore.ActualCap * (SocAhCnt.SocDis - SocInputData.BqSoc) / 100;
	        SOCSmooth.FlagDir = SOC_DIR_MINUS;
	    	SOCSmooth.EstmatType = TYPE_OCV;
	    }
    }
#endif

    if (SocInputData.Mode == BM_CHGING)
    {
		//读到BQ的NCT标志，预示会在40S内结束充电
		#if 0
		if(SocInputData.OCVTempFlag == 0x5A && SocInputData.MaxVolt >= 3395)
		{
			if(dTempSocFlag != 0x5A)
			{
				dSOC = 1000-sTempSoc;
				TempSocCap = SocDataStore.ActualCap*dSOC/1000/160;
				dTempSocFlag = 0x5A;
		    	SOCSmooth.EstmatType = 0xA0;
			}
		}
		else
		{
			dSOC = 0;
			TempSocCap = 0;
//			dTempSocFlag = 0;
		}
		#endif
		
		//进入充电，清除放电过程中的修正
		if(SOCSmooth.EstmatType == TYPE_1_LOW || SOCSmooth.EstmatType == TYPE_2_LOW)
		{
			SOCSmooth.EstmatType = TYPE_NULL;
	        SOCSmooth.DeltaValue = 0;
		}
#if 0
		// 用于区分TypeC充电和DC充电修正点；
		VOL_2_HIGH = 3430;

		if(SOCSmooth.EstmatType != TYPE_2_HIGH)
		{
			if(SocInputData.AbsCur < CV_CutCurr)	//4A
			{
				VOL_2_HIGH = 3393;
			}
			else
			{
				VOL_2_HIGH = 3430;
			}
		}
#endif
        if (SocInputData.MaxVolt > High_Volt2 && sTempSoc < SOC_2_HIGH 
			&& SOCSmooth.EstmatType != TYPE_2_HIGH)
        {
            if (++UpCnt[1] > 2)
            {
                SOCSmooth.DeltaValue = SocDataStore.ActualCap * (SOC_2_HIGH - sTempSoc) / 1000;
                SOCSmooth.FlagDir = SOC_DIR_PLUS;
                SOCSmooth.EstmatType = TYPE_2_HIGH;
            }
        }
        else if (SocInputData.MaxVolt > High_Volt1 && sTempSoc < SOC_1_HIGH 
			&& SOCSmooth.EstmatType != TYPE_1_HIGH)
        {
            if (++UpCnt[0] > 2)
            {
                SOCSmooth.DeltaValue = SocDataStore.ActualCap * (SOC_1_HIGH - sTempSoc) / 1000;
                SOCSmooth.FlagDir = SOC_DIR_PLUS;
                SOCSmooth.EstmatType = TYPE_1_HIGH;
            }
        }
        else
        {
            if (UpCnt[1])
            {
                UpCnt[1]--;
            }
            if (UpCnt[0])
            {
                UpCnt[0]--;
            }
        }
        #if 0
		//充电电流很大时，只允许OCV修正
		if((SocInputData.AbsCur >= CV_CutCurr + 2000)
			&&(SOCSmooth.EstmatType != TYPE_OCV)
			&&(SocInputData.MaxVolt<3480))	//4A+1A
		{
	        SOCSmooth.DeltaValue = 0;
	        SOCSmooth.FlagDir = 0;
	        SOCSmooth.EstmatType = TYPE_NULL;
		}
        #endif
        //最大电压高于极限修正电压，同时SOC又低于极限修正值，则直接跳变
        #if 0
        if ((SocInputData.MinVolt > VOL_L_HIGH) && (sTempSoc < SOC_L_HIGH))
        {
            if (++UpCnt[2] > 2)
            {
                sTempSoc = SOC_L_HIGH + 450;
                SocDataStore.RemainCap = SocDataStore.ActualCap * sTempSoc / 1000;
                SOCSmooth.DeltaValue = 0;
                SOCSmooth.EstmatType = TYPE_L_HIGH;
            }
        }
        else
        {
            if (UpCnt[2])
            {
                UpCnt[2]--;
            }
        }
		#endif

		#if 0
        if (SocInputData.MaxVolt < VOL_3_HIGH)
        {
            if ((SocAhCnt.SocBak <= SOC_3_HIGH) && (sTempSoc > SOC_3_HIGH))
            {
                sTempSoc = SOC_3_HIGH;
                SocDataStore.RemainCap = SocDataStore.ActualCap * sTempSoc / 1000;
                SOCSmooth.DeltaValue = 0;
                SOCSmooth.EstmatType = TYPE_3_HIGH;
            }
        }
		#endif

#if 0
        // 充电时，最小电压小于2560时，不允许SOC显示值超过1%
        if (BattDatas.CellVoltMin < 2560)
        {
            if ((SocAhCnt.SocBak <= 15) && (sTempSoc > 15))
            {
                sTempSoc = 15;
                SocDataStore.RemainCap = SocDataStore.ActualCap * 15 / 1000U;
                SOC_Smooth.DeltaValue = 0U;
            }
        }
#endif
    }
    else
    {
		//进入放电，清除充电过程中的修正
//		dSOC = 0;
		TempSocCap = 0;
//		dTempSocFlag = 0;
		
		if(SOCSmooth.EstmatType == TYPE_1_HIGH || SOCSmooth.EstmatType == TYPE_2_HIGH)
		{
			SOCSmooth.EstmatType = TYPE_NULL;
	        SOCSmooth.DeltaValue = 0;
		}
        if (SocInputData.MinVolt < How_Volt2 && sTempSoc > SOC_2_LOW 
			&& SOCSmooth.EstmatType != TYPE_2_LOW)
        {
            if (++DownCnt[1] > 2)
            {
                SOCSmooth.DeltaValue = SocDataStore.ActualCap * (sTempSoc - SOC_2_LOW) / 1000;
                SOCSmooth.FlagDir = SOC_DIR_MINUS;
                SOCSmooth.EstmatType = TYPE_2_LOW;
            }
        }
        else if (SocInputData.MinVolt < How_Volt1 && sTempSoc > SOC_1_LOW 
			&& SOCSmooth.EstmatType != TYPE_1_LOW)
        {
            if (++DownCnt[0] > 2)
            {
                SOCSmooth.DeltaValue = SocDataStore.ActualCap * (sTempSoc - SOC_1_LOW) / 1000;
                SOCSmooth.FlagDir = SOC_DIR_MINUS;
                SOCSmooth.EstmatType = TYPE_1_LOW;
            }
        }
        else
        {
            if (DownCnt[1])
            {
                DownCnt[1]--;
            }
            if (DownCnt[0])
            {
                DownCnt[0]--;
            }
        }

        //最大电压低于极限修正电压，同时SOC又高于极限修正值，则直接跳变
        #if 0
        if ((SocInputData.MaxVolt < VOL_L_LOW) && (sTempSoc > SOC_L_LOW))
        {
            if (++DownCnt[2] > 2)
            {
                sTempSoc = SOC_L_LOW - 450;
                SocDataStore.RemainCap = SocDataStore.ActualCap * sTempSoc / 1000;
                SOCSmooth.DeltaValue = 0;
                SOCSmooth.EstmatType = TYPE_L_LOW;
            }
        }
        else
        {
            if (DownCnt[2])
            {
                DownCnt[2]--;
            }
        }
		#endif
		
		#if 0
        if (SocInputData.MinVolt >= VOL_3_LOW)
        {
            if ((SocAhCnt.SocBak >= SOC_3_LOW) && (sTempSoc < SOC_3_LOW))
            {
                sTempSoc = SOC_3_LOW;
                SocDataStore.RemainCap = SocDataStore.ActualCap * sTempSoc / 1000;
                SOCSmooth.DeltaValue = 0U;
                SOCSmooth.EstmatType = TYPE_3_LOW;
            }
        }
		#endif
    }
	
	/* 如果放电触发了第一阶修正，在修正过程中发现电压回升则停止本次修正*/
	if((SOCSmooth.EstmatType == TYPE_1_LOW)&&(SOCSmooth.DeltaValue != 0))
	{
		if(SocInputData.MinVolt >= (How_Volt1 + SmoothVolt))
		{
			if(++ReDownCnt[0]>20)
			{
				SOCSmooth.DeltaValue = 0;
				SOCSmooth.EstmatType = TYPE_NULL;
				ReDownCnt[0] = 0;
			}
		}
		else
		{
			if(ReDownCnt[0])
			{
				ReDownCnt[0]--;
			}
		}
	}
	else
	{
		ReDownCnt[0] = 0;
	}

	/* 如果放电触发了第二阶修正，在修正过程中发现电压回升则停止本次修正*/
	if((SOCSmooth.EstmatType == TYPE_2_LOW)&&(SOCSmooth.DeltaValue != 0))
	{
		if(SocInputData.MinVolt >= (How_Volt2 + SmoothVolt))
		{
			if(++ReDownCnt[1]>20)
			{
				SOCSmooth.DeltaValue = 0;
				SOCSmooth.EstmatType = TYPE_NULL;
				ReDownCnt[1] = 0;
			}
		}
		else
		{
			if(ReDownCnt[1])
			{
				ReDownCnt[1]--;
			}
		}
	}
	else
	{
		ReDownCnt[1] = 0;
	}
	
	/* 如果充电触发了第一阶修正，在修正过程中发现电压跌落则停止本次修正*/
	if((SOCSmooth.EstmatType == TYPE_1_HIGH)&&(SOCSmooth.DeltaValue != 0))
	{
		if(SocInputData.MaxVolt <= (High_Volt1 - SmoothVolt))
		{
			if(++ReDownCnt[2]>20)
			{
				SOCSmooth.DeltaValue = 0;
				SOCSmooth.EstmatType = TYPE_NULL;
				ReDownCnt[2] = 0;
			}
		}
		else
		{
			if(ReDownCnt[2])
			{
				ReDownCnt[2]--;
			}
		}
	}
	else
	{
		ReDownCnt[2] = 0;
	}

	/* 如果充电触发了第二阶修正，在修正过程中发现电压跌落则停止本次修正*/
	if((SOCSmooth.EstmatType == TYPE_2_HIGH)&&(SOCSmooth.DeltaValue != 0))
	{
		if(SocInputData.MaxVolt <= (High_Volt2 - SmoothVolt))
		{
			if(++ReDownCnt[3]>20)
			{
				SOCSmooth.DeltaValue = 0;
				SOCSmooth.EstmatType = TYPE_NULL;
				ReDownCnt[3] = 0;
			}
		}
		else
		{
			if(ReDownCnt[3])
			{
				ReDownCnt[3]--;
			}
		}
	}
	else
	{
		ReDownCnt[3] = 0;
	}
}
/*--------------------------------------
名	称:	SOC_AhCount

功	能:	安时积分

参	数:	void

返回值:	void
--------------------------------------*/
static void  SOC_AhCount(void)
{
    volatile unsigned long llwd_delta_ah; //unit : 1mAh

	#ifdef SOC_CURRENT_MDF_CAY 
	static unsigned short temp_mAmS = 0;
	static unsigned char CurrCompOperCnt = 0;
	#endif

	#ifdef SOC_VOLTAGE_MDF_CAY 
	//unsigned short TempSocPct = 0;
	static unsigned short DisSOC_H = 0,DisSOC_L = 0;
	static unsigned short ChgSOC_H = 0,ChgSOC_L = 0;
	#endif
	
    /*--充电过程--*/
    if (ChgAhAcc > chgAhAccBak)
    {
        llwd_delta_ah = ChgAhAcc - chgAhAccBak;

        if (llwd_delta_ah >= AH_ABNORMAL_VALUE) //prevent Ah error
        {
            ChgAhAcc = chgAhAccBak;
            return ;//待优化
        }

        if (StudyFlag == 1)
        {
            ChgCapmAh += llwd_delta_ah;
        }

        SocDataStore.TotalChg_mAh += llwd_delta_ah;

        if (SocDataStore.TotalChg_mAh >= 1000)
        {
            SocDataStore.TotalChg_Ah += SocDataStore.TotalChg_mAh / 1000;
            SocDataStore.TotalChg_mAh %= 1000;
        }

		#ifdef SOC_VOLTAGE_MDF_CAY
		
		#if 0
		TempSocPct = SOC_CalcOcvPct();
		
		if(TempSocPct != 100)
		{
			llwd_delta_ah = llwd_delta_ah * TempSocPct/100;
		}
		#endif

		if(DisSOC_H || DisSOC_L)
		{
			DisSOC_H = 0;
			DisSOC_L = 0;
		}
 // TODO: 暂时屏蔽		
//		if(SocMdfPct > 100)//SOC偏低，需要向上修
//		{
//			if(ChgSOC_H)
//			{
//				SocMdfPct += ChgSOC_H;
//			}
//			
//			llwd_delta_ah = llwd_delta_ah * SocMdfPct/100;
//			ChgSOC_H = SocMdfPct % 100;
//		}
//		else if(SocMdfPct < 100)//SOC偏高，需要向下修
//		{
//			ChgSOC_L += SocMdfPct;

//			if(ChgSOC_L >= 100)
//			{
//				llwd_delta_ah = llwd_delta_ah * ChgSOC_L/100;
//				ChgSOC_L = ChgSOC_L % 100;
//			}
//			else
//			{
//				llwd_delta_ah = 0;
//			}
//		}
		#endif

#if 0
        //充电时，SOC需要向下修正
        //充电时，真实安时积分每增加0.2%,平滑处理时少增加0.1%
        if ((1 == SOCSmooth.FlagAhIntglBak) && (SOC_DIR_MINUS == SOCSmooth.FlagDir)
			&&(SocInputData.AbsCur > SmoothCurr)
			&&(SOCSmooth.EstmatType == TYPE_OCV))
        {
            SOCSmooth.AhIntglBak += llwd_delta_ah;

            if (SOCSmooth.AhIntglBak >= SocDataStore.ActualCap / 500)
            {
                llwd_delta_ah = SocDataStore.ActualCap / 1000;

				SOCSmooth.AhIntglBak -= SocDataStore.ActualCap / 500;

                if (SOCSmooth.DeltaValue > SocDataStore.ActualCap / 1000)
                {
                    SOCSmooth.DeltaValue -= SocDataStore.ActualCap / 1000;
                }
                else
                {
                    SOCSmooth.FlagAhIntglBak = 0;
                    SOCSmooth.DeltaValue = 0;
					SOCSmooth.AhIntglBak = 0;
                }
            }
            else
            {
                llwd_delta_ah = 0;
            }
        }
#endif
       #ifdef	SOC_TEMP_MDF_CAY
	   llwd_delta_ah = update_llwd_by_temp(SocInputData.MaxT,llwd_delta_ah); 	   
	   #endif
		//if(TempSocCap)
		{
			//llwd_delta_ah += TempSocCap;
		}

		/*释放放电过程冻结的容量*/
		/*释放的这部分电量不参与学习，最坏的结果是学习的FCC偏小一点，导致在2%停留时间长一点*/
		/*如果误学习的FCC偏大，则放电末端可能会存在跳变*/
		#ifdef SOC_CURRENT_MDF_CAY 
		if(SOCSmooth.CurrFrostCap != 0)
		{
			if(++CurrCompOperCnt > 4)
			{
				CurrCompOperCnt = 0;
				if(SOCSmooth.CurrFrostCap> 1)
				{
					SOCSmooth.CurrFrostCap -= 1;
					llwd_delta_ah += 1;/*-$-*/
				}
				else
				{
					SOCSmooth.CurrFrostCap = 0;
					temp_mAmS = 0;
				}
			}
		}
		else
		{
			CurrCompOperCnt = 0;
		}
		#endif
		
        SocDataStore.RemainCap += llwd_delta_ah;

        if (SocDataStore.RemainCap > SocDataStore.ActualCap)
        {
            SocDataStore.RemainCap = SocDataStore.ActualCap;
        }
    }

    /*--放电过程--*/
    if (DchAhAcc > DchAhAccBak)
    {
        llwd_delta_ah = DchAhAcc - DchAhAccBak;

        if (llwd_delta_ah >= AH_ABNORMAL_VALUE)
        {
            DchAhAcc = DchAhAccBak;
            return ;//待优化
        }

        /*计算累计放电量，单位Ah*/
        SocDataStore.TotalDch_mAh += llwd_delta_ah;

        if (SocDataStore.TotalDch_mAh >= 1000)
        {
            SocDataStore.TotalDch_Ah += SocDataStore.TotalDch_mAh / 1000;
            SocDataStore.TotalDch_mAh %= 1000;
        }

        /*--计算循环次数--*/
        SocDataStore.SumDchmAh += llwd_delta_ah;

        if (SocDataStore.SumDchmAh >= SocDataStore.ActualCap)
        {
            SocDataStore.BattCycleCnt++;
            SocDataStore.SumDchmAh -= SocDataStore.ActualCap;
        }

		#ifdef SOC_VOLTAGE_MDF_CAY
		
		#if 0
		TempSocPct = SOC_CalcOcvPct();
		
		if(TempSocPct != 100)
		{
			llwd_delta_ah = llwd_delta_ah * TempSocPct/100;
		}
		#endif

		if(ChgSOC_H || ChgSOC_L)
		{
			ChgSOC_H = 0;
			ChgSOC_L = 0;
		}
        
        // TODO: 暂时屏蔽		
//		if(SocMdfPct > 100)//SOC偏高，需要向下修
//		{
//			if(DisSOC_H)
//			{
//				SocMdfPct += DisSOC_H;
//			}
//			
//			llwd_delta_ah = llwd_delta_ah * SocMdfPct/100;
//			DisSOC_H = SocMdfPct % 100;
//		}
//		else if(SocMdfPct < 100)//SOC偏低，需要向上修
//		{
//			DisSOC_L += SocMdfPct;

//			if(DisSOC_L >= 100)
//			{
//				llwd_delta_ah = llwd_delta_ah * DisSOC_L/100;
//				DisSOC_L = DisSOC_L % 100;
//			}
//			else
//			{
//				llwd_delta_ah = 0;
//			}
//		}
		#endif

#if 0
        //放电时，SOC需要向上修正
        //放电时，真实安时积分每减少0.2%,平滑处理时少减少0.1%
        if ((1 == SOCSmooth.FlagAhIntglBak) && (SOC_DIR_PLUS == SOCSmooth.FlagDir)
			&&(SocInputData.AbsCur > SmoothCurr)
			&&(SOCSmooth.EstmatType == TYPE_OCV))
        {
            SOCSmooth.AhIntglBak += llwd_delta_ah;

            if (SOCSmooth.AhIntglBak >= SocDataStore.ActualCap / 500)
            {
                llwd_delta_ah = SocDataStore.ActualCap / 1000;

				SOCSmooth.AhIntglBak -= SocDataStore.ActualCap / 500;

                if (SOCSmooth.DeltaValue > SocDataStore.ActualCap / 1000)
                {
                    SOCSmooth.DeltaValue -= SocDataStore.ActualCap / 1000;
                }
                else
                {
                    SOCSmooth.FlagAhIntglBak = 0;
                    SOCSmooth.DeltaValue = 0;
					SOCSmooth.AhIntglBak = 0;
                }
            }
            else
            {
                llwd_delta_ah = 0;
            }
        }
#endif
        #ifdef	 SOC_TEMP_MDF_CAY
		llwd_delta_ah = update_llwd_by_temp(SocInputData.MinT,llwd_delta_ah);	   	
        #endif

		#ifdef SOC_CURRENT_MDF_CAY 
		/*电流小于阈值，并且存在冻结容量时，则逐渐释放冻结的容量*/
		if((SocInputData.AbsCur <= CUR_MDF_THD) && (SOCSmooth.CurrFrostCap != 0))
		{
			if(++CurrCompOperCnt  > 4)
			{
				CurrCompOperCnt = 0;
				
				if(SOCSmooth.CurrFrostCap> 1)
				{
					SOCSmooth.CurrFrostCap -= 1;
					if(llwd_delta_ah > 1)
					{
						llwd_delta_ah -= 1;/*-$-*/
					}
					else
					{
						llwd_delta_ah = 0;
					}
				}
				else
				{
					SOCSmooth.CurrFrostCap = 0;
					temp_mAmS = 0;
				}
			}
		}
		
		/*电流大于阈值，则开始统计临时冻结容量*/
		if(SocInputData.AbsCur > CUR_MDF_THD)
		{
			temp_mAmS += SocInputData.AbsCur * Soc_CurrMdf(SocInputData.AbsCur/1000)/1000;
			
			if(temp_mAmS >= SOC_mAH_FACTOR)
			{
				SOCSmooth.CurrFrostCap += temp_mAmS/SOC_mAH_FACTOR;
				llwd_delta_ah += temp_mAmS/SOC_mAH_FACTOR;/*-$-*/
				temp_mAmS %= SOC_mAH_FACTOR;
			}
		}
		#endif

        if (SocDataStore.RemainCap < llwd_delta_ah)
        {
            SocDataStore.RemainCap = 0;
        }
        else
        {
            SocDataStore.RemainCap -= llwd_delta_ah;
        }

    }
	
    chgAhAccBak = ChgAhAcc;
    DchAhAccBak = DchAhAcc;
}

/*--------------------------------------
名	称:	SOC_AhSmooth

功	能:	平滑修正

参	数:	void

返回值:	void
--------------------------------------*/
void SOC_AhSmooth(void)
{
    if (SOCSmooth.Cnt < TIME_20S)
    {
        SOCSmooth.Cnt++;
    }
    else
    {
        SOCSmooth.Cnt = TIME_20S;
    }

    if (SOCSmooth.DeltaValue == 0)
    {
        SOCSmooth.EstmatType = 0;
        SOCSmooth.Cnt = 0;
        SOCSmooth.FlagAhIntglBak = 0;
		SOCSmooth.AhIntglBak = 0;
        return;
    }

    if (SOCSmooth.EstmatType == TYPE_1_HIGH || SOCSmooth.EstmatType == TYPE_1_LOW)
    {
        SOCSmooth.TimeInterval = TIME_1S;
    }
    else if (SOCSmooth.EstmatType == TYPE_2_HIGH || SOCSmooth.EstmatType == TYPE_2_LOW)
    {
        SOCSmooth.TimeInterval = TIME_1S;
    }
    else if (SOCSmooth.EstmatType == TYPE_OCV)
    {
        SOCSmooth.TimeInterval = TIME_1S;
    }
    else
    {
        SOCSmooth.TimeInterval = TIME_1S;
    }

	if((SocInputData.AbsCur > 15000)&&(SocInputData.MinVolt <= 2650))		// 40A
	{
        SOCSmooth.TimeInterval = TIME_1S;
	}

    if (SOCSmooth.Cnt >= SOCSmooth.TimeInterval)
    {
        SOCSmooth.Cnt = 0;

        if (SocInputData.Mode == BM_CHGING)
        {
            if ((SOCSmooth.FlagDir == SOC_DIR_PLUS)&&(SocInputData.AbsCur > SmoothCurr))
            {
                if (SocDataStore.RemainCap < SocDataStore.ActualCap)
                {
                    SocDataStore.RemainCap += SocDataStore.ActualCap / 1000;

                    if (SOCSmooth.DeltaValue >= (SocDataStore.ActualCap / 1000))
                    {
                        SOCSmooth.DeltaValue -= SocDataStore.ActualCap / 1000;
                    }
                    else
                    {
                        SOCSmooth.DeltaValue = 0;
                    }
                }
                else
                {
                    SOCSmooth.DeltaValue = 0U;
                }

                if (SocDataStore.RemainCap > SocDataStore.ActualCap)
                {
                    SocDataStore.RemainCap = SocDataStore.ActualCap;
                }
            }
            else if (SOCSmooth.FlagDir == SOC_DIR_MINUS)
            {
                if (SOCSmooth.FlagAhIntglBak == 0)
                {
                    SOCSmooth.FlagAhIntglBak = 1;
                    SOCSmooth.AhIntglBak = 0;
                }
            }
        }
        else
        {
            if ((SOCSmooth.FlagDir == SOC_DIR_MINUS)&&(SocInputData.AbsCur > SmoothCurr))
            {
                if (SocDataStore.RemainCap >= SocDataStore.ActualCap / 1000)
                {
                    SocDataStore.RemainCap -= SocDataStore.ActualCap / 1000;

                    if (SOCSmooth.DeltaValue >= (SocDataStore.ActualCap / 1000))
                    {
                        SOCSmooth.DeltaValue -= SocDataStore.ActualCap / 1000;
                    }
                    else
                    {
                        SOCSmooth.DeltaValue = 0;
                    }
                }
                else
                {
                    SOCSmooth.DeltaValue = 0;
                }
            }
            else if (SOCSmooth.FlagDir == SOC_DIR_PLUS)
            {
                if (SOCSmooth.FlagAhIntglBak == 0)
                {
                    SOCSmooth.FlagAhIntglBak = 1;
                    SOCSmooth.AhIntglBak = 0;
                }
            }
        }
    }
}

/*--------------------------------------
名	称:	SOC_SOCCalc

功	能:	计算SOC数值

参	数:	void

返回值:	void
--------------------------------------*/
void SOC_SOCCalc(void)
{
    static unsigned char SaveOk = 0, SaveOk1 = 0, cnt = 0;

    sTempSoc = (unsigned short)(SocDataStore.RemainCap * 1000U / SocDataStore.ActualCap); 
    SocAhCnt.Soc = sTempSoc;
    /* 只改变显示SOC分辨率为1%，且逢0.5%进1%，否则不变*/
    if ((sTempSoc % 10U) >= 5U)
    {
        SocAhCnt.SocDis = (unsigned char)(sTempSoc / 10U);
        SocAhCnt.SocDis += 1U;
    }
    else
    {
        SocAhCnt.SocDis = (unsigned char)(sTempSoc / 10U);
    }

    if ((SocAhCnt.SocDis == 100)/*&&(SOCSmooth.DisSmoothFlag != 0x5A)*/)//电量掉到98然后再充电就限制不住了
    {
        if ((SocInputData.Mode == BM_CHG_COMPLETE) || (SaveOk == 0x5A))
        {
            if (SaveOk != 0x5A)	/*满充时同步一次剩余容量*/
            {
                SocDataStore.RemainCap = SocDataStore.ActualCap;
				SOCSmooth.DeltaValue = 0;
            }
            SocAhCnt.SocDis = 100;
            SaveOk = 0x5A;
        }
        else
        {
            SocAhCnt.SocDis = 99;
        }
    }
    else
    {
        SaveOk = 0;
    }

    /*总压小于14V时，强制SOC等于1%*/
    if ((SocInputData.MinVolt <= 2500 || SocInputData.SumVolt < 20000) 
		&& ((SocAhCnt.SocDis > 1)&&(SocAhCnt.SocDis == 2 || SocInputData.MinVolt <= 2500)))//2750
    {
        if (++cnt > 10)
        {
			if(SocAhCnt.SocDis != 1)
			{
                SocDataStore.RemainCap = SocDataStore.ActualCap * 11 / 1000;
				SOCSmooth.DeltaValue = 0;
			}
			SocAhCnt.SocDis = 1;
			SOCSmooth.DisSmoothFlag = 0xA5;
        }
    }
    else
    {
        if (cnt)
        {
            cnt--;
        }
    }

    if ((SocAhCnt.SocDis <= 1) && (SocInputData.Mode == BM_NOTCHG) && (SOCSmooth.DisSmoothFlag != 0xA5))
    {
        if ((SocInputData.Mode == BM_DCH_COMPLETE) || (SaveOk1 == 0x5A))
        {
            if (SaveOk1 != 0x5A)/*过放时同步一次剩余容量*/
            {
                SocDataStore.RemainCap = 0;
				SOCSmooth.DeltaValue = 0;
            }
            SocAhCnt.SocDis = 0;
            SaveOk1 = 0x5A;
        }
        else if ((SocInputData.MinVolt <= 2500 || SocInputData.SumVolt < 20000) || (SaveOk1 == 0xA5))
        {
            if (SaveOk1 != 0xA5)/*限制1%时同步一次剩余容量*/
            {
                if(SocDataStore.RemainCap > SocDataStore.ActualCap * 11 / 1000)
                   SocDataStore.RemainCap = SocDataStore.ActualCap * 11 / 1000;
				SOCSmooth.DeltaValue = 0;
            }
			if(SocAhCnt.SocDis>1)
               SocAhCnt.SocDis = 1;
			SOCSmooth.DisSmoothFlag = 0xA5;
            SaveOk1 = 0xA5;
        }
        else
        {
			if(SaveOk1 != 0xA0 && !BatStatus.Bit.DisUnderVol)
			{
				SocAhCnt.SocDis = 1;
			}
        }
    }
    else if ((SocAhCnt.SocDis == 1) && (SocInputData.Mode == BM_CHGING))/*防止放电至1%后，插充电器再移除充电器，SOC跳到2%*/
    {
        SaveOk1 = 0xA0;
    }
    else
    {
        SaveOk1 = 0;
    }
}

/*----------------------------------
名	称:	SOC_CalcFun

功	能:	SOC计算主函数

参	数:	void

返回值:	void
----------------------------------*/
void SOC_CalcFun(void)
{
    SOC_Input();
    SOC_DataSaveTiming(5);	//SOC定时存储
    if (SocInputData.ValidFlag)
    {
        SocInputData.ValidFlag = 0;
		//SOC_CalcLib();
		SOC_CapStudy();
		SOC_SelfLoss();
		SOC_AhCount();
		SOC_EstmatPre();
//		SOC_AhSmooth();
		SOC_SOCCalc();
//		SOC_CalcOcvPct();		
//		SOC_SOHCalc();
    }
}



