/**
  ******************************************************************************
  * @file    main.c
  * @author  Leander Kieweg
  * @version V1.0
  * @date    06-Dec-2026
  * @brief   Main program: UART commands with polling
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_conf.h"
#include "sysdelay.h"
#include "board_button.h"
#include "board_led.h"
#include "UART3.h"
#include <stdbool.h>
#include <string.h>

/* Private functions ---------------------------------------------------------*/

void SysTick_Init(void)
{
    /* Tick every 1 ms. */
    SysTick_Config(SystemCoreClock / 1000);
}

void SysTick_Handler(void)
{
    SysDelay_IncTicks();
}

static char sendText[] = "Hello from DMA\r\n";

static void UartDma_Initialize(void)
{
    /* Enable DMA clock */
    RCC->AHBENR |= RCC_AHBENR_DMAEN;

    /* Disable channel before configuring */
    DMA1_Channel7->CCR = 0;

    /* Destination: USART3 transmit register */
    DMA1_Channel7->CPAR = (uint32_t)&USART3->TDR;

    /* Source: text in RAM */
    DMA1_Channel7->CMAR = (uint32_t)sendText;

    /* Number of bytes to send */
    DMA1_Channel7->CNDTR = strlen(sendText);

    /* Memory to peripheral, increment memory address, interrupt on transfer complete */
    DMA1_Channel7->CCR = DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_TCIE;

    /* Enable DMA interrupt */
    NVIC_EnableIRQ(DMA1_Channel4_5_6_7_IRQn);

    /* Let USART3 request DMA for transmit */
    USART3->CR3 |= USART_CR3_DMAT;
}

static void UartDma_Start(void)
{
    DMA1_Channel7->CCR |= DMA_CCR_EN;
}

void DMA1_Channel4_5_6_7_IRQHandler(void)
{
    if (DMA1->ISR & DMA_ISR_TCIF7)
    {
        /* Clear flag, stop channel */
        DMA1->IFCR = DMA_IFCR_CTCIF7;
        DMA1_Channel7->CCR &= ~DMA_CCR_EN;

        /* Transfer done */
        LED_On(LED5);
    }
}

int main(void)
{
    SysTick_Init();
    Button_Initialize();
    LED_Initialize();
    UART3_Initialize();
    UartDma_Initialize();

    UartDma_Start();

    while (1) {

    }
}