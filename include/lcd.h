#ifndef LCD_H
#define LCD_H

#include "stm32f3xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

HAL_StatusTypeDef lcd_init(I2C_HandleTypeDef *hi2c, GPIO_TypeDef *reset_port, uint16_t reset_pin);
HAL_StatusTypeDef lcd_clear(void);
HAL_StatusTypeDef lcd_set_cursor(uint8_t row, uint8_t col);
HAL_StatusTypeDef lcd_write_string(const char *text);
HAL_StatusTypeDef lcd_show_hello_world(void);
void lcd_debug_scan_i2c(I2C_HandleTypeDef *hi2c);

#ifdef __cplusplus
}
#endif

#endif /* LCD_H */
