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

#define BUFFER_SIZE 1024

static volatile uint32_t bufferSrc[BUFFER_SIZE] = {0};
static volatile uint32_t bufferDst[BUFFER_SIZE] = {0};

void MemCopyTest(void) {

    //init buffer
    for(int32_t bufIdx=0; bufIdx<BUFFER_SIZE; bufIdx++){
        bufferSrc[bufIdx] = bufIdx;
    }

    LED_On(LED3);

    for(int32_t bufIdx=0; bufIdx<BUFFER_SIZE; bufIdx++){
        bufferDst[bufIdx] = bufferSrc[bufIdx];
    }

    LED_Off(LED3);
}

/* Send a command once per button press (on the rising edge) */
static void Buttons_Poll(void)
{
    static uint32_t stateOld = 0;

    uint32_t state = Button_GetState();
    uint32_t pressedNow = state & ~stateOld;   // Buttons that were just pressed

    if (pressedNow & BUTTON_USER0_MASK) { 
        UART3_PutChar('0'); 
    }
    if (pressedNow & BUTTON_USER1_MASK) { 
        UART3_PutChar('1'); 
    }
    if (pressedNow & BUTTON_WAKEUP_MASK) { 
        UART3_PutChar('W'); 
    }

    stateOld = state;
}

/* Switch the LED that belongs to the received command */
static void Command_Execute(int32_t rx)
{
    switch (rx)
    {
        case '0': 
            LED_Toggle(LED4); break;
        case '1': 
            LED_Toggle(LED5); break;
        case 'W': 
            LED_Toggle(LED3); break;
        default:  
            break;
    }
}

int main(void)
{
    SysTick_Init();
    Button_Initialize();
    LED_Initialize();
    UART3_Initialize();

    /* Send the start text once */
    UART3_PutStr("MPT3 Hello World\r\n");

    while (1)
    {
        /* Buttons: send a command */
        Buttons_Poll();

        /* UART: receive a command */
        int32_t rx = UART3_GetChar();
        if (rx != UART_NO_RX_DATA)
        {
            Command_Execute(rx);
        }
    }
}