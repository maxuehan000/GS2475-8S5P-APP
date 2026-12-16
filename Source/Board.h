
#ifndef __BOARD_H__
#define __BOARD_H__


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


/* System Config */

/* ADC Config */
#define ADC_CELL_NTC1           ADC_CH_12_PC1
#define ADC_CELL_NTC2           ADC_CH_13_PC2
#define ADC_CELL_NTC3           ADC_CH_14_PC3
#define ADC_MOS_NTC1            ADC_CH_1_PA0
#define ADC_MOS_NTC2            ADC_CH_2_PA1
#define ADC_MOS_NTC3            ADC_CH_3_PA2

#define ADC_OPA_CUR				ADC_CH_7_PA6
#define ADC_ID_PWR				ADC_CH_10_PB1
#define ADC_PACK_VOL			ADC_CH_9_PB0
#define ADC_CCR_AD				ADC_CH_7

/* UART Config */
#define UART_DEBUG_PERIPH		UART5//USART1
#define UART_HOSTCOM_PERIPH		LPUART//USART3


/* IIC Config */
#define I2C_RTC_ADDR			0xA2
#define I2C_RTC_PERIPH			I2C1
#define I2C_RTC_SCL_PIN			GPIO_PIN_6
#define I2C_RTC_SDA_PIN			GPIO_PIN_7
#define I2C_RTC_PORT        	GPIOB

/* IIC Config */
#define I2C_AFE_ADDR			0x68
#define I2C_AFE_PERIPH			I2C2
#define I2C_AFE_INDEX			0
#define I2C_AFE_SCL_PORT       	GPIOB
#define I2C_AFE_SCL_PIN			GPIO_PIN_10
#define I2C_AFE_SDA_PORT       	GPIOB
#define I2C_AFE_SDA_PIN			GPIO_PIN_11

#define I2C_SPEED_80K           80000
#define I2C_SPEED_100K			100000
#define I2C_SPEED_125K			125000
#define I2C_SPEED_400K			400000

/* IO Config */
#define CAN_RX_Port						GPIOA
#define CAN_RX_Pin						GPIO_PIN_11
#define CAN_TX_Port						GPIOA
#define CAN_TX_Pin						GPIO_PIN_12

#define LED1_GR_Port               GPIOB
#define LED1_GR_Pin                GPIO_PIN_13
#define LED2_GR_Port               GPIOC
#define LED2_GR_Pin                GPIO_PIN_2
#define LED3_GR_Port               GPIOC
#define LED3_GR_Pin                GPIO_PIN_3

//#define LED_OUT_Port               GPIOC
//#define LED_OUT_Pin                GPIO_PIN_9

//#define SPI_WP_Port             GPIOA
//#define SPI_WP_Pin              GPIO_PIN_9

//#define PCHG_Port             GPIOB
//#define PCHG_Pin              GPIO_PIN_14

#define PDSG_Port             GPIOB
#define PDSG_Pin              GPIO_PIN_13

//#define EN_CON_Port             GPIOC
//#define EN_CON_Pin              GPIO_PIN_8

#define MCAN_VDD_Port            GPIOA
#define MCAN_VDD_Pin             GPIO_PIN_15

#define NTC_EN_Port             GPIOA
#define NTC_EN_Pin              GPIO_PIN_3

//#define ID_PWR_Port             GPIOA
//#define ID_PWR_Pin              GPIO_PIN_2

//#define M485_VDD_Port          GPIOC 
//#define M485_VDD_Pin           GPIO_PIN_7

//#define M485_RE_Port          GPIOB
//#define M485_RE_Pin           GPIO_PIN_0

//#define CFETOFF_Port          GPIOB
//#define CFETOFF_Pin           GPIO_PIN_3

//#define DFETOFF_Port          GPIOB
//#define DFETOFF_Pin           GPIO_PIN_4

//#define  ND_MCU_Port         GPIOD
//#define  ND_MCU_Pin          GPIO_PIN_2

#define  Pack_EN_Port         GPIOB
#define  Pack_EN_Pin          GPIO_PIN_12
// AD 通道定义
#define  Pack_AD_Port         GPIOB
#define  Pack_AD_Pin          GPIO_PIN_0

