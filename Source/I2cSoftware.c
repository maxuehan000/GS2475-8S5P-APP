/**
 * @file I2cSoftware.c
 * @author Nations
 * @version v1.0.1
 *
 * @copyright Copyright (c) 2019, Nations Technologies Inc. All rights reserved.
 */
#include "n32l40x.h"
#include "Board.h"
#include "I2cSoftware.h"


#define I2C_NUM				1	// 0 AFE

GPIO_Module *SCL_PORT[I2C_NUM]	= {I2C_AFE_SCL_PORT};
uint16_t SCL_PIN[I2C_NUM]		= {I2C_AFE_SCL_PIN};
GPIO_Module *SDA_PORT[I2C_NUM]	= {I2C_AFE_SDA_PORT};
uint16_t SDA_PIN[I2C_NUM]		= {I2C_AFE_SDA_PIN};

#define SET_SDA_HIGH(n)		GPIO_SetBits(SDA_PORT[n],SDA_PIN[n])
#define SET_SDA_LOW(n)		GPIO_ResetBits(SDA_PORT[n],SDA_PIN[n])
#define SET_SCL_HIGH(n)		GPIO_SetBits(SCL_PORT[n],SCL_PIN[n])
#define SET_SCL_LOW(n)		GPIO_ResetBits(SCL_PORT[n],SCL_PIN[n])
#define SET_SDA_OUT(n)
#define SET_SCL_OUT(n)
#define SET_SDA_IN(n)		SET_SDA_HIGH(n)
#define SET_SCL_IN(n)		SET_SCL_HIGH(n)
#define GET_SDA(n)			GPIO_ReadInputDataBit(SDA_PORT[n],SDA_PIN[n])
#define GET_SCL(n)			GPIO_ReadInputDataBit(SCL_PORT[n],SCL_PIN[n])

#define I2C_RX				1	/*!< Reception direction */
#define I2C_TX				0	/*!< Transmission direction */
/*****************************************************************************
 函 数 名  : I2C_Delay
 功能描述  : 延时函数
 输入参数  :
 返 回 值  :
*****************************************************************************/
void I2C_Delay(uint8_t cnt)			//set I2C SCL speed 设置通信速度95~110Khz
{
	uint16_t i = 35;

	i = i * cnt;
	while(i)
	{
		i--;
	}
}

/*****************************************************************************
 函 数 名  : Soft_I2C_Int
 功能描述  : 模拟I2C初始化
 输入参数  :
 返 回 值  :
*****************************************************************************/
void I2C_SoftInit(void)
{
	for(uint8_t i = 0; i < I2C_NUM; i++)
	{
		SET_SCL_HIGH(i);
		SET_SDA_HIGH(i);
	}
}

static void I2C_WaitRelease(uint8_t n)
{
	SET_SCL_IN(n);

	for(uint16_t i = 0; i < 5000; i++)
	{
		if(GET_SCL(n))
		{
			break;
		}
		else
		{
			I2C_Delay(1);
		}
	}

	SET_SCL_OUT(n);
}

/*****************************************************************************
 函 数 名  : I2C_SoftStart
 功能描述  : 模拟I2C起始
 			标准的I2C协议I2C起始条件：SCL为高时，SDA由高变低
 输入参数  :
 返 回 值  :
*****************************************************************************/
static void I2C_SoftStart(uint8_t n)
{
	SET_SDA_HIGH(n);
	SET_SDA_OUT(n);
	SET_SCL_HIGH(n);
	I2C_Delay(2);
	SET_SDA_LOW(n);
	//标准的I2C协议I2C起始条件：SCL为高时，SDA由高变低
	I2C_Delay(2);
	SET_SCL_LOW(n);//钳住I2C总线，准备发送或接收数据
}

/*****************************************************************************
 函 数 名  : I2C_SoftStop
 功能描述  : 模拟I2C停止
 			标准的I2C协议I2C停止条件：SCL为高时，SDA由低变高
 输入参数  :
 返 回 值  :
*****************************************************************************/
static void I2C_SoftStop(uint8_t n)
{
	SET_SCL_LOW(n);
	SET_SDA_LOW(n);
	SET_SDA_OUT(n);
	I2C_Delay(1);
	SET_SCL_HIGH(n);I2C_WaitRelease(n);
	I2C_Delay(2);
	SET_SDA_HIGH(n);
	//标准的I2C协议I2C停止条件：SCL为高时，SDA由低变高
	I2C_Delay(2);
}

/*****************************************************************************
 函 数 名  : I2C_SoftAck
 功能描述  : 模拟I2C的应答
			根据标准的I2C协议，从I2C从器件读1个byte后
			也就是在第9个CLK的时候，I2C主设备的SDA要变低
			表示I2C主器件已经接收完一个字节byte，I2C从器件
			继续发送数据
 输入参数  :
 返 回 值  :
*****************************************************************************/
static void I2C_SoftAck(uint8_t n)
{
	SET_SCL_LOW(n);
	SET_SDA_LOW(n);
	SET_SDA_OUT(n);
	I2C_Delay(1);
	SET_SCL_HIGH(n);
	I2C_Delay(1);
	SET_SCL_LOW(n);
	I2C_Delay(1);
}

