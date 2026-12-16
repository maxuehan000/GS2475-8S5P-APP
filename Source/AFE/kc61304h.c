/*****************************************************************************
 * Copyright(c) QCG, 2025. All rights reserved.
 *
 * QCG [R13] Source Code Reference Design
 * File: R13.c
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
/*****************************************************************************
 *	Include Section
 *	add all #include here
 *****************************************************************************/

#include "kc61304h.h"
#include "stdio.h"
#include "lut_therm.h"
#include "Board.h"
//////#include "I2cSoftware.h"
#include "n32l40x.h"
#include "I2cSoftware.h"
#include "SystemDefs.h"


#if 0
#include "stm32f0xx_hal.h"
#include "i2cif.h"

/*****************************************************************************
 * Define section
 * add all #define here
 *****************************************************************************/
#define RETRY_TIMEOUT 1000

#define SUB_ABS(data1, data2) (data1 > data2) ? (data1 - data2) : (data2 - data1);

struct chip *p_dfe_device;
struct chip _chip;
static uint8_t errno = 0;
#endif
/******************************************************************************
 * Function prototype section
 * add prototypes for all functions called by this file,execept those
 * declared in header file
 *****************************************************************************/

/*****************************************************************************
 * global variables section
 * add declaration of global variables here
 * e.g.
 *	int8_t foo;
 ****************************************************************************/

/*****************************************************************************
 * local variables section
 * define local variables(will be refered only in this file) here,
 * static keyword should be used to limit scope of local variable to this file
 *****************************************************************************/

/*****************************************************************************
 * Description:
 *		one_latitude_table
 * Parameters:
 *	    number: number of the temperature data array
 *	    data: data buffer
 *	    value: x data in the array
 * Return:
 *		what does this function returned?
 *****************************************************************************/
static int32_t one_latitude_table(signed int number, one_latitude_data_t *data, int32_t value)
{
    int32_t j;
    int32_t res;

    for (j = 0; j < number; j++)
    {
        if (data[j].x == value)
        {
            res = data[j].y;
            return res;
        }
        if (data[j].x > value)
            break;
    }

    if (j == 0)
        res = data[j].y;
    else if (j == number)
        res = data[j - 1].y;
    else
    {
        res = ((value - data[j - 1].x) * (data[j].y - data[j - 1].y));

        if ((data[j].x - data[j - 1].x) != 0)
            res = res / (data[j].x - data[j - 1].x);
        res += data[j - 1].y;
    }

    return res;
}
#if 0
/*****************************************************************************
 * Description:
 *		vadc_cscan_raw
 *       vadc channel scan get raw data.
 * Parameters:
 *	    reg: the correspond reg
 *	    raw: the raw data buffer
 * Return:
 *		Error code
 *****************************************************************************/
static uint8_t vadc_cscan_raw(uint8_t reg, int16_t *raw)
{
    return kc61304h_read_word(KC61304H_I2C_ADDR, reg, (uint16_t *)raw);
}
#endif
/****************************************************************************
 *
 *			I N I T I A L 	M O D U L E
 *
 ****************************************************************************/

/*****************************************************************************
 * Description:
 *		Initial module for MCU using.
 * Parameters:
 *		N/A
 *
 * Return:
 *		Error code
 *****************************************************************************/
uint8_t kc61304h_init(void)
{
	//cal_others(OP_CH_ISENS,0xE23E);
	// 0. Before enter this function, should initial I2C bus first.
	// 1. Save data in dfe Device

	uint8_t ret = 0;
	uint16_t bufdata = 0;

#if DEBUG
	uint16_t buftmp = 0;
	printf("init\r\n");
	p_dfe_device = &_chip;
#endif

	// Read R13 ID
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_HWID1, &bufdata);
	if (ret) return ret;
	if (bufdata != KC61304H_HWID1)
	{
#if DEBUG
        printf("Unmatch REG 0x%X =0x%4.4X\r\n", KC61304H_OP_HWID1, bufdata);
        errno = STATUS_NOT_MATCH;
#endif
	    return KC_STATUS_NOT_MATCH;
	}

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_HWID2, &bufdata);
	if (ret) return ret;
	if (bufdata != KC61304H_HWID2)
	{
#if DEBUG
	    printf("Unmatch REG 0x%X =0x%4.4X\r\n", KC61304H_OP_HWID2, bufdata);
	    errno = STATUS_NOT_MATCH;
#endif
	    return KC_STATUS_NOT_MATCH;
	}