#define  ID_AD_Port         GPIOB
#define  ID_AD_Pin          GPIO_PIN_1

#define OPA_CUR_Port					GPIOA
#define OPA_CUR_Pin						GPIO_PIN_6
#define OPAMP_VP_Port					GPIOA
#define OPAMP_VP_Pin					GPIO_PIN_7
#define OPAMP_VN_Port					GPIOC
#define OPAMP_VN_Pin					GPIO_PIN_5
#define OPA_BIAS_Port					GPIOC
#define OPA_BIAS_Pin					GPIO_PIN_4

#define ID_EN_Port					GPIOB
#define ID_EN_Pin					GPIO_PIN_2

#define EN_5V_Port						GPIOC
#define EN_5V_Pin						GPIO_PIN_13

#define CHG_OV2_Port					GPIOC
#define CHG_OV2_Pin						GPIO_PIN_9

#define SYS_LED_Port						GPIOC
#define SYS_LED_Pin							GPIO_PIN_10
#define FUSE_BLOW_Port					GPIOC
#define FUSE_BLOW_Pin					GPIO_PIN_6
#define KEY_DET_Port					GPIOB
#define KEY_DET_Pin						GPIO_PIN_15
#define CAN_IN_Port						GPIOB
#define CAN_IN_Pin						GPIO_PIN_14
// IO 功能口定义：串口TX&RX为复用
#define UART5_TX_Port        			GPIOC
#define UART5_TX_Pin		 			GPIO_PIN_12
#define UART5_TX_AF			 			GPIO_AF6_UART5

#define UART5_RX_Port        			GPIOD
#define UART5_RX_Pin		 			GPIO_PIN_2
#define UART5_RX_AF			 			GPIO_AF6_UART5

#define AFE_ALTN_Port					GPIOC
#define AFE_ALTN_Pin					GPIO_PIN_11

/* SWD引脚定义 */
#define SWD_PORT				GPIOA
#define SWDIO_PIN				GPIO_PIN_13
#define SWCLK_PIN				GPIO_PIN_14

#define W25_SPI_CS_Port					GPIOB
#define W25_SPI_CS_Pin					GPIO_PIN_6
#define W25_SPI_CLK_Pin					GPIO_PIN_3
#define W25_SPI_MISO_Pin				GPIO_PIN_4
#define W25_SPI_MOSI_Pin				GPIO_PIN_5
#define W25_SPI_Port					GPIOB
#define W25_SPI_CLK_AF					GPIO_AF1_SPI1
#define W25_SPI_MISO_AF					GPIO_AF1_SPI1
#define W25_SPI_MOSI_AF					GPIO_AF1_SPI1
#define W25_WRITE_Port					GPIOB
#define W25_WRITE_Pin					GPIO_PIN_7

#define PACK_EN_OFF()		    {GPIO_ResetBits(Pack_EN_Port, Pack_EN_Pin);}
#define PACK_EN_ON()			{GPIO_SetBits(Pack_EN_Port, Pack_EN_Pin);}

#define CHG_OV2_ACTIVE()				(GPIO_ReadInputDataBit(CHG_OV2_Port, CHG_OV2_Pin)==0)

#define PDSG_OFF()		    {GPIO_ResetBits(PDSG_Port, PDSG_Pin);}
#define PDSG_ON()			{GPIO_SetBits(PDSG_Port, PDSG_Pin);}

//#define PCHG_OFF()		    {GPIO_ResetBits(PCHG_Port, PCHG_Pin);}
//#define PCHG_ON()			{GPIO_SetBits(PCHG_Port, PCHG_Pin);}

//#define DFETOFF_OFF()		    {GPIO_ResetBits(DFETOFF_Port, DFETOFF_Pin);}
//#define DFETOFF_ON()			{GPIO_SetBits(DFETOFF_Port, DFETOFF_Pin);}

