/**
  ******************************************************************************
  * @file    UART3.h
  * @author  Leander Kieweg
  * @brief   Simple polling driver for USART3 (115200 baud, 8 data bits,
  *          no parity, 2 stop bits)
  ******************************************************************************
  */
#ifndef UART3_H
#define UART3_H

#include "stm32f0xx_conf.h"
#include <stdint.h>

/* Returned by UART3_GetChar if no character was received */
#define UART_NO_RX_DATA  (-1)

/* Set up GPIO pins and USART3 */
void UART3_Initialize(void);

/* Send one character. Waits until the send register is free. */
void UART3_PutChar(uint8_t dataToSend);

/* Send a string up to the terminating 0 */
void UART3_PutStr(const char *str);

/* Read one character. Returns UART_NO_RX_DATA if nothing was received. */
int32_t UART3_GetChar(void);

#endif /* UART3_H */
