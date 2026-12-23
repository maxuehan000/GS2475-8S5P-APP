
#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
/////#include "I2cSoftware.h"
#include "AfeFunctional.h"
#include "I2cSoftware.h"
#if(MUL_BAG_ENABLE == 1)
#include "multican.h"
#endif
#include "Calib.h"
typedef enum
{
//	AFE_TRIG_INDEX_VTS,
	AFE_TRIG_INDEX_VPACK,
//	AFE_TRIG_INDEX_VCGRD,
	AFE_TRIG_INDEX_NUM
} _AFE_TRIG_INDEX_T;

volatile uint8_t scanIndex;


t_KC61304H_CHIP qcgChip = {0};

t_KC61304H_REQ_CH AfeTriggerChannel[AFE_TRIG_INDEX_NUM] =
{
//	KC61304H_REQ_CH_VTS,
	KC61304H_REQ_CH_VPACK,
//	KC61304H_REQ_CH_VCHGRD,
};

uint8_t i2c_read_block(uint8_t addr, uint8_t cmd, uint8_t len, uint8_t *buf)
{
	return I2C_ReadBuffer(I2C_AFE_INDEX, addr, cmd, buf, len);
}

uint8_t i2c_write_block(uint8_t addr, uint8_t cmd, uint8_t len, uint8_t *buf)
{
	return I2C_WriteBuffer(I2C_AFE_INDEX, addr, cmd, buf, len);
}

void AfeDelayMs(unsigned int ms)
{
	Delay1ms(ms);
}

void AfeInit(void)
{
	uint8_t result = 0;
	uint8_t count = 0;

	scanIndex = 0;
	BatStatus.Bit.AfeFail = 0;

	do{
		result = kc61304h_init();
		if(result == 0)
		{
			break;
		}
	}while(count < 5);

	if(result != 0)
	{
		BatStatus.Bit.AfeFail = 1;
	}
}

uint8_t AfeSetMosfet(uint8_t status)
{
	uint8_t ret;

	switch(status)
	{
		case OFF_DSG_CHG:
			// clear mosfet  关双管
			ret = kc61304h_mosfet_clr(KC61304H_SW_CHG_CTRL_MSK | KC61304H_SW_DSG_CTRL_MSK);
			if (ret) return ret;
			break;
		case ON_DSG:  // 开放电
//			ret = kc61304h_mosfet_clr(KC61304H_SW_CHG_CTRL_MSK);
//			if (ret) return ret;
			ret = kc61304h_mosfet_set(KC61304H_SW_DSG_CTRL_MSK);
			if (ret) return ret;
			break;
		case ON_CHG:   // 开充电
//			ret = kc61304h_mosfet_clr(KC61304H_SW_DSG_CTRL_MSK);
//			if (ret) return ret;
			ret = kc61304h_mosfet_set(KC61304H_SW_CHG_CTRL_MSK);
			if (ret) return ret;
			break;
		case ON_DSG_CHG: // 开双管
			ret = kc61304h_mosfet_set(KC61304H_SW_CHG_CTRL_MSK | KC61304H_SW_DSG_CTRL_MSK);
			if (ret) return ret;
			break;
		case OFF_LOAD_CHECK:
//			SET_COM_VIO_OFF();
//			SET_5V_EN_OFF();
			ret = kc61304h_load_check_disable();
			if (ret) return ret;
			break;
		case ON_LOAD_CHECK:
//			SET_COM_VIO_ON();
//			SET_5V_EN_ON();
			ret = kc61304h_load_check_enable();
			if (ret) return ret;
			break;
		case OFF_CHG: // close chg
            ret = kc61304h_mosfet_clr(KC61304H_SW_CHG_CTRL_MSK);
			if (ret) return ret;
			break;
        case OFF_DSG: // close dsg
            ret = kc61304h_mosfet_clr(KC61304H_SW_DSG_CTRL_MSK);
			if (ret) return ret;
			break;
	}

	return KC_STATUS_OK;
}