//#define CFETOFF_OFF()		    {GPIO_ResetBits(CFETOFF_Port, CFETOFF_Pin);}
//#define CFETOFF_ON()			{GPIO_SetBits(CFETOFF_Port, CFETOFF_Pin);}

////#define M485_RE_EN()		    {GPIO_ResetBits(M485_RE_Port, M485_RE_Pin);}
////#define M485_TE_EN()			{GPIO_SetBits(M485_RE_Port, M485_RE_Pin);}

#define MCAN_VDD_OFF()		    {GPIO_ResetBits(MCAN_VDD_Port, MCAN_VDD_Pin);}
#define MCAN_VDD_ON()			{GPIO_SetBits(MCAN_VDD_Port, MCAN_VDD_Pin);}

////#define M485_VDD_OFF()		    {GPIO_ResetBits(M485_VDD_Port, M485_VDD_Pin);}
////#define M485_VDD_ON()			{GPIO_SetBits(M485_VDD_Port, M485_VDD_Pin);}

//#define EN_CON_OFF()			{GPIO_ResetBits(EN_CON_Port, EN_CON_Pin);}
//#define EN_CON_ON()			{GPIO_SetBits(EN_CON_Port, EN_CON_Pin);}
#define SYS_LED_OFF()		        {GPIO_ResetBits(SYS_LED_Port, SYS_LED_Pin);}
#define SYS_LED_ON()			    {GPIO_SetBits(SYS_LED_Port, SYS_LED_Pin);}
#define GR1_LED_OFF()		        //{GPIO_ResetBits(LED1_GR_Port, LED1_GR_Pin);}
#define GR1_LED_ON()			    //{GPIO_SetBits(LED1_GR_Port, LED1_GR_Pin);}
#define GR2_LED_OFF()		        //{GPIO_ResetBits(LED2_GR_Port, LED2_GR_Pin);}
#define GR2_LED_ON()			    //{GPIO_SetBits(LED2_GR_Port, LED2_GR_Pin);}
#define GR3_LED_OFF()		        //{GPIO_ResetBits(LED3_GR_Port, LED3_GR_Pin);}
#define GR3_LED_ON()			    //{GPIO_SetBits(LED3_GR_Port, LED3_GR_Pin);}
//#define LED_OUT_OFF()		        {GPIO_ResetBits(LED_OUT_Port, LED_OUT_Pin);}
//#define LED1_OUT_ON()			    {GPIO_SetBits(LED_OUT_Port, LED_OUT_Pin);}

//#define SPI_WP_OFF()		        {GPIO_ResetBits(SPI_WP_Port, SPI_WP_Pin);}
//#define SPI_WP_ON()			{GPIO_SetBits(SPI_WP_Port, SPI_WP_Pin);}

#define NTC_EN_OFF()		    	{GPIO_ResetBits(NTC_EN_Port, NTC_EN_Pin);}
#define NTC_EN_ON()            	{GPIO_SetBits(NTC_EN_Port, NTC_EN_Pin);}

#define OPA_BIAS_OFF()					{GPIO_ResetBits(OPA_BIAS_Port, OPA_BIAS_Pin);}
#define OPA_BIAS_ON()					{GPIO_SetBits(OPA_BIAS_Port, OPA_BIAS_Pin);} 

#define ID_PWR_OFF()		    {GPIO_ResetBits(ID_EN_Port, ID_EN_Pin);}
#define ID_PWR_ON()            	{GPIO_SetBits(ID_EN_Port, ID_EN_Pin);}

#define FUSE_BLOW_OFF()                 {GPIO_ResetBits(FUSE_BLOW_Port, FUSE_BLOW_Pin);}
#define FUSE_BLOW_ON()                  {GPIO_SetBits(FUSE_BLOW_Port, FUSE_BLOW_Pin);}  

#define CAN_5V_OFF()					{GPIO_ResetBits(EN_5V_Port, EN_5V_Pin);}
#define CAN_5V_ON()						{GPIO_SetBits(EN_5V_Port, EN_5V_Pin);} 

