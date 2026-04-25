#include "main.h"

#include <unistd.h>

extern UART_HandleTypeDef huart2;

int _write(int file, char *ptr, int len)
{
  (void)file;

  if (HAL_UART_Transmit(&huart2, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY) != HAL_OK) {
    return -1;
  }

  return len;
}