uint8_t AfeSetPowerMode(uint8_t mode)
{
	uint8_t ret;

	switch(mode)
	{
		case 0:
			ret = kc61304h_power_sleep(KC61304H_SW_WAKEUP_PATTERN);
			if (ret) return ret;
			break;
		case 1:
			ret = kc61304h_power_sleep(KC61304H_SW_SLEEP_NORMAL_1S);
			if (ret) return ret;
			break;
		case 2:
			ret = kc61304h_power_shutdown();
			if (ret) return ret;
			break;
		default:
			break;
	}

	return KC_STATUS_OK;
}

uint8_t AfeSetPdsgTimeout(uint16_t ms)
{
	uint8_t ret;
	uint16_t ticks;

	// 255*16ms = 4080ms
	ticks = ms / KC61304H_PDSG_TIME_TICK;
	if(ticks > (KC61304H_PDSG_TIME_MSK >> KC61304H_PDSG_TIME_POS))
	{
		ticks = (KC61304H_PDSG_TIME_MSK >> KC61304H_PDSG_TIME_POS);
	}
	ret = kc61304h_pdsg_timeout_set(ticks);

	return ret;
}

uint8_t AfeClearFlags(void)
{
	uint8_t ret;
	uint16_t status;
	static uint16_t flagLast[3] = {0};
	static uint16_t flagCount[9] = {0};
	t_KC61304H_CHIP *chip = &qcgChip;

	#define FLAGS_CHECK_TICK		70
	#define FLAGS_CLEAR_DELAY		((uint16_t)(5000-1)/FLAGS_CHECK_TICK+1)

	status = chip->int_flag[0] & 0xFC00;	// 0xD0
	if(status != flagLast[0])
	{
		flagLast[0] = status;
		flagCount[0] = 0;
	}
	if(status != 0)
	{
		flagCount[0] += 1;
		if(flagCount[0] >= FLAGS_CLEAR_DELAY)
		{
			ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, status);
			if (ret) return ret;
			flagCount[0] = 0;
		}
	}
	else
	{
		flagCount[0] = 0;
	}

	status = chip->int_flag[1] & (~(KC61304H_IF1_AUTO_CHKALL_DONE_MSK | KC61304H_IF1_SW_SINGLE_DONE_MSK));	// 0xD1
	if(status != flagLast[1])
	{
		flagLast[1] = status;
		flagCount[1] = 0;
	}
	if(status != 0)
	{
		flagCount[1] += 1;
		if(flagCount[1] >= FLAGS_CLEAR_DELAY)
		{
			ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF1, status);
			if (ret) return ret;
			flagCount[1] = 0;
		}
	}
	else
	{
		flagCount[1] = 0;
	}

	status = chip->int_flag[0] & (KC61304H_IF0_OCC1_MSK | \
		KC61304H_IF0_SCD_MSK | KC61304H_IF0_OCD2_MSK | KC61304H_IF0_OCD1_MSK);
	if(status != flagLast[2])
	{
		flagLast[2] = status;
		flagCount[2] = 0;
	}
	if(status != 0)
	{
		flagCount[2] += 1;
		if(flagCount[2] >= ((uint16_t)(KC61304H_CURR_REC_DELAY-1)/FLAGS_CHECK_TICK+1))
		{
			ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, status);
			if (ret) return ret;
			flagCount[2] = 0;	// Must to be done during continuous short-circuiting
		}
	}
	else
	{
		flagCount[2] = 0;
	}

	if(chip->int_flag[0] & KC61304H_IF0_TS0_UTD_MSK)
	{
		if(chip->thm[0] > KC61304H_UTD_REC_TH)
		{
			flagCount[3] += 1;
			if(flagCount[3] >= ((uint16_t)(KC61304H_UTD_REC_DELAY-1)/FLAGS_CHECK_TICK+1))
			{
				ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, KC61304H_IF0_TS0_UTD_MSK);
				if (ret) return ret;
				flagCount[3] = 0;
			}
		}
		else
		{
			flagCount[3] = 0;
		}
	}
	else
	{
		flagCount[3] = 0;
	}

	if(chip->int_flag[0] & KC61304H_IF0_TS0_UTC_MSK)
	{
		if(chip->thm[0] > KC61304H_UTC_REC_TH)
		{
			flagCount[4] += 1;
			if(flagCount[4] >= ((uint16_t)(KC61304H_UTC_REC_DELAY-1)/FLAGS_CHECK_TICK+1))
			{
				ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, KC61304H_IF0_TS0_UTC_MSK);
				if (ret) return ret;
				flagCount[4] = 0;
			}
		}
		else
		{
			flagCount[4] = 0;
		}
	}
	else
	{
		flagCount[4] = 0;
	}

	if(chip->int_flag[0] & KC61304H_IF0_TS0_OTC_MSK)
	{
		if(chip->thm[0] < KC61304H_OTC_REC_TH)
		{
			flagCount[5] += 1;
			if(flagCount[5] >= ((uint16_t)(KC61304H_OTC_REC_DELAY-1)/FLAGS_CHECK_TICK+1))
			{
				ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, KC61304H_IF0_TS0_OTC_MSK);
				if (ret) return ret;
				flagCount[5] = 0;
			}
		}
		else
		{
			flagCount[5] = 0;
		}
	}
	else
	{
		flagCount[5] = 0;
	}

	if(chip->int_flag[0] & KC61304H_IF0_TS0_OTD_MSK)
	{
		if(chip->thm[0] < KC61304H_OTD_REC_TH)
		{
			flagCount[6] += 1;
			if(flagCount[6] >= ((uint16_t)(KC61304H_OTD_REC_DELAY-1)/FLAGS_CHECK_TICK+1))
			{
				ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, KC61304H_IF0_TS0_OTD_MSK);
				if (ret) return ret;
				flagCount[6] = 0;
			}
		}
		else
		{
			flagCount[6] = 0;
		}
	}
	else
	{
		flagCount[6] = 0;
	}

	if(chip->int_flag[0] & KC61304H_IF0_UV_MSK)
	{
		if(chip->cell_min > KC61304H_UV_REC_TH)
		{
			flagCount[7] += 1;
			if(flagCount[7] >= ((uint16_t)(KC61304H_UV_REC_DELAY-1)/FLAGS_CHECK_TICK+1))
			{
				ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, KC61304H_IF0_UV_MSK);
				if (ret) return ret;
				flagCount[7] = 0;
			}
		}
		else
		{
			flagCount[7] = 0;
		}
	}
	else
	{
		flagCount[7] = 0;
	}

	if(chip->int_flag[0] & KC61304H_IF0_OV_MSK)
	{
		if(chip->cell_max < KC61304H_OV_REC_TH)
		{
			flagCount[8] += 1;
			if(flagCount[8] >= ((uint16_t)(KC61304H_OV_REC_DELAY-1)/FLAGS_CHECK_TICK+1))
			{
				ret = kc61304h_write_word(KC61304H_I2C_ADDR, KC61304H_OP_IF0, KC61304H_IF0_OV_MSK);
				if (ret) return ret;
				flagCount[8] = 0;
			}
		}
		else
		{
			flagCount[8] = 0;
		}
	}
	else
	{
		flagCount[8] = 0;
	}

	return KC_STATUS_OK;
}

