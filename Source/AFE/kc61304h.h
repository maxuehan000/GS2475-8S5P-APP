/*****************************************************************************
 * Copyright(c) QCG, 2025. All rights reserved.
 *
 * QCG [R13] Source Code Reference Design
 * File: R13.h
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

#ifndef _KC61304H_H_
#define _KC61304H_H_

/*****************************************************************************
 * #include section
 * add #include here
 *****************************************************************************/
#include "kc61304h_reg.h"
#include "kc61304h_user_setting.h"

#ifndef NULL
    #define NULL (void *)0
#endif

//#ifndef DWORD
//    typedef unsigned long DWORD;
//#endif
//#ifndef CHAR
//    typedef char CHAR;
//#endif

#ifdef USE_PRIVATE_INT
    typedef unsigned char uint8_t;
    typedef unsigned short uint16_t;
    typedef unsigned long uint32_t;
    typedef signed char int8_t;
    typedef signed short int16_t;
    typedef signed long int32_t;
    typedef signed long long int64_t;
#else
    #include "stdint.h"
#endif


#pragma anon_unions

/*****************************************************************************
 * const section
 * add const #define here
 *****************************************************************************/
// Basic configuration

#define RSENSE                                  (500L) // uOhm
#define CELL_NUMBER                             (8)

// cell voltage
#define KC61304H_CELL_VOLT_LSB_MV				(5L) //(0.15625)mV/LSB
#define KC61304H_CELL_VOLT_FACTOR				(32L)
// high voltage
#define	KC61304H_HIGH_VOLT_LSB_MV				(5L) //(2.5)mV/LSB
#define	KC61304H_HIGH_VOLT_FACTOR				(2L)
// low voltage
#define	KC61304H_LOW_VOLT_LSB_MV				(5L) // (0.3125)mV/LSB
#define	KC61304H_LOW_VOLT_FACTOR				(16L)
// internal thm / thm0 / thm1 / GP1V
#define KC61304H_THM_VOLT_LSB_MV				(5L) //(0.078125)mV/LSB
#define KC61304H_THM_VOLT_FACTOR				(64L)
#define KC61304H_THM_REF_VOLT_MV				(2560)	// reference voltage
#define KC61304H_THM_DIV_RES_OHM				(20000)	//divider resistor
#define KC61304H_THM_ITMP_REF_MV				(546)
#define KC61304H_THM_ITMP_REF_0C1				(250)
#define KC61304H_THM_ITMP_LSB_MV				(192)	// (0.192)mV/LSB
#define KC61304H_THM_ITMP_FACTOR				(1000)
// current
#define KC61304H_ISENS_VOLT_LSB_NV				(15625L) //(7.8125)uV/LSB
#define KC61304H_ISENS_VOLT_FACTOR				(2L)

/**************************************************************
 * SDK EAGLE SENOIR VERSION
 **************************************************************/
#define KC61304H_VER							(0x0001U)

#define KC_STATUS_OK							0x00
#define KC_STATUS_ERROR							0x01

#define KC_STATUS_PECERR						0x81
#define KC_STATUS_NOT_MATCH						0x82
#define KC_STATUS_INVALID_PARAMETER				0x83
#define KC_STATUS_REGS_CHANGE					0x84
#define KC_STATUS_TIMEOUT						0x85

/**************************************************************
 * ADT section
 * add Abstract Data Type definition here
 **************************************************************/

typedef enum
{
	KC61304H_REQ_CH_VTS = 0,			// 0x00: VTS
	KC61304H_REQ_CH_CELL01 = 1, 		// 0x01-0x11: CELL#1~#13
	KC61304H_REQ_CH_CELL02,
	KC61304H_REQ_CH_CELL03,
	KC61304H_REQ_CH_CELL04,
	KC61304H_REQ_CH_CELL05,
	KC61304H_REQ_CH_CELL06,
	KC61304H_REQ_CH_CELL07,
	KC61304H_REQ_CH_CELL08,
	KC61304H_REQ_CH_CELL09,
	KC61304H_REQ_CH_CELL10,
	KC61304H_REQ_CH_CELL11,
	KC61304H_REQ_CH_CELL12,
	KC61304H_REQ_CH_CELL13,
	KC61304H_REQ_CH_VBAT = 0x0E,		// 0x0E: VBAT
	KC61304H_REQ_CH_THM0,				// 0x0F: TS
	KC61304H_REQ_CH_ISENS,				// 0x10: ISENS
	KC61304H_REQ_CH_VMCU,				// 0x11: VMCU
	KC61304H_REQ_CH_VDDA,				// 0x12: VDDA
	KC61304H_REQ_CH_VPACK = 0x14,		// 0x14: VPACK
	KC61304H_REQ_CH_VCHGRD, 			// 0x15: VCHGRD
}t_KC61304H_REQ_CH;

