/**
  ******************************************************************************
  * @file    main.c
  * @author  Leander Kieweg
  * @version V1.0
  * @date    21-Dec-2026
  * @brief   Übung 8: Temperaturanzeige mit LED3-LED6
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_conf.h"
#include "board_led.h"
#include "TempSensor.h"

/* LED6 (RGB): LAUT SCHALTPLAN ANPASSEN. Pin 0 = noch nicht eingetragen. */
#define LED6_PORT        GPIOC
#define LED6_CLOCK       RCC_AHBENR_GPIOCEN
#define LED6_RED         0u               /* z.B. GPIO_Pin_x */
#define LED6_GREEN       0u
#define LED6_BLUE        0u
#define LED6_ACTIVE_LOW  0                /* 1: LED leuchtet bei Pegel 0 */

#define TEMP_MIN         20
#define TEMP_MAX         27
#define PERIOD_MS        500u

static volatile uint32_t msTicks = 0;

void SysTick_Handler(void)
{
    msTicks++;
}

static void Delay_ms(uint32_t ms)
{
    uint32_t start = msTicks;

    while (msTicks - start < ms) {
    }
}

/* Alle Pins der Maske als Ausgang einstellen */
static void Led6_Initialize(void)
{
    uint32_t pins = LED6_RED | LED6_GREEN | LED6_BLUE;

    RCC->AHBENR |= LED6_CLOCK;

    for (uint32_t i = 0; i < 16; i++) {
        if (pins & (1u << i)) {
            LED6_PORT->MODER &= ~(3u << (2 * i));
            LED6_PORT->MODER |= 1u << (2 * i);
        }
    }
}

/* Nur die übergebene Farbe leuchtet, 0 schaltet alles aus */
static void Led6_Set(uint32_t color)
{
    uint32_t on = color;
    uint32_t off = (LED6_RED | LED6_GREEN | LED6_BLUE) & ~color;

#if LED6_ACTIVE_LOW
    LED6_PORT->BSRR = off | (on << 16);
#else
    LED6_PORT->BSRR = on | (off << 16);
#endif
}

/* Zeigt value (0 bis 7) binär an, LED3 ist das niederwertigste Bit */
static void ShowBinary(uint32_t value)
{
    if (value & 1u) { LED_On(LED3); } else { LED_Off(LED3); }
    if (value & 2u) { LED_On(LED4); } else { LED_Off(LED4); }
    if (value & 4u) { LED_On(LED5); } else { LED_Off(LED5); }
}

static void ShowTemperature(int32_t temperature)
{
    if (temperature < TEMP_MIN) {
        ShowBinary(0);
        Led6_Set(LED6_BLUE);
    } else if (temperature > TEMP_MAX) {
        ShowBinary(7);
        Led6_Set(LED6_RED);
    } else {
        ShowBinary((uint32_t)(temperature - TEMP_MIN));
        Led6_Set(LED6_GREEN);
    }
}

int main(void)
{
    int32_t temperature;

    SysTick_Config(SystemCoreClock / 1000);       /* 1 ms Takt */
    LED_Initialize();
    Led6_Initialize();
    Led6_Set(0);

    bool ready = TempSensor_Initialize();
    Delay_ms(1);                                  /* Anlaufzeit des Sensors */

    while (1) {
        if (ready && TempSensor_Read(&temperature)) {
            ShowTemperature(temperature);
        } else {
            ShowBinary(0);                        /* Fehler: alles aus */
            Led6_Set(0);
        }
        Delay_ms(PERIOD_MS);
    }
}