#if DEBUG
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_HWID1, &bufdata);
	if (ret) return ret;
	printf("REG 0x%X =0x%4.4X\r\n", KC61304H_OP_HWID1, bufdata);
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_HWID2, &bufdata);
	if (ret) return ret;
	printf("REG 0x%X =0x%4.4X\r\n", KC61304H_OP_HWID2, bufdata);

	for (buftmp = 0x54; buftmp <= 0x5F; buftmp++)
	{
	    ret = kc61304h_read_word(KC61304H_I2C_ADDR, buftmp, &bufdata);
		if (ret) return ret;
	    printf("REG 0x%X =0x%4.4X\r\n", buftmp, bufdata);
	}
#endif

	ret = R13_init();
	if (ret) return ret;

	// Clear Flag 0 once
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, &bufdata);
	if (ret) return ret;
	if (bufdata != 0)
	{
		ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, bufdata);
		if (ret) return ret;
	}

	// Clear Flag 1 once
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_IF1, &bufdata);
	if (ret) return ret;
	if (bufdata != 0)
	{
		ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF1, bufdata);
		if (ret) return ret;
	}

	// // Enable CHG_FET and DSG_FET
	// ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_SWFET, KC61304H_SW_CHG_CTRL_MSK | KC61304H_SW_DSG_CTRL_MSK);
	// if (ret) return ret;

	return ret;
}

/****************************************************************************
 *
 *			E N T R Y 	M O D U L E
 *
 ****************************************************************************/
#if 0
/*****************************************************************************
 * Description:
 *		errno_clr
 *       Clear the errno
 * Parameters:
 *       None
 * Return:
 *		None
 *****************************************************************************/
void errno_clr(void)
{
    errno = 0;
}

/*****************************************************************************
 * Description:
 *		errno_get
 *       Get the last error number of errno
 * Parameters:
 *       None
 * Return:
 *		The last error number
 *****************************************************************************/
uint8_t errno_get(void)
{
    return errno;
}
#endif
/****************************************************************************
 *
 *			R E G I S T E R		C O N T R O L		M O D U L E
 *
 ****************************************************************************/

/****************************************************************************
 * Description:
 *		I2C read command
 * Parameters:
 *		addr:		slave address
 *    cmd:		register
 *		buf: 		pointer to buffer to store read data
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t i2c_read_cmd(uint8_t addr, uint8_t cmd, uint16_t *buf)
{
	uint8_t ret = 0;
	uint8_t bdata_buf[6];
	uint8_t bdata_buf_read[4];
	uint8_t pec_cal[2];

//	ret = i2c_read_block(addr, cmd, 3, bdata_buf_read, 0);
	ret = I2C_ReadBuffer(I2C_AFE_INDEX, addr, cmd, bdata_buf_read, 3);
	if (ret)
	{
		return ret;
	}

	bdata_buf[0] = addr;
	bdata_buf[1] = cmd;
	bdata_buf[2] = addr | 1;
	bdata_buf[3] = bdata_buf_read[0];
	bdata_buf[4] = bdata_buf_read[1];

	pec_cal[0] = crc8_calc(bdata_buf, 5);

	if (pec_cal[0] != bdata_buf_read[2])
	{
		bdata_buf[3] ^= 0x80;
		pec_cal[1] = crc8_calc(bdata_buf, 5);
		bdata_buf[3] ^= 0x80;
		if (pec_cal[1] != bdata_buf_read[2])
		{
#if Detail
			printf("Bdata0,0x%2.2X\r\n", addr);
			printf("Bdata1,0x%2.2X\r\n", cmd);
			printf("Bdata2_REG,0x%2.2X\r\n", addr | 1);
			printf("Bdata3_DATA0,0x%2.2X\r\n", bdata_buf_read[0]);
			printf("Bdata4_DATA1,0x%2.2X\r\n", bdata_buf_read[1]);
			printf("Bdata5_CRC,0x%2.2X\r\n", bdata_buf_read[2]);
			errno = STATUS_PECERR;
#endif
			return KC_STATUS_PECERR;
		}
	}

	if (buf != NULL)
	{
		buf[0] = bdata_buf_read[0] << 8;
		buf[0] |= bdata_buf_read[1];
	}

	return KC_STATUS_OK;
}

/****************************************************************************
 * Description:
 *		I2C write command
 * Parameters:
 *		addr:		slave address
 *    index:	register
 *		buf: 		pointer to buffer to store write data
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t i2c_write_cmd(uint8_t addr, uint8_t cmd, uint16_t buf)
{
    uint8_t ret = 0;
    uint8_t bdata_buf[8];
    uint8_t bdata_crc[5];

    bdata_buf[0] = (uint8_t)(buf >> 8);
    bdata_buf[1] = (uint8_t)buf;

    bdata_crc[0] = addr;
    bdata_crc[1] = cmd;
    bdata_crc[2] = bdata_buf[0];
    bdata_crc[3] = bdata_buf[1];

    bdata_buf[2] = crc8_calc(bdata_crc, 4);

//	ret = i2c_write_block(addr, cmd, 3, bdata_buf, 0);
    ret = I2C_WriteBuffer(I2C_AFE_INDEX, addr, cmd, bdata_buf, 3);
//	if (ret)
//		errno = ret;

    return ret;
}

/****************************************************************************
 * Description:
 *		read R13 operation register
 * Parameters:
 *    addr:		R13 slave address
 *    index:	R13 operation register index
 *		buf: 		pointer to buffer to store read data
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_read_word(uint8_t addr, uint8_t index, uint16_t *buf)
{
	uint8_t ret;

	ret = i2c_read_cmd(addr, index, buf);

	return ret;
}

/****************************************************************************
 * Description:
 *		write R13 operation register
 * Parameters:
 *    addr:		R13 slave address
 *    index:	R13 operation register index
 *		buf: 		the data we write to register
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_write_word(uint8_t addr, uint8_t index, uint16_t buf)
{
	uint8_t ret;

	ret = i2c_write_cmd(addr, index, buf);

	return ret;
}

/****************************************************************************
 * Description:
 *		set KC61304H operation register bits
 * Parameters:
 *      index:	KC61304H operation register index
 *		bits: 		the bits we set to register
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_set_reg_bits(uint8_t addr, uint8_t index, uint16_t bits)
{
	uint8_t ret;
	uint16_t buf;

	ret = kc61304h_read_word(addr, index, &buf);
	if (ret != KC_STATUS_OK) return ret;
	buf |= bits;
	ret = kc61304h_write_word(addr, index, buf);

	return ret;
}

/****************************************************************************
 * Description:
 *		clear KC61304H operation register bits
 * Parameters:
 *    index:	KC61304H operation register index
 *		bits: 		the bits we clear to register
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_clear_reg_bits(uint8_t addr, uint8_t index, uint16_t bits)
{
	uint8_t ret;
	uint16_t buf;
	ret = kc61304h_read_word(addr, index, &buf);
	if (ret != KC_STATUS_OK) return ret;
	buf &= ~bits;
	ret = kc61304h_write_word(addr, index, buf);

	return ret;
}

void kc61304h_delay_ms(uint32_t tick)
{
	uint32_t i, j;

	while(tick--)
	{
		for(i = 0; i < 100; i++)		// 64M
		{
			for(j = 0; j < 160; j++)
			{
				;
			}
		}
	}
}

/*****************************************************************************
 * Description:
 *		crc8_calc
 * Parameters:
 *		*pdata: point to data buffer which need to calculate
 *		n:      data number
 * Return:
 *      calculate data
 *****************************************************************************/