uint8_t AfeIsensCurGet(void)
{
	uint8_t ret = 0;
	int16_t current;

	ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_ISENS, (uint16_t *)&current);
	if (ret) return ret;
	qcgChip.isens = kc61304h_current_ma_cal(current, RSENSE);
	CalibZeroCurRun(qcgChip.isens);
	BmsData.Current = qcgChip.isens - SystemData.calibInfo.ZeroCurBias;

	if(BmsData.Current > 0)
	{
		BmsData.DisChargeCurrent = 0;
        BmsData.ChargeCurrent = BmsData.Current * SystemData.calibInfo.ChgCur/CUR_K_DEFAULT;
		BmsData.Current = BmsData.ChargeCurrent;
		ChgCurAvg = BmsData.ChargeCurrent;
		DisCurAvg = 0;
	}
	else
	{
		BmsData.ChargeCurrent = 0;
        BmsData.DisChargeCurrent = (u32)(-BmsData.Current) * SystemData.calibInfo.DisCur/CUR_K_DEFAULT;
		BmsData.Current = -(int32_t)BmsData.DisChargeCurrent;
		DisCurAvg = BmsData.DisChargeCurrent;
		ChgCurAvg = 0;
	}
    
    return 0;
}

uint8_t AfeGetInfo(t_KC61304H_CHIP *chip)
{
	uint8_t i;
	uint8_t ret = 0;
	uint8_t ch_reg;
//	int16_t current;
	uint16_t bufdata;
	t_KC61304H_TRIG trig = {0};
	static uint8_t trigIndex = 0;

	switch(scanIndex)
	{
		case 0:
			// write trigger channel
			ret = kc61304h_vadc_trig_ready();
			if (ret) break;
//			SET_TEST_PIN_ON();
			trig.sw_req = KC61304H_SW_REQ_SINGLE;
			trig.req_ch = AfeTriggerChannel[trigIndex];
			ret = kc61304h_vadc_trig_set(trig);
			if (ret) break;
			scanIndex = 1;
			break;

		case 1:
			// read status
			ret = kc61304h_read_status(chip);
			if (ret) break;
			
			AfeDmos = (qcgChip.status[1]& 0x10)>0?1:0;	
			AfeCmos = (qcgChip.status[1]& 0x20)>0?1:0;	
			
			// read int flag
			ret = kc61304h_read_flag(chip);
			
			if (ret) break;
			// cell balance_status
			ret = kc61304h_cb_read(&chip->cb_status);
			if (ret) break;
			scanIndex = 2;
			break;

		case 2:
			// read cell voltage
			for (i = 0; i < CELL_NUMBER; i++)
			{
				if(i == CELL_NUMBER - 1)
				{
					ch_reg = KC61304H_OP_CH_CELL13;
				}
				else if(i == CELL_NUMBER - 2)
				{
					ch_reg = KC61304H_OP_CH_CELL12;
				}
				else
				{
					ch_reg = KC61304H_OP_CH_CELL01 + i;
				}

				ret = kc61304h_read_word(KC61304H_I2C_ADDR, ch_reg, &bufdata);
				if (ret) break;
				chip->cell_volt[i] = kc61304h_cell_volt_mv_cal((int16_t)bufdata);
			}
			if (ret) break;
			scanIndex = 3;
			break;

		case 3:
			// read vbat voltage
			ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_VBAT, &bufdata);
			if (ret) break;
			chip->vbat = kc61304h_high_volt_mv_cal((int16_t)bufdata);
			// read cell max voltage
			ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_CELL_MAX, &bufdata);
			if (ret) return ret;
			chip->cell_max = kc61304h_cell_volt_mv_cal((int16_t)bufdata);
			// read cell min voltage
			ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_CELL_MIN, &bufdata);
			if (ret) return ret;
			chip->cell_min = kc61304h_cell_volt_mv_cal((int16_t)bufdata);
			scanIndex = 4;
			break;

		case 4:
            AfeIsensCurGet();
			//read cadc current