/*****************************************************************************
函 数 名  : I2C_SoftNack
功能描述  : 模拟I2C的不应答
输入参数  :
返 回 值  :
*****************************************************************************/
static void I2C_SoftNack(uint8_t n)
{
	SET_SCL_LOW(n);
	SET_SDA_HIGH(n);
	SET_SDA_OUT(n);
	I2C_Delay(1);
	SET_SCL_HIGH(n);
	I2C_Delay(1);
	SET_SCL_LOW(n);
	I2C_Delay(1);
}

/*****************************************************************************
函 数 名  : I2C_SoftSend
功能描述  : 模拟I2C主器件向从器件写一个字节数据
输入参数  :
			Byte: 需写入的单字节数据
返 回 值  :
			0: 写成功		1: 写失败
*****************************************************************************/
static uint8_t I2C_SoftSend(uint8_t n, uint8_t Byte)
{
	uint8_t bit;

	SET_SDA_OUT(n);
	SET_SCL_LOW(n);

	for(bit = 0; bit < 8; bit++)
	{
		if((Byte & 0x80) >> 7)
		{
			SET_SDA_HIGH(n);
		}
		else
		{
			SET_SDA_LOW(n);
		}

		Byte <<= 1;
		I2C_Delay(1);
		SET_SCL_HIGH(n);
		I2C_Delay(2);
		SET_SCL_LOW(n);
//		I2C_Delay(1);
	}

	I2C_Delay(1);
	SET_SDA_HIGH(n);
	SET_SDA_IN(n);
	I2C_Delay(1);
	SET_SCL_HIGH(n);I2C_WaitRelease(n);
	I2C_Delay(1);

	if(0 != GET_SDA(n))
	{
		SET_SCL_HIGH(n);
		return 1;
	}
	else
	{
		SET_SCL_LOW(n);		//用ASK=1为有应答信号
		I2C_Delay(1);
		return 0;
	}
}

/*****************************************************************************
 函 数 名  : I2C_SoftRead
 功能描述  : 模拟I2C主器件在从器件读一个字节数据
 输入参数  :
 返 回 值  :
 			Receive_Byte: 主器件从从器件里读取的单字节数据
*****************************************************************************/
static uint8_t I2C_SoftRead(uint8_t n)
{
	uint8_t bit;
	uint8_t Receive_Byte = 0;

	SET_SDA_HIGH(n);
	SET_SCL_HIGH(n);
	SET_SDA_IN(n);
	// 首Bit数据读取，需考虑SCL时否被释放(由低转高)
	SET_SCL_IN(n);

	for(uint16_t i = 0; i < 5000; i++)
	{
		if(GET_SCL(n))
		{
			break;
		}
		else
		{
			I2C_Delay(1);
		}
	}

	SET_SCL_HIGH(n);
	I2C_Delay(1);
	SET_SCL_OUT(n);

	Receive_Byte <<= 1;//把上一时刻的值左移一位
	if(GET_SDA(n))
	{
		Receive_Byte |= 0x01;
	}

	// 余下7个Bit数据读取
	for(bit = 0; bit < 7; bit++)
	{
		SET_SCL_LOW(n);
		I2C_Delay(2);
		SET_SCL_HIGH(n);

		Receive_Byte <<= 1;//把上一时刻的值左移一位
		if(GET_SDA(n))
		{
			Receive_Byte |= 0x01;
		}

		I2C_Delay(1);
	}

	return Receive_Byte;
}

/*****************************************************************************
 函 数 名  : I2C_ReadBuffer
 功能描述  : I2C通用读取接口
 输入参数  :
 			addr: 从器件地址
	 		cmdCode: 命令符地址
	 		pBuf: 字节读取返回数组
	 		length:读取长度
 返 回 值  :
 			0: 成功		1: 失败
*****************************************************************************/
uint8_t I2C_ReadBuffer(uint8_t n, uint8_t addr, uint8_t cmdCode, uint8_t *pBuf, uint8_t length)
{
	uint8_t ret;

	I2C_SoftStart(n);
	ret = I2C_SoftSend(n, addr | I2C_TX);
	if(ret)
	{
		return 1;
	}

	ret = I2C_SoftSend(n, cmdCode);
	if(ret)
	{
		return 1;
	}

	I2C_SoftStart(n);
	ret = I2C_SoftSend(n, addr | I2C_RX);
	if(ret)
	{
		return 1;
	}

	while(length)
	{
		*pBuf++ = I2C_SoftRead(n);
		length--;
		if(length)
		{
			I2C_SoftAck(n);
		}
		else
		{
			I2C_SoftNack(n);
		}
	}

	I2C_SoftStop(n);
	return 0;
}

/*****************************************************************************
 函 数 名  : I2C_WriteBuffer
 功能描述  : I2C通用写接口
 输入参数  :
 			addr: 从器件地址
	 		cmdCode: 命令符地址
	 		*pBuf: 需写字节数组地址
	 		length: 数组长度
 返 回 值  :
 			0: 成功		1: 失败
*****************************************************************************/
uint8_t I2C_WriteBuffer(uint8_t n, uint8_t addr, uint8_t cmdCode, uint8_t *pBuf, uint8_t length)
{
	uint8_t ret;

	I2C_SoftStart(n);
	ret = I2C_SoftSend(n, addr | I2C_TX);
	if(ret)
	{
		return 1;
	}

	ret = I2C_SoftSend(n, cmdCode);
	if(ret)
	{
		return 1;
	}

	while(length)
	{
		ret = I2C_SoftSend(n, *pBuf++);
		if(ret)
		{
			return 1;
		}
		length-- ;
	}

	I2C_SoftStop(n);
	return 0;
}