uint8_t crc8_calc(uint8_t *pdata, uint16_t n)
{
    uint8_t crc = 0;
    uint8_t crcdata;
    uint16_t i, j;

    for (i = 0; i < n; i++)
    {
        crcdata = pdata[i];
        for (j = 0x80; j != 0; j >>= 1)
        {
            if ((crc & 0x80) != 0)
            {
                crc <<= 1;
                crc ^= 0x07;
            }
            else
                crc <<= 1;

            if ((crcdata & j) != 0)
                crc ^= 0x07;
        }
    }

    return crc;
}
#if 0
uint8_t calc_crc_read(uint8_t slave_addr, uint8_t reg_addr, uint16_t data)
{
    uint8_t pdata[5];

    pdata[0] = slave_addr;
    pdata[1] = reg_addr;
    pdata[2] = (uint8_t)(slave_addr | 0x01);
    pdata[3] = data >> 8;
    pdata[4] = (uint8_t)data;

    return crc8_calc(pdata, 5);
}

uint8_t calc_crc_write(uint8_t slave_addr, uint8_t reg_addr, uint16_t data)
{
    uint8_t pdata[5];

    pdata[0] = slave_addr;
    pdata[1] = reg_addr;
    pdata[2] = data >> 8;
    pdata[3] = (uint8_t)data;

    return crc8_calc(pdata, 4);
}

/*****************************************************************************
 * Description:
 *		crc4_calc
 * Parameters:
 *		*pdata: point to data buffer which need to calculate
 *		n:      data number
 * Return:
 *      calculate data
 *****************************************************************************/