//			ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_ISENS, (uint16_t *)&current);
//			if (ret) return ret;
//			chip->isens = kc61304h_current_ma_cal(current, RSENSE);
			// read temperature
			ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_TS0, &bufdata);
			if (ret) break;
			chip->thm[0] = kc61304h_thm_0degC1_cal((int16_t)bufdata);
			scanIndex = 5;
			break;

		case 5:
			// read trigger channel
			ret = kc61304h_vadc_trig_ready();
			if (ret) break;
//			SET_TEST_PIN_OFF();
			ret = kc61304h_read_word(KC61304H_I2C_ADDR, KC61304H_OP_CH_COMMON_ADC1, &bufdata);
			if (ret) break;
			switch(trigIndex)
			{
//				case AFE_TRIG_INDEX_VTS:
//					chip->thm[1] = kc61304h_thm_intemp_cal((int16_t)bufdata);
//					break;
				case AFE_TRIG_INDEX_VPACK:
					chip->vpack = kc61304h_high_volt_mv_cal((int16_t)bufdata);
					break;
//				case AFE_TRIG_INDEX_VCGRD:
//					chip->vchgrd = kc61304h_high_volt_mv_cal((int16_t)bufdata);
//					break;
				default:
					break;
			}
			trigIndex += 1;
			if(trigIndex >= AFE_TRIG_INDEX_NUM) trigIndex = 0;
			scanIndex = 6;
			break;

		default:
			ret = AfeClearFlags();
			if (ret) break;
			scanIndex = 0;
			break;
	}

	return ret;
}

