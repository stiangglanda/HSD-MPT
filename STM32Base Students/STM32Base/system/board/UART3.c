/**
  ******************************************************************************
  * @file    UART3.c
  * @author  Leander Kieweg
  * @brief   Simple polling driver for USART3
  ******************************************************************************
  */
#include "UART3.h"
#include "stm32f0xx_gpio.h"

#define UART3_BAUDRATE  115200U

/* Pins from the APUS schematic:
 * PD8 = FTDI_TXD = USART3_TX, PD9 = FTDI_RXD = USART3_RX, alternate function AF0 */
#define UART3_GPIO        GPIOD
#define UART3_TX_PIN      GPIO_Pin_8
#define UART3_RX_PIN      GPIO_Pin_9
#define UART3_TX_SOURCE   GPIO_PinSource8
#define UART3_RX_SOURCE   GPIO_PinSource9
#define UART3_AF          GPIO_AF_0

void UART3_Initialize(void)
{
    GPIO_InitTypeDef initStruct;

    /* 1. Clocks for the GPIO port and for USART3 */
    RCC->AHBENR  |= RCC_AHBENR_GPIODEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;

    /* 2. Both pins to alternate function mode */
    GPIO_StructInit(&initStruct);
    initStruct.GPIO_Pin   = UART3_TX_PIN | UART3_RX_PIN;
    initStruct.GPIO_Mode  = GPIO_Mode_AF;
    initStruct.GPIO_Speed = GPIO_Speed_Level_1;
    initStruct.GPIO_OType = GPIO_OType_PP;
    initStruct.GPIO_PuPd  = GPIO_PuPd_UP;   // Idle level of UART is high
    GPIO_Init(UART3_GPIO, &initStruct);

    /* 3. Choose the alternate function for each pin */
    GPIO_PinAFConfig(UART3_GPIO, UART3_TX_SOURCE, UART3_AF);
    GPIO_PinAFConfig(UART3_GPIO, UART3_RX_SOURCE, UART3_AF);

    /* 4. Make sure USART is off while configuring */
    USART3->CR1 = 0;

    /* 5. Baud rate. Oversampling by 16, so BRR = fclk / baud (rounded). */
    USART3->BRR = (SystemCoreClock + (UART3_BAUDRATE / 2U)) / UART3_BAUDRATE;

    /* 6. Frame: 8 data bits (M = 0), no parity (PCE = 0) are the reset values.
     *    2 stop bits: STOP = 10 */
    USART3->CR2 = USART_CR2_STOP_1;
    USART3->CR3 = 0;

    /* 7. Enable transmitter, receiver and the USART itself */
    USART3->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void UART3_PutChar(uint8_t dataToSend)
{
    /* Wait until TXE = 1. Worst case about 95 us. */
    while ((USART3->ISR & USART_ISR_TXE) == 0)
    {
    }

    USART3->TDR = dataToSend;
}

void UART3_PutStr(const char *str)
{
    /* Send until the terminating 0 is reached */
    while (*str != 0)
    {
        UART3_PutChar((uint8_t)*str);
        str++;
    }
}

int32_t UART3_GetChar(void)
{
    /* On overrun the receiver stops until the flag is cleared */
    if (USART3->ISR & USART_ISR_ORE)
    {
        USART3->ICR = USART_ICR_ORECF;
    }

    if (USART3->ISR & USART_ISR_RXNE)
    {
        /* Reading RDR clears RXNE */
        return (int32_t)(USART3->RDR & 0xFFU);
    }

    return UART_NO_RX_DATA;
}