uint8_t crc4_calc(uint8_t *pdata, int len)
{
    uint8_t crc = 0;
    uint8_t crcdata;
    uint8_t poly = 0x03; // poly
    int n, j;            // the length of the data

    for (n = 0; n < len; n++)
    {
        crcdata = pdata[n];

        for (j = 0x8; j > 0; j >>= 1)
        {
            if ((crc & 0x8) != 0)
            {
                crc <<= 1;
                crc ^= poly;
            }
            else
                crc <<= 1;

            if ((crcdata & j) != 0)
                crc ^= poly;
        }

        crc = (uint8_t)(crc & 0xf);
    }

    return crc;
}
#endif
uint8_t R13_init(void)
{
	uint8_t ret;

	// 0. 0xBA:SWFET
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_SWFET, 0); // 这里切断MOS
	if (ret) return ret;
	// 1. 0xC0:OVCFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_OVCFG, KC61304H_REG_OVCFG_DATA);
	if (ret) return ret;
	// 2. 0xC1:UVCFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_UVCFG, KC61304H_REG_UVCFG_DATA);
	if (ret) return ret;
	// 3. 0xC2:OCD1CFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_OCD1CFG, KC61304H_REG_OCD1CFG_DATA);
	if (ret) return ret;
	// 4. 0xC3:OCC1CFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_OCC1CFG, KC61304H_REG_OCC1CFG_DATA);
	if (ret) return ret;
	// 5. 0xC4:OTCFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_OTCFG, KC61304H_REG_OTCFG_DATA);
	if (ret) return ret;
	// 6. 0xC5:UTCFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_UTCFG, KC61304H_REG_UTCFG_DATA);
	if (ret) return ret;
	// 7. 0xC6:SCDCFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_SCDCFG, KC61304H_REG_SCDCFG_DATA);
	if (ret) return ret;
	// 8. 0xC7:OCD2CFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_OCD2CFG, KC61304H_REG_OCD2CFG_DATA);
	if (ret) return ret;
	// 9. 0xC8:MISCFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_MISCFG, KC61304H_REG_MISCFG_DATA);
	if (ret) return ret;
	// 10. 0xC9:CBCFG
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_CBCFG, KC61304H_REG_CBCFG_DATA);
	if (ret) return ret;
	// 11. 0xCA:WKUPCFG
//	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_WKUPCFG, KC61304H_REG_WKUPCFG_DATA);
//	if (ret) return ret;
	// 12. 0xD4:IE0
//	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IE0, KC61304H_REG_IE0_DATA);
//	if (ret) return ret;
	// 13. 0xD5:IE1
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IE1, KC61304H_REG_IE1_DATA);
	if (ret) return ret;

	// 14. 0x76:AUTO_SCAN_EN
#if defined(KC61304H_REQ_QUICK_SCAN)
	t_KC61304H_TRIG trig = {0};
	trig.sw_req = KC61304H_SW_REQ_SCAN_ALL;
	ret = kc61304h_vadc_trig_ready();
	if (ret) return ret;
	ret = kc61304h_vadc_trig_set(trig);
	if (ret) return ret;
#endif
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_AUTO_SCAN_EN, KC61304H_AUTO_SCAN_EN_MSK);
	if (ret) return ret;

	// 15. 0xB7:PDSGCFG
//	ret = kc61304h_pdsg_config_set(KC61304H_DSGOFF_IN_PDSG_MSK);
//	if (ret) return ret;
	// 16. 0xB8:PDSG_TIME
//	ret = kc61304h_pdsg_timeout_set(4000/KC61304H_PDSG_TIME_TICK);
//	if (ret) return ret;

	// 17. 0xBA:SWFET Remove to kc61304h_int at after clear flags
//	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_SWFET, KC61304H_SW_CHG_CTRL_MSK | KC61304H_SW_DSG_CTRL_MSK);
//	if (ret) return ret;

#ifdef AFE_NEW_IC
	// 18. 0XF2
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_SUPER_COTROL, KC61304H_SUPER_CTRL_DEFAULT);
	if (ret) return ret;
#endif

	return ret;
}
#if 0
uint32_t kc61304h_S24toS32(uint32_t input)
{
	if((input & 0x800000) == 0x800000)	// If the highest bit is 1, it is a negative number
	{
		input |= 0xFF000000;
	}
	return input;
}
#endif
/*****************************************************************************
 * Description:
 *		Entry module for MCU using.
 * Parameters:
 *		N/A
 *
 * Return:
 *		Error code
 *****************************************************************************/