void AfeGetQuickScan(void)
{
	uint8_t result;

//	SET_TEST_PIN_ON();
	result = BatStatus.Bit.AfeFail;
	if(result == 0)
	{
		// about 25.375ms = 0.125+0.25*8+1+0.25+2*(1+8+1+1)
		result = kc61304h_vadc_trig_wait();
	}
//	SET_TEST_PIN_OFF();

	if(result == 0)
	{
		for(scanIndex = 1; scanIndex <= 4;)	// todo AfeGetInfo step 1-4
		{
			result = AfeGetInfo(&qcgChip);
			if(result != 0)
			{
				break;
			}
		}
		scanIndex = 0;
	}

	if(result != 0)
	{
		BatStatus.Bit.AfeFail = 1;
	}
}

void AfeFetCtrl(void)
{
	volatile uint8_t FetCmd = 0; 
	volatile static uint8_t LastCmd = 0xFF;		// make sure do one time while enter this fuction first
//	static u8 predisflag = 0;
    static u16 u16OTA_hold_DSG_Cnt = 0;
    static bool write_flag = false;

    if((SystemData.OTA_MOS_HoldStatus == 0x55)&&(write_flag == false))
    {
       MtBmsAllow.bit.DisMosAllow = 1;
         LjhTest4 = 9;
       BatStatus.Bit.Dmos = 1;
         u16OTA_hold_DSG_Cnt++;
//		 BatStatus.Bit.Chg = 0; // 切断充电MOS，重新判断
        if(u16OTA_hold_DSG_Cnt > 200) // 维持2s
        {
           u16OTA_hold_DSG_Cnt = 0; 
           SystemData.OTA_MOS_HoldStatus = 0x00;
           write_flag = true; // 防止写入失败，一直擦除flash；
           DataFlashSystemWrite();
        }
    }
    if(MtBmsAllow.bit.DisMosAllow)
    {
    	FetCmd = (u8)BatStatus.Bit.Dmos;
		#if(MUL_BAG_ENABLE == 1)  
	   //	if(MtBmsAllow.bit.QUICKDisMos&&BatStatus.Bits.DisSC==0)
	//		FetCmd |=1;
		#endif    
    }
    
    if(MtBmsAllow.bit.ChgMosAllow)
    {
    	FetCmd += ((u8)BatStatus.Bit.Cmos)<<1;
	#if(MUL_BAG_ENABLE == 1)  
	    if(MtBmsAllow.bit.QUICKChgMos && MulBatStatus.Bits.DisSC==0)
		{
            FetCmd |=2;
		}
	#endif 
    }
        
	if (FetCmd != LastCmd)
	{
		switch(FetCmd)
		{
			case 0:
				AfeSetMosfet(OFF_DSG_CHG);
				break;
		
			case 1:
				AfeSetMosfet(ON_DSG);
				AfeSetMosfet(OFF_CHG);
				break;
		
			case 2:
				AfeSetMosfet(OFF_DSG);
				AfeSetMosfet(ON_CHG);
				break;
		
			case 3:
				AfeSetMosfet(ON_DSG_CHG);
				break;
		
			default:
				break;
		}
		
		LastCmd = FetCmd;
	}

	// 预放电配置
	if(BatStatus.Bit.PDmos && MtBmsAllow.bit.DisMosAllow)
	{
//		if(predisflag == 0)
//		{
//			predisflag = 1;
//			kc61304h_pdsg_timeout_set(1000/KC61304H_PDSG_TIME_TICK);  
//		}
        PDSG_ON();
        
	}
	else
	{
        PDSG_OFF();
//		predisflag = 0;
	}
#if(MUL_BAG_ENABLE == 1)    
//    if ((FetCmd & 0x04 ) !=0 && MulBatStatus.Bits.PowerOff==0) // DSG is openning
//	{
//		AfeSetMosfet(ON_DSG);
//        if(MtBmsAllow.bit.QUICKDisMos==0&&(MulBatStatus.Bits.PowerOff||MtBmsAllow.bit.DisMosAllow==0||MulBatStatus.Bits.DsgAble==0))
//        {//中断中实现快关，则此处也快关            
//            AfeSetMosfet(OFF_DSG);
//        }
//	}
//	else
//	{
//		 AfeSetMosfet(OFF_DSG);
//        if(MtBmsAllow.bit.QUICKDisMos&&MulBatStatus.Bits.PowerOff==0&&(MulBatStatus.Bits.Dis||MulBatStatus.Bits.Chg))
//        {//中断中实现快开，则此处也快开             
//           AfeSetMosfet(ON_DSG);
//        }
//	}
	
	/*多包并联逻辑下需要调用如下代码，有mos控制变化，则需要尽快更新状态*/ 
	FetCmd = FetCmd & 0x03;		// 不考虑预放状态
	FetChangeFlushStatus(FetCmd);
#endif    
}

