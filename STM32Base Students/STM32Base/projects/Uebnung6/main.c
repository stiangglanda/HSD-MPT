/**
  ******************************************************************************
  * @file    main.c 
  * @author  Leander Kieweg
  * @version V1.0
  * @date    22-Nov-2026
  * @brief   Main program
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_conf.h"
#include "sysdelay.h"
#include "board_button.h"
#include "board_led.h"
#include <stdbool.h>

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
#define TIM3_TICK_HZ   24000U   // Counter frequency of TIM3 (24 kHz)
#define BLINK_FREQ_HZ  5U       // Desired blink frequency (5 Hz)

/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Initialize the SysTick timer.
  * @param  None
  * @retval None
  */
void SysTick_Init(void) 
{
    /* Tick every 1 ms. */
    SysTick_Config(SystemCoreClock / 1000);
}

/**
  * @brief  SysTick interrupt handler.
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
    SysDelay_IncTicks();
}

void UART3_Initialize(void)
{
    // GPIO setup, AF, clk, ...
    // BRR, CR,
}

void UART3_PutChar(uint8_t dataToSend){
    // check TXE - wait till TXE == 1
    // worst case: 95µs delay (=115kBoud x 11 bit)
    // about 500 µC cykles
    while(TXE == 0){

    }

    USART3->TDR = dataToSend;
}

void UART3_PutStr(char *str){
    while(*str != 0){
        UART3_PutChar(*str);
        str++;
    }
}

int32_t UART3_GetChar(void){
    //check RXNE
    if(RXNE == 1){
        //we recive a char
        return USART3->RDR;
    }

    return UART_NO_RX_DATA;
}

// EXTI0_1 interrupt handler for USER0 (PD0) and USER1 (PD1).
void EXTI0_1_IRQHandler(void)
{
    if (EXTI->PR & GPIO_Pin_0)
    {
        // Clear pending flag for line 0
        EXTI->PR = GPIO_Pin_0;

        LED_Toggle(LED4);

        // Start blinking on LED3
        TIM3->CNT = 0;
        TIM3->CR1 |= TIM_CR1_CEN;
    }

    if (EXTI->PR & GPIO_Pin_1)
    {
        // Clear pending flag for line 1
        EXTI->PR = GPIO_Pin_1;

        LED_Toggle(LED5);

        // Stop blinking and turn LED3 off
        TIM3->CR1 &= ~TIM_CR1_CEN;
        LED_Off(LED3);
    }
}

// Initialize EXTI interrupts for USER0 (PD0) and USER1 (PD1)
void EXTI_Initialize(void) 
{
    // Activate clock for SYSCFG to configure external interrupts
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    // Configure EXTI0 and EXTI1 in SYSCFG to use PD0 and PD1
    SYSCFG->EXTICR[0] &= ~(SYSCFG_EXTICR1_EXTI0 | SYSCFG_EXTICR1_EXTI1);
    SYSCFG->EXTICR[0] |= (SYSCFG_EXTICR1_EXTI0_PD | SYSCFG_EXTICR1_EXTI1_PD);
  
    // Enable interrupt mask for line 0 and line 1
    EXTI->IMR |= GPIO_Pin_0 | GPIO_Pin_1;

    // Configure trigger on rising edge
    EXTI->RTSR |= GPIO_Pin_0 | GPIO_Pin_1;

    // Clear pending flags before enabling NVIC
    EXTI->PR = GPIO_Pin_0 | GPIO_Pin_1;

    // Enable EXTI0_1_IRQn in NVIC
    NVIC_EnableIRQ(EXTI0_1_IRQn);
} 

// TIM3 interrupt handler for 5 Hz blinking on LED3
void TIM3_IRQHandler(void)
{
    if (TIM3->SR & TIM_SR_UIF)
    {
        // Clear update interrupt flag
        TIM3->SR &= ~TIM_SR_UIF;

        // Toggle LED3 (every 100 ms -> 5 Hz blink frequency)
        LED_Toggle(LED3);
    }
}

// Initialize TIM3 for update interrupts at 2 * BLINK_FREQ_HZ (10 Hz)
void TIM3_Initialize(void)
{
    // Enable TIM3 clock
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    // Stop timer during configuration
    TIM3->CR1 &= ~TIM_CR1_CEN;

    // 48 MHz / 24 kHz - 1 = 1999
    TIM3->PSC = (SystemCoreClock / TIM3_TICK_HZ) - 1;

    // 5 Hz blink = 10 Hz toggle rate -> 24000 / 10 - 1 = 2399
    TIM3->ARR = (TIM3_TICK_HZ / (2U * BLINK_FREQ_HZ)) - 1;

    TIM3->CNT = 0;
    TIM3->EGR |= TIM_EGR_UG;        // Load PSC and ARR immediately
    TIM3->SR &= ~TIM_SR_UIF;        // Clear update flag caused by UG

    TIM3->DIER |= TIM_DIER_UIE;     // Enable update interrupt
    NVIC_EnableIRQ(TIM3_IRQn);      // Enable TIM3 interrupt in NVIC
}

/**
  * @brief  Main program
  * @param  None
  * @retval None
  */
int main(void)
{
    SysTick_Init();
    Button_Initialize();
    LED_Initialize();
    EXTI_Initialize();
    TIM3_Initialize();

    while (1)
    {
        // Everything is handled by EXTI and TIM3 interrupts
    }
}