typedef enum {
	KC61304H_SW_CO_SEL_NORMAL = 0,
	KC61304H_SW_CO_SEL_0P5_0P25_1 = 1,
	KC61304H_SW_CO_SEL_0P5_0P25_2 = 2,
	KC61304H_SW_CO_SEL_0p5_PULL = 3,
}t_KC61304H_SW_CO_SEL;

typedef enum {
	KC61304H_SW_REQ_NONE = 0,
	KC61304H_SW_REQ_SINGLE = 1,
	KC61304H_SW_REQ_SCAN_ALL = 2,
	KC61304H_SW_REQ_CHK_ALL = 3,
}t_KC61304H_SW_REQ;

typedef union {
	uint16_t reg;
	struct {
		uint16_t req_ch:5;
		uint16_t rev1:1;
		uint16_t sw_co_sel:2;
		uint16_t rev2:6;
		uint16_t sw_req:2;
	};
}t_KC61304H_TRIG;

/**************************************************************
 * DFE Data Struct
 **************************************************************/

typedef struct {
	int16_t cell_volt[CELL_NUMBER];	// 1mV
	int16_t cell_max;				// 1mV
	int16_t cell_min;				// 1mV
	int32_t vbat;					// 1mV
	int32_t vpack;					// 1mV
	int32_t vchgrd;					// 1mV
	int16_t thm[2]; 				// 0.1degC
	int32_t isens;					// 1mA
	uint16_t int_flag[2];
	uint16_t status[2];
	uint16_t cb_status;
} t_KC61304H_CHIP;



#if 0
struct chip
{
    int16_t cell_volt[CELL_NUMBER];
    int32_t vbat;
    int16_t isens;
    int16_t external_temperature[1];
    uint16_t status0;
    uint16_t status1;
    uint16_t status2;
};
#endif
/*****************************************************************************
 * function prototype section
 * add function prototype here
 *****************************************************************************/
#if 0
DWORD version(void);
uint16_t id(void);
void errno_clr(void);
uint8_t errno_get(void);
#endif
uint8_t kc61304h_init(void);
uint8_t kc61304h_entry(t_KC61304H_CHIP *chip);
// Basic register read / write functions
uint8_t kc61304h_read_word(uint8_t addr, uint8_t index, uint16_t *buf);
uint8_t kc61304h_write_word(uint8_t addr, uint8_t index, uint16_t buf);
uint8_t crc8_calc(uint8_t *pdata, uint16_t n);
uint8_t R13_init(void);
uint8_t kc61304h_read_status(t_KC61304H_CHIP *chip);
uint8_t kc61304h_read_flag(t_KC61304H_CHIP *chip);
int32_t kc61304h_cell_volt_mv_cal(int16_t rawdata);
int32_t kc61304h_high_volt_mv_cal(int16_t rawdata);
int32_t kc61304h_low_volt_mv_cal(int16_t rawdata);
int32_t kc61304h_current_ma_cal(int32_t rawdata, int16_t r_ur);
int32_t kc61304h_thm_0degC1_cal(int16_t rawdata);
int16_t kc61304h_thm_intemp_cal(int16_t rawdata);
uint8_t kc61304h_vadc_trig_ready(void);
uint8_t kc61304h_vadc_trig_wait(void);
uint8_t kc61304h_vadc_trig_set(t_KC61304H_TRIG trig);
uint8_t kc61304h_vadc_trig_req(t_KC61304H_TRIG trig, uint8_t wait_comp);
uint8_t kc61304h_cb_set(uint16_t cb);
uint8_t kc61304h_cb_read(uint16_t *cb);
uint8_t kc61304h_swcb_enable(void);
uint8_t kc61304h_swcb_disable(void);
uint8_t kc61304h_mosfet_set(uint16_t bits);
uint8_t kc61304h_mosfet_clr(uint16_t bits);
uint8_t kc61304h_pdsg_timeout_set(uint16_t ticks);
uint8_t kc61304h_pdsg_config_set(uint16_t bits);
uint8_t kc61304h_pdsg_config_clr(uint16_t bits);
uint8_t kc61304h_vmcu_down(uint16_t bits);
uint8_t kc61304h_power_sleep(uint16_t bits);
uint8_t kc61304h_power_shutdown(void);
uint8_t kc61304h_load_check_disable(void);
uint8_t kc61304h_load_check_enable(void);
//extern uint8_t Bq76942_AllFet_On(void);
//extern uint8_t Bq76942_Chg_Pchg_Off(void);
//extern uint8_t Bq76942_Dsg_Pdsg_Off(void);
#if 0
uint8_t scan(uint8_t CH, int32_t *buf);
#endif
#endif

