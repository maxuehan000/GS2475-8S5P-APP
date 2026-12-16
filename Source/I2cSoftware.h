
#ifndef __I2CSOFTWARE_H__
#define __I2CSOFTWARE_H__


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

extern void I2C_SoftInit(void);
extern uint8_t I2C_ReadBuffer(uint8_t n,uint8_t addr, uint8_t cmdCode, uint8_t *pBuf, uint8_t length);
extern uint8_t I2C_WriteBuffer(uint8_t n,uint8_t addr, uint8_t cmdCode, uint8_t *pBuf, uint8_t length);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __I2CSOFTWARE_H__ */