uint8_t kc61304h_entry(t_KC61304H_CHIP *chip)
{
	// 0. Update the status
	// 1. Update All cell voltage.0x90~0x9C(CELL01~CELL13)
	// 2. Update VBAT voltage.0x9D
	// 3. Update ISENS.0x9E
	// 4. Update TS0.0x9F
	uint8_t itmp = 0;
	uint8_t ret = 0;
	uint8_t ch_reg = 0;
	uint16_t bufdata = 0;

    // 0. Status update
	ret = kc61304h_read_status(chip);
	if (ret) return ret;
	ret = kc61304h_read_flag(chip);
	if (ret) return ret;
	// Here is whole sample code to access all cell voltage according to AN-2
	// 1. Read all cell voltage
	for (itmp = 0; itmp < CELL_NUM; itmp++)
	{
		if(itmp == CELL_NUM - 1)
		{
			ch_reg = KC61304H_OP_CH_CELL13;
		}
		else if(itmp == CELL_NUM - 2)
		{
			ch_reg = KC61304H_OP_CH_CELL12;
		}
		else
		{
			ch_reg = KC61304H_OP_CH_CELL01 + itmp;
		}

		ret = kc61304h_read_word(KC61304H_I2C_ADDR, ch_reg, &bufdata);
		if (ret) return ret;
		chip->cell_volt[itmp] = kc61304h_cell_volt_mv_cal((int16_t)bufdata);
#if DEBUG
		printf("Cell%d = %d mV\r\n", itmp + 1, tmp[0]);
#endif
	}

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_CELL_MAX, &bufdata);
	if (ret) return ret;
	chip->cell_max = kc61304h_cell_volt_mv_cal((int16_t)bufdata);

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_CELL_MIN, &bufdata);
	if (ret) return ret;
	chip->cell_min = kc61304h_cell_volt_mv_cal((int16_t)bufdata);

	// 2. Update VBAT voltage.0x9D
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_VBAT, &bufdata);
	if (ret) return ret;
	chip->vbat = kc61304h_high_volt_mv_cal((int16_t)bufdata);
#if DEBUG
	ret |= kc61304h_read_word(KC61304H_I2C_ADDR, OP_CH_VBAT, &bufdata);
	printf("REG 0x%X =0x%4.4X\r\n", OP_CH_VBAT, bufdata);

	ret |= scan(OP_CH_VBAT, tmp);
	p_dfe_device->vbat = (tmp[0] & 0xFFFF);
#endif

	// 3. Update ISENS.0x9E
	int16_t current;
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_ISENS, (uint16_t *)&current);
	if (ret) return ret;
	chip->isens = kc61304h_current_ma_cal(current, RSENSE);
#if DEBUG
	ret |= read_word(KC61304H_I2C_ADDR, OP_CH_ISENS, &bufdata);
	printf("REG 0x%X =0x%4.4X\r\n", OP_CH_ISENS, bufdata);

	ret |= scan(OP_CH_ISENS, tmp);
	p_dfe_device->isens = (tmp[0] & 0xFFFF);
#endif

	// 4. Update TS0.0x9F
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_TS0, &bufdata);
	if (ret) return ret;
	chip->thm[0] = kc61304h_thm_0degC1_cal((int16_t)bufdata);
#if DEBUG
    ret |= read_word(KC61304H_I2C_ADDR, OP_CH_TS0, &bufdata);
    printf("REG 0x%X =0x%4.4X\r\n", OP_CH_TS0, bufdata);

    ret |= scan(OP_CH_TS0, tmp);
    p_dfe_device->external_temperature[0] = (tmp[0] & 0xFFFF);
#endif

	// 5. Trig Requst
	t_KC61304H_TRIG trig = {0};

	trig.sw_req = KC61304H_SW_REQ_SINGLE;
//	trig.sw_co_sel = KC61304H_SW_CO_SEL_NORMAL;
	trig.req_ch = KC61304H_REQ_CH_VPACK;
//	SET_TEST_PIN_ON();
	ret = kc61304h_vadc_trig_req(trig, 1);
//	SET_TEST_PIN_OFF();
	if (ret) return ret;
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_COMMON_ADC1, &bufdata);
	if (ret) return ret;
	chip->vpack = kc61304h_high_volt_mv_cal((int16_t)bufdata);

	trig.req_ch = KC61304H_REQ_CH_VCHGRD;
//	SET_TEST_PIN_ON();
	ret = kc61304h_vadc_trig_req(trig, 1);
//	SET_TEST_PIN_OFF();
	if (ret) return ret;
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_COMMON_ADC1, &bufdata);
	if (ret) return ret;
	chip->vchgrd = kc61304h_high_volt_mv_cal((int16_t)bufdata);

	trig.req_ch = KC61304H_REQ_CH_VTS;
//	SET_TEST_PIN_ON();
	ret = kc61304h_vadc_trig_req(trig, 1);
//	SET_TEST_PIN_OFF();
	if (ret) return ret;
	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_COMMON_ADC1, &bufdata);
	if (ret) return ret;
	chip->thm[1] = kc61304h_thm_intemp_cal((int16_t)bufdata);

	// 6. cell balance
	ret = kc61304h_cb_read(&chip->cb_status);
	if (ret) return ret;