#define W25_SPI_NSS()					{GPIO_ResetBits(W25_SPI_CS_Port, W25_SPI_CS_Pin);}
#define W25_SPI_PUS()					{GPIO_SetBits(W25_SPI_CS_Port, W25_SPI_CS_Pin);}
#define W25X40_HW_UNLOCK()				{GPIO_SetBits(W25_WRITE_Port, W25_WRITE_Pin);}
#define W25X40_HW_LOCK()				{GPIO_ResetBits(W25_WRITE_Port, W25_WRITE_Pin);}
//#define ND_MCU_OFF()			{GPIO_ResetBits(ND_MCU_Port, ND_MCU_Pin);}
//#define ND_MCU_ON()			{GPIO_SetBits(ND_MCU_Port, ND_MCU_Pin);}

//#define KEY_DET_Port			GPIOB
//#define KEY_DET_Pin			GPIO_PIN_5        //IO_S_INIT

//#define IO_SWON_Port			GPIOA
//#define IO_SWON_Pin			GPIO_PIN_8

//#define R485_WKUP_Port			GPIOC
//#define R485_WKUP_Pin			GPIO_PIN_6

//#define PDIS_INT_Port			GPIOB
//#define PDIS_INT_Pin			GPIO_PIN_1

//#define CAN_WKUP_Port			GPIOB
//#define CAN_WKUP_Pin			GPIO_PIN_15

//#define O2nD_DET_Port			GPIOB
//#define O2nD_DET_Pin			GPIO_PIN_12

//#define ALERT_Port			GPIOB
//#define ALERT_Pin				GPIO_PIN_9

#define GET_ALERT()				(GPIO_ReadInputDataBit(AFE_ALTN_Port, AFE_ALTN_Pin)==Bit_RESET )

#define GET_2nD_DET()           0 // (GPIO_ReadInputDataBit(O2nD_DET_Port, O2nD_DET_Pin)==Bit_RESET )

#define GET_CAN_WKUP()			0// (GPIO_ReadInputDataBit(CAN_WKUP_Port, CAN_WKUP_Pin)==Bit_RESET )

#define GET_PDIS_INT()			0 // (GPIO_ReadInputDataBit(PDIS_INT_Port, PDIS_INT_Pin)==Bit_RESET )

#define GET_IO_SWON()			0 //(GPIO_ReadInputDataBit(IO_SWON_Port, IO_SWON_Pin)==Bit_RESET )

#define GET_485_WKUP()          (GPIO_ReadInputDataBit(UART5_RX_Port, UART5_RX_Pin)==Bit_RESET )

#define GET_KEY_DET()			(GPIO_ReadInputDataBit(KEY_DET_Port, KEY_DET_Pin)==Bit_RESET )//IO_S_INIT

/* PWM Config */
#define PWM_CC_PSC			    (0L)		// TIM5: 32 MHz
#define PWM_CC_FREQ			    (20000L)	// 20 KHz
#define PWM_CC_PERIOD			(u32)((SystemCoreClock/2)/(PWM_CC_PSC+1)/PWM_CC_FREQ)
#define PWM_CC_DUTY_100		    (u32)(PWM_CC_PERIOD)
#define PWM_CC_DUTY_10		    (u32)(PWM_CC_PERIOD/10)
#define PWM_CC_DUTY_1		    (u32)(PWM_CC_PERIOD/100)
#define PWM_CC_DUTY(_set)		{TIM_SetCmp4(TIM5, _set);}

#define PWM_BZ_PSC				(0L)		// TIM3: 32 MHz
#define PWM_BZ_FREQ				(2000L)		// 2 KHz
#define PWM_BZ_PERIOD			(u32)((SystemCoreClock/2)/(PWM_BZ_PSC+1)/PWM_BZ_FREQ)
#define PWM_BZ_DUTY_1		    (u32)(PWM_BZ_PERIOD*0.01)
#define PWM_BZ_DUTY(_set)		{TIM_SetCmp2(TIM3, _set);}

#define PWM_BUZZER_ON()         {TIM_SetCmp2(TIM3, PWM_BZ_PERIOD);}  
#define PWM_BUZZER_OFF()         {TIM_SetCmp2(TIM3, 0);}  

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __BOARD_H__ */