void AfeInfoUpdata(void)
{
	#define ERR_DELAY		5
	u8 i;
	static u8 scddelay = 0; 
	static u8 ocddelay = 0;
	static u8 ocd2delay = 0;
	static u8 occdelay = 0; 
	u16 tempMax = 0;
    u16 tempMin = 0xFFFF;
	
	// 更新电芯电压：
	BmsData.BatteryVoltage = 0;
	for(i=0;i<CELL_NUM;i++)
	{
		BmsData.BatteryVoltage += qcgChip.cell_volt[i];
		BmsData.CellVoltage[i] = qcgChip.cell_volt[i];
		if (tempMin > BmsData.CellVoltage[i])
        {
            tempMin = BmsData.CellVoltage[i];
            BmsData.CellVoltageMinIndex = i;
        }
		if (BmsData.CellVoltage[i] > tempMax)
        {
            tempMax = BmsData.CellVoltage[i];
            BmsData.CellVoltageMaxIndex  = i;
        }
	}
	if (BmsData.CellVoltage[0] > 0)
    {
        BmsData.BatValidFlag = 1;
		BmsData.TempValid = 1;
	}
	
	// 更新Vbat
	BmsData.StakVoltage = (uint16_t)((uint32_t)qcgChip.vbat * SystemData.calibInfo.VolTotalKi / VOL_K_DEFAULT); 
//    BmsData.StakVoltage += 1000; // TODO: TEST  
	BmsData.CellVoltageAvg = BmsData.BatteryVoltage/CELL_NUM;

	// 更新Vpack
	BmsData.PackVoltage = (uint16_t)((uint32_t)qcgChip.vpack * SystemData.calibInfo.VolPackKi / VOL_K_DEFAULT); 
	BmsData.ChargerVoltage = BmsData.PackVoltage;
	
	// 更新电流
//	 BmsData.Current = qcgChip.isens;
 #if (INSERT_ENABLE == 1)  
    extern int16_t Insert_I;
    extern int16_t Insert_Vpack;
    extern uint8_t AcCanAPP_insertMode;
    if(AcCanAPP_insertMode & 0x06) 
    {
     BmsData.StakVoltage = Insert_Vpack;
     BmsData.Current = Insert_I;
    }

 #endif	    
	// if(qcgChip.isens > 0)
	// {
	// 	BmsData.DisChargeCurrent = 0;
	// 	BmsData.ChargeCurrent = qcgChip.isens;
	// 	ChgCurAvg = BmsData.ChargeCurrent;
	// 	DisCurAvg = 0;
	// }
	// else
	// {
	// 	BmsData.ChargeCurrent = 0;
	// 	BmsData.DisChargeCurrent = -qcgChip.isens;
	// 	DisCurAvg = BmsData.DisChargeCurrent;
	// 	ChgCurAvg = 0;
	// }
    // BmsData.Current = 20; // TODO: TEST  电流采集不准。-2850
//    ChgCurAvg = BmsData.Current; // TODO: TEST  
  #if (INSERT_ENABLE == 1)  
    if(AcCanAPP_insertMode & 0x06) 
    {
         if( BmsData.Current > 0)
        {
         ChgCurAvg = BmsData.Current;
        }
        else
        {
          DisCurAvg = BmsData.Current;
        }
    }
 #endif	 
	// 更新温度
//	for(i=0;i<4;i++)
//		BmsData.PackNtcK[i] = (u16)(2731+qcgChip.thm[i]);
	BmsData.PackNtcK[3] = (u16)(2731+qcgChip.thm[0]);

#if 0		// NEED CHECK -2026.1.5
	if(CNtcFlag == 0)
	{
		if(BatNtcTemp[3] <= 2531)
			BatNtcTemp[3] = 2731+24*10;
		else
			BatNtcTemp[3] = BatNtcTemp[3];
	}
	else
	{
		BatNtcTemp[3] = CNtcValue;
	}
//	BatNtcTemp[3] = 2731+4*10;

	// 均衡节数
	CbState = 0;
	if(qcgChip.cb_status & 0x010000)
		CbState = 0x0800;
	CbState |= (qcgChip.cb_status & 0x7ff);
#endif

	// 状态更新
	AfeStatus.Byte1 = qcgChip.int_flag[0];


#if 1
	// 短路
	if(AfeStatus.Bit.SCD_FLAG)
	{
		if((scddelay++ >ERR_DELAY) && !BatStatus.Bit.DisShort)
		{
			scddelay = 0;
			BatStatus.Bit.DisShort = 1;
		}
	}
	else
	{
		scddelay = 0;
	}

	// 放电过流1
	if(AfeStatus.Bit.OCD1_FLAG)
	{
		if((ocddelay++ >ERR_DELAY) && !BatStatus.Bit.DisOverCur)
		{
			ocddelay = 0;
			BatStatus.Bit.DisOverCur = 1;
            DchOcFlag = 1;
		}
	}
	else
	{
		ocddelay = 0;
	}

	// 放电过流2 
	if(AfeStatus.Bit.OCD2_FLAG)
	{
		if((ocd2delay++ >ERR_DELAY) && !BatStatus.Bit.DisOverCur)
		{
			ocd2delay = 0;
			BatStatus.Bit.DisOverCur = 1;
            DchOcFlag = 2;
		}
	}
	else
	{
		ocd2delay = 0;
	}
	
	// 充放电过流1 
	if(AfeStatus.Bit.OCC1_FLAG)
	{
		if((occdelay++ >ERR_DELAY) && !BatStatus.Bit.ChgOverCur)
		{
			occdelay = 0;
			BatStatus.Bit.ChgOverCur = 1;
		}
	}
	else
	{
		occdelay = 0;
	}
#endif
}