#if DEBUG
    ret |= read_status(&p_dfe_device->status0, &p_dfe_device->status1, &p_dfe_device->status2);
	// This is used to print all data defined in data structure.
	printf("Cell Numbers = %d \r\n", CELL_NUMBER);

	// Print VBAT
	printf("VBAT = %d mV\r\n", p_dfe_device->vbat);

	// Print ISENS
	printf("ISENS = %d mA\r\n", p_dfe_device->isens);

	// Print tmp
	printf("Temperature0 = %d 0.1C\r\n", p_dfe_device->external_temperature[0]);

	// Print status
	printf("FLAG Flag0 = 0x%4.4X\r\n", p_dfe_device->status0);
	printf("FLAG Flag1 = 0x%4.4X\r\n", p_dfe_device->status1);
	printf("Event STR0 = 0x%4.4X\r\n", p_dfe_device->status2);
#endif

	return ret;
}

/****************************************************************************
 * Description:
 *		read R13 Status
 * Parameters:
 *      chip:  KC61304H chip handle
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_read_status(t_KC61304H_CHIP *chip)
{
	uint8_t ret = 0;
	uint16_t bufdata = 0;

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_STATUS, &bufdata);
	if (ret) return ret;
	chip->status[0] = bufdata;

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_SWFET, &bufdata);
	if (ret) return ret;
	chip->status[1] = bufdata;

	return ret;
}

/****************************************************************************
 * Description:
 *		read S17H Flags
 * Parameters:
 *      chip:  KC61304H chip handle
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_read_flag(t_KC61304H_CHIP *chip)
{
	uint8_t ret = 0;
	uint16_t bufdata = 0;

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, &bufdata);
	if (ret) return ret;
	chip->int_flag[0] = bufdata;

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_IF1, &bufdata);
	if (ret) return ret;
	chip->int_flag[1] = bufdata;

	return ret;
}

/****************************************************************************
 * Description:
 *		cell_volt_mv_cal
 *      Calculate the cell voltage.
 * Parameters:
 *      rawdata: The ADC raw data.
 * Return:
 *		the cell voltage  0.15625mV/LSB
 ****************************************************************************/
int32_t kc61304h_cell_volt_mv_cal(int16_t rawdata)
{
	return (int32_t)rawdata * KC61304H_CELL_VOLT_LSB_MV / KC61304H_CELL_VOLT_FACTOR;
}

/****************************************************************************
 * Description:
 *      Calculate the high voltage channel voltage (VCC, VPACK, VCHGRD).
 * Parameters:
 *      rawdata:    The ADC raw data.
 * Return:
 *		the voltage 1mV/LSB
 ****************************************************************************/
int32_t kc61304h_high_volt_mv_cal(int16_t rawdata)
{
	return (int32_t)rawdata * KC61304H_HIGH_VOLT_LSB_MV / KC61304H_HIGH_VOLT_FACTOR;
}

/****************************************************************************
 * Description:
 *      Calculate the high voltage channel voltage (VDMCU/VDDA).
 * Parameters:
 *      rawdata:    The ADC raw data.
 * Return:
 *		the voltage 1mV/LSB
 ****************************************************************************/
int32_t kc61304h_low_volt_mv_cal(int16_t rawdata)
{
	return (int32_t)rawdata * KC61304H_LOW_VOLT_LSB_MV / KC61304H_LOW_VOLT_FACTOR;
}


/****************************************************************************
 * Description:
 *		thm_volt_mv_cal
 *      Calculate the external THM / GP1 voltage.
 * Parameters:
 *      rawdata: The ADC raw data.
 * Return:
 *		the voltage 0.3125mV/4/LSB
 ****************************************************************************/
int32_t kc61304h_thm_volt_mv_cal(int16_t rawdata)
{
	return (int32_t)rawdata * KC61304H_THM_VOLT_LSB_MV / KC61304H_THM_VOLT_FACTOR;
}

/****************************************************************************
 * Description:
 *		current_ma_cal
 *      Calculate the current.
 * Parameters:
 *      rawdata:    The ADC raw data.
 *      r_ur:       The Rsense 1uR/LSB.
 * Return:
 *		the current   mA/LSB
 ****************************************************************************/
int32_t kc61304h_current_ma_cal(int32_t rawdata, int16_t r_ur)
{
	return (int32_t)rawdata * KC61304H_ISENS_VOLT_LSB_NV / KC61304H_ISENS_VOLT_FACTOR / r_ur;
}

/****************************************************************************
 * Description:
 *		ithm_0degC1_cal
 *      Calculate the internal THM temperature.
 * Parameters:
 *      rawdata: The ADC raw data.
 * Return:
 *		the internal THM temperature 0.1degC/LSB
 ****************************************************************************/
