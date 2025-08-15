/*
 * ymodem.h
 *
 *  Created on: Aug 12, 2025
 *      Author: Dawid Brüning (né Murawski), dawid.bruening@gmx.de
 */

#ifndef INC_YMODEM_H_
#define INC_YMODEM_H_

#include "stm32c0xx_hal.h"
#include <stdint.h>

#define YMODEM_OK       0
#define YMODEM_TIMEOUT -1
#define YMODEM_ERR     -2

int YMODEM_Send(const uint8_t *data, uint32_t size, const char *filename, UART_HandleTypeDef *huart, uint8_t skip_initial_c);

#endif /* INC_YMODEM_H_ */