void AfeSchedule(void)
{
	uint8_t result;
	static uint8_t faultCount = 0;

	AfeFetCtrl();
	
	result = AfeGetInfo(&qcgChip);	
	if(result != 0)
	{
		faultCount += 1;
		if(faultCount >= 100)
		{
			BatStatus.Bit.AfeFail = 1;
		}
	}
	else
	{
		faultCount = 0;
		AfeInfoUpdata();
	}
}

#if 0
u8 AfeGetFetStatus(void)
{
    _AFE_FET_T temp;
    temp.CHG_FET = qcgChip.status[1]& 0x20;
    temp.DSG_FET = qcgChip.status[1]& 0x10;
    temp.PDSG_FET = qcgChip.status[1]& 0x40;

    return temp.uc;
} 
#endif



uint8_t AfeChipStatusGet(void)
{
	return BatStatus.Bit.AfeFail;
}

void AfeChipStatusReset(void)
{
	if(BatStatus.Bit.AfeFail)
	{
		BatStatus.Bit.AfeFail = 0;
	}
}

uint8_t MosStatusFlush(void)
{
    t_KC61304H_CHIP tempChip = {0};
    t_KC61304H_CHIP *chip_temp = &tempChip;
    uint8_t ret;
	uint8_t mos_ret = 0U;
    ret = kc61304h_read_status(chip_temp);
	if(ret == 0)
	{
		mos_ret = chip_temp->status[1]& 0x30;
        return mos_ret;
    }
    
    return 0x01;
}