int32_t kc61304h_thm_0degC1_cal(int16_t rawdata)
{
	uint32_t res;

	if (rawdata < 0)
	{
		res = 0;
	}
	else
	{
		res = rawdata;
	}
#if KC61304H_THM_DIV_RES_OHM > (65535 * 2)
	#error The following 32bit calculation may overflow.
#endif
	#define KC61304H_THM_REF_RAW	(KC61304H_THM_REF_VOLT_MV * KC61304H_THM_VOLT_FACTOR / KC61304H_THM_VOLT_LSB_MV)
	// calculate thm resistance 1ohm / lsb
	res = (uint32_t)KC61304H_THM_DIV_RES_OHM * res / (KC61304H_THM_REF_RAW - res);
    
    //afe温度采样多串了一个100R的电阻，要减去
    if(res > 100)
    {
        res = res - 100;
    }
	// lookup table
	return one_latitude_table(TEMPERATURE_DATA_NUM, temp_data_table, res);
}

/****************************************************************************
 * Description:
 *      Calculate the Internal THM channel.
 * Parameters:
 *      rawdata:    The ADC raw data.
 * Return:
 *		the internal THM temperature 0.1degC/LSB
 ****************************************************************************/
int16_t kc61304h_thm_intemp_cal(int16_t rawdata)
{
	uint32_t res;

	if (rawdata < 0)
	{
		res = 0;
	}
	else
	{
		res = rawdata;
	}

	res *= KC61304H_THM_VOLT_LSB_MV;
	res -= (KC61304H_THM_ITMP_REF_MV * KC61304H_THM_VOLT_FACTOR);
	res *= KC61304H_THM_ITMP_FACTOR;
	res /= (KC61304H_THM_ITMP_LSB_MV * KC61304H_THM_VOLT_FACTOR);
	res += KC61304H_THM_ITMP_REF_0C1;

	return res;
}

uint8_t kc61304h_vadc_trig_ready(void)
{
	uint8_t ret;
	uint16_t buf;

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_ADC1_REQ, &buf);
	if (ret) return ret;
	if (buf & KC61304H_SW_ADC1_REQ_MSK)
	{
		ret = KC_STATUS_ERROR;
	}

	return ret;
}

uint8_t kc61304h_vadc_trig_wait(void)
{
	uint8_t ret;

	ret = kc61304h_vadc_trig_ready();
	if(ret != KC_STATUS_OK)
	{
		uint8_t cnt = 250;
		for(;;)
		{
			kc61304h_delay_ms(1);
			ret = kc61304h_vadc_trig_ready();
			if (ret == KC_STATUS_OK)
			{
				break;
			}
			if (cnt-- == 0)
			{
				return KC_STATUS_TIMEOUT;
			}
		}
	}

	return ret;
}

uint8_t kc61304h_vadc_trig_set(t_KC61304H_TRIG trig)
{
	uint8_t ret;

	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_ADC1_REQ, trig.reg);

	return ret;
}

/****************************************************************************
 * Description:
 *		Start VADC trigger request
 * Parameters:
 *      trig:           trigger parameter
 *      wait_comp:      whether waiting trigger complete
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_vadc_trig_req(t_KC61304H_TRIG trig, uint8_t wait_comp)
{
	uint8_t ret;

	// waiting previous trigger req
	ret = kc61304h_vadc_trig_wait();
	if (ret) return ret;
	// write trig
	ret = kc61304h_vadc_trig_set(trig);
	if (ret) return ret;
	// check trig flag to wait complete
	if (wait_comp)
	{
		ret = kc61304h_vadc_trig_wait();
		if (ret) return ret;
	}

	return KC_STATUS_OK;
}

/****************************************************************************
 * Description:
 *		Set KC61304H cell balance chanel
 * Parameters:
 *		cb: 		cell balance configuration
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_cb_set(uint16_t cb)
{
	uint8_t ret;
	uint16_t buf;

	buf = cb & KC61304H_SW_CB_MSK;
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_SWCB, buf);

	return ret;
}

/****************************************************************************
 * Description:
 *		read KC61304H cell balance chanel
 * Parameters:
 *		cb: 		cell balance configuration
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_cb_read(uint16_t *cb)
{
	uint8_t ret;
	uint16_t buf;

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CB_STATUS, &buf);
	if (ret) return ret;

	*cb = buf & KC61304H_FINAL_CB_MSK;

	return KC_STATUS_OK;
}

/****************************************************************************
 * Description:
 *		Set KC61304H sw cell balance enable
 * Parameters:
 *      handle:         KC61304H driver handle
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_swcb_enable(void)
{
	uint8_t ret;

	ret = kc61304h_set_reg_bits(KC61304H_I2C_ADDR, KC61304H_OP_SWCBEN, KC61304H_SW_CB_EN_MSK);

	return ret;
}

/****************************************************************************
 * Description:
 *		Set KC61304H sw cell balance disable
 * Parameters:
 *      handle:         KC61304H driver handle
 * Return:
 *		Error code
 ****************************************************************************/
