#ifndef __W25X40_H
#define __W25X40_H


#define SPIWAITOVER  400   //400*1ms
#define SPIERRCOUNT  3//2

#define FLASHMINSIZE     4096     //ÉÈÇø´óÐ¡


extern uint8_t w25x40_flash_read(uint32_t addr, uint8_t *buf, uint16_t len);
extern ErrorStatus w25x40_flash_write(uint32_t addr, uint8_t *buf, uint16_t len);
extern void w25x40_flash_chip_erase(void);
extern void w25x40_flash_page_erase(uint32_t addr);
extern void w25x40_flash_lock(void);
extern void w25x40_flash_unlock(void);
extern uint8_t w25x40_flash_powerdown(void);
extern uint8_t w25x40_flash_poweron(void);

#endif
