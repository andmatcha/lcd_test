#include "lcd.h"

#include <stddef.h>
#include <stdio.h>

#define LCD_I2C_ADDRESS_7BIT  (0x3EU)
#define LCD_CONTROL_COMMAND   (0x00U)
#define LCD_CONTROL_DATA      (0x40U)
#define LCD_TIMEOUT_MS        (100U)

#define LCD_CMD_CLEAR         (0x01U)
#define LCD_CMD_HOME          (0x02U)
#define LCD_CMD_ENTRY_MODE    (0x06U)
#define LCD_CMD_DISPLAY_ON    (0x0CU)
#define LCD_CMD_FUNCTION      (0x38U)
#define LCD_CMD_FUNCTION_EXT  (0x39U)
#define LCD_CMD_SET_DDRAM     (0x80U)
#define LCD_CONTRAST          (0x1CU)
#define LCD_FOLLOWER_GAIN     (0x02U)
#define LCD_POWER_ICON_ON     (0x08U)
#define LCD_POWER_BOOSTER_ON  (0x04U)
#define LCD_FOLLOWER_ON       (0x08U)

static I2C_HandleTypeDef *lcd_i2c;
static uint8_t lcd_i2c_address = (LCD_I2C_ADDRESS_7BIT << 1);

static HAL_StatusTypeDef lcd_write(uint8_t control, uint8_t value)
{
  uint8_t buffer[2] = {control, value};
  HAL_StatusTypeDef status;

  status = HAL_I2C_Master_Transmit(lcd_i2c, lcd_i2c_address, buffer, sizeof(buffer), LCD_TIMEOUT_MS);
  if (status != HAL_OK) {
    printf("[lcd] i2c write failed: control=0x%02X value=0x%02X status=%d error=0x%08lX\r\n",
           control,
           value,
           status,
           HAL_I2C_GetError(lcd_i2c));
  }

  return status;
}

static HAL_StatusTypeDef lcd_command(uint8_t command)
{
  return lcd_write(LCD_CONTROL_COMMAND, command);
}

static HAL_StatusTypeDef lcd_data(uint8_t data)
{
  return lcd_write(LCD_CONTROL_DATA, data);
}

static HAL_StatusTypeDef lcd_command_with_delay(uint8_t command, uint32_t delay_ms)
{
  HAL_StatusTypeDef status = lcd_command(command);

  if (status == HAL_OK) {
    HAL_Delay(delay_ms);
  }

  return status;
}

HAL_StatusTypeDef lcd_init(I2C_HandleTypeDef *hi2c, GPIO_TypeDef *reset_port, uint16_t reset_pin)
{
  HAL_StatusTypeDef status;

  if (hi2c == NULL) {
    printf("[lcd] init failed: I2C handle is NULL\r\n");
    return HAL_ERROR;
  }

  lcd_i2c = hi2c;
  lcd_i2c_address = (LCD_I2C_ADDRESS_7BIT << 1);
  printf("[lcd] init: address=0x%02X\r\n", LCD_I2C_ADDRESS_7BIT);

  if (reset_port != NULL) {
    printf("[lcd] reset pulse\r\n");
    HAL_GPIO_WritePin(reset_port, reset_pin, GPIO_PIN_RESET);
    HAL_Delay(2);
    HAL_GPIO_WritePin(reset_port, reset_pin, GPIO_PIN_SET);
  } else {
    printf("[lcd] reset skipped\r\n");
  }

  HAL_Delay(50);

  printf("[lcd] command: function set\r\n");
  status = lcd_command_with_delay(LCD_CMD_FUNCTION, 1);
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] command: extended function set\r\n");
  status = lcd_command_with_delay(LCD_CMD_FUNCTION_EXT, 1);
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] command: bias/oscillator\r\n");
  status = lcd_command_with_delay(0x14U, 1);
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] command: contrast low=0x%02X\r\n", (LCD_CONTRAST & 0x0FU));
  status = lcd_command_with_delay((uint8_t)(0x70U | (LCD_CONTRAST & 0x0FU)), 1);
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] command: power/contrast high=0x%02X\r\n", ((LCD_CONTRAST >> 4) & 0x03U));
  status = lcd_command_with_delay((uint8_t)(0x50U |
                                            LCD_POWER_ICON_ON |
                                            LCD_POWER_BOOSTER_ON |
                                            ((LCD_CONTRAST >> 4) & 0x03U)), 1);
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] command: follower control gain=0x%02X\r\n", LCD_FOLLOWER_GAIN);
  status = lcd_command_with_delay((uint8_t)(0x60U |
                                            LCD_FOLLOWER_ON |
                                            (LCD_FOLLOWER_GAIN & 0x07U)), 200);
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] command: display on\r\n");
  status = lcd_command_with_delay(LCD_CMD_DISPLAY_ON, 1);
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] command: clear\r\n");
  status = lcd_clear();
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] command: entry mode\r\n");
  return lcd_command_with_delay(LCD_CMD_ENTRY_MODE, 1);
}

HAL_StatusTypeDef lcd_clear(void)
{
  return lcd_command_with_delay(LCD_CMD_CLEAR, 2);
}

HAL_StatusTypeDef lcd_set_cursor(uint8_t row, uint8_t col)
{
  static const uint8_t row_offsets[] = {0x00U, 0x40U};

  if (row >= 2U || col >= 16U) {
    printf("[lcd] cursor out of range: row=%u col=%u\r\n", row, col);
    return HAL_ERROR;
  }

  return lcd_command(LCD_CMD_SET_DDRAM | (uint8_t)(row_offsets[row] + col));
}

HAL_StatusTypeDef lcd_write_string(const char *text)
{
  HAL_StatusTypeDef status;

  if (text == NULL) {
    printf("[lcd] write_string failed: text is NULL\r\n");
    return HAL_ERROR;
  }

  while (*text != '\0') {
    status = lcd_data((uint8_t)*text);
    if (status != HAL_OK) {
      return status;
    }
    text++;
  }

  return HAL_OK;
}

HAL_StatusTypeDef lcd_show_hello_world(void)
{
  HAL_StatusTypeDef status;

  status = lcd_clear();
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] cursor: row=0 col=0\r\n");
  status = lcd_set_cursor(0, 0);
  if (status != HAL_OK) {
    return status;
  }

  printf("[lcd] text: Hello, world!\r\n");
  return lcd_write_string("Hello, world!");
}

void lcd_debug_scan_i2c(I2C_HandleTypeDef *hi2c)
{
  uint8_t found = 0;

  if (hi2c == NULL) {
    printf("[lcd] i2c scan skipped: I2C handle is NULL\r\n");
    return;
  }

  printf("[lcd] i2c scan start\r\n");

  for (uint8_t address = 0x08U; address <= 0x77U; address++) {
    if (HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(address << 1), 2, 10) == HAL_OK) {
      printf("[lcd] i2c device found: 0x%02X\r\n", address);
      found++;
    }
  }

  if (found == 0U) {
    printf("[lcd] i2c scan done: no ACK. Check VCC/GND/SCL/SDA, pull-ups, reset pin, and I2C pin mapping.\r\n");
  } else {
    printf("[lcd] i2c scan done: %u device(s)\r\n", found);
  }
}