uint8_t kc61304h_swcb_disable(void)
{
	uint8_t ret;

	ret = kc61304h_clear_reg_bits(KC61304H_I2C_ADDR, KC61304H_OP_SWCBEN, KC61304H_SW_CB_EN_MSK);

	return ret;
}

uint8_t kc61304h_mosfet_set(uint16_t bits)
{
	uint8_t ret;

	bits &= (KC61304H_SW_CHG_CTRL_MSK | KC61304H_SW_DSG_CTRL_MSK);
	ret = kc61304h_set_reg_bits(KC61304H_I2C_ADDR, KC61304H_OP_SWFET, bits);

	return ret;
}

uint8_t kc61304h_mosfet_clr(uint16_t bits)
{
	uint8_t ret;

	bits &= (KC61304H_SW_CHG_CTRL_MSK | KC61304H_SW_DSG_CTRL_MSK);
	ret = kc61304h_clear_reg_bits(KC61304H_I2C_ADDR, KC61304H_OP_SWFET, bits);

	return ret;
}

uint8_t kc61304h_pdsg_timeout_set(uint16_t ticks)
{
	uint8_t ret;
	uint16_t bufdata;

	// ticks is N*16ms
	bufdata = (ticks << KC61304H_PDSG_TIME_POS) & KC61304H_PDSG_TIME_MSK;
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_PDSG_TIME, bufdata);

	return ret;
}

uint8_t kc61304h_pdsg_config_set(uint16_t bits)
{
	uint8_t ret;

	ret = kc61304h_set_reg_bits(KC61304H_I2C_ADDR, KC61304H_OP_PDSGCFG, bits);

	return ret;
}

uint8_t kc61304h_pdsg_config_clr(uint16_t bits)
{
	uint8_t ret;

	ret = kc61304h_clear_reg_bits(KC61304H_I2C_ADDR, KC61304H_OP_PDSGCFG, bits);

	return ret;
}

uint8_t kc61304h_vmcu_down(uint16_t bits)
{
	uint8_t ret;

	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_VMCU_DOWN, bits);

	return ret;
}

uint8_t kc61304h_power_sleep(uint16_t bits)
{
	uint8_t ret;

	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_SLPWKUP_CMD, bits);

	return ret;
}

uint8_t kc61304h_power_shutdown(void)
{
	uint8_t ret;

	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_STDN_CMD, KC61304H_SW_SHUTDOWN_PATTERN);

	return ret;
}

uint8_t kc61304h_load_check_disable(void)
{
	uint8_t ret;
	uint16_t buf;

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_WKUPCFG, &buf);
	if (ret) return ret;
	buf &= ~(KC61304H_CFG_SW_LOAD_CHK_MSK | KC61304H_CFG_LDON_WKUP_EN_MSK);
	buf |= KC61304H_CFG_CHGRIN_WKUP_EN_MSK;
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_WKUPCFG, buf);

	return ret;
}

uint8_t kc61304h_load_check_enable(void)
{
	uint8_t ret;
	uint16_t buf;

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_WKUPCFG, &buf);
	if (ret) return ret;
	buf &= ~(KC61304H_CFG_SW_CHGR_CHK_MSK | KC61304H_CFG_CHGRIN_WKUP_EN_MSK);
	buf |= KC61304H_CFG_SW_LOAD_CHK_MSK;
	ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_WKUPCFG, buf);

	return ret;
}

#if 0
/*****************************************************************************
 * Description:
 *		cal_others
 *       calculate the sample result except external thm
 * Parameters:
 *	    CH: The channels refer to CH_*
 *	    raw: the raw data
 * Return:
 *		The calculated result.
 *****************************************************************************/
int32_t cal_others(uint8_t CH, int16_t raw)
{
    int32_t res;

    if (CH <= OP_CH_CELL13)
        res = cell_volt_mv_cal(raw);
    else if (CH == OP_CH_VBAT)
        res = vbat_volt_mv_cal(raw);
    else if (CH == OP_CH_ISENS)
        res = current_ma_cal(raw, RSENSE);
    else
        res = thm_0degC1_cal(raw);

    return res;
}

uint8_t scan(uint8_t CH, int32_t *buf)
{
    uint8_t ret = 0;
    int16_t tmp;
    ret |= vadc_cscan_raw(CH, &tmp);
    *buf = cal_others(CH, tmp);
    return !!ret;
}
#endif

