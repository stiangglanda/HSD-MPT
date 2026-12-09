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
#define REPEAT_COUNT 20000

static volatile uint32_t bufferSrc[BUFFER_SIZE] = {0};
static volatile uint32_t bufferDst[BUFFER_SIZE] = {0};

void MemCopyTest(void) {

    //init buffer
    for(int32_t bufIdx=0; bufIdx<BUFFER_SIZE; bufIdx++){
        bufferSrc[bufIdx] = bufIdx;
    }

    //do "normal" copy using loop appr. 17,4sec
    LED_On(LED3);

    for(int32_t repeatCount=0; repeatCount<REPEAT_COUNT; repeatCount++){
        for(int32_t bufIdx=0; bufIdx<BUFFER_SIZE; bufIdx++){
            bufferDst[bufIdx] = bufferSrc[bufIdx];
        }
    }

    LED_Off(LED3);

    //copy with DMA -> 2.8sec

    //clear destination buffer
    for(int32_t bufIdx=0; bufIdx<BUFFER_SIZE; bufIdx++){
        bufferDst[bufIdx] = 0;
    }

    LED_On(LED4);

    //enable DMA clock
    RCC->AHBENR |= RCC_AHBENR_DMAEN;

    //configure DMA: enable mem to mem mode, memory data width 32bit, peripheral data width 32bit, enable mem increment, enable periph. inc, read from memory
    DMA1_Channel1->CCR = DMA_CCR_MEM2MEM | DMA_CCR_MSIZE_1 | DMA_CCR_PSIZE_1 | DMA_CCR_PINC | DMA_CCR_DIR;

    for(int32_t repeatCount=0; repeatCount<REPEAT_COUNT; repeatCount++){
        // disable DMA channel and wait until it has stopped
        DMA1_Channel1->CCR &= ~(DMA_CCR_EN);
        while(DMA1_Channel1->CCR & DMA_CCR_EN){
        }

        // memory adress: read from bufferSrc
        DMA1_Channel1->CMAR = (uint32_t)bufferSrc;
        //pheripheral adress: write to bufferDst
        DMA1_Channel1->CPAR = (uint32_t)bufferDst;
        //set number of words to transmit
        DMA1_Channel1->CNDTR = BUFFER_SIZE;

        //enable DMA-> starts transfer in mem2mem
        DMA1_Channel1->CCR |= DMA_CCR_EN;

        //wait till transfer completed
        while(DMA1->ISR & DMA_ISR_TCIF1 == 0){

        }
        //delete transfer interrupt complete flag
        DMA1->IFCR |= DMA_IFCR_CTCIF1;
    }

    LED_Off(LED4);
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