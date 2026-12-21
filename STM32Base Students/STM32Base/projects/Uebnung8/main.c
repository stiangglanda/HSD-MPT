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

/* LED6 ist die RGB-LED, im Schaltplan als LED2 bezeichnet.
   Gemeinsame Anode an VDD: ein Pin mit Pegel 0 schaltet die Farbe ein. */
#define LED6_PORT        GPIOC
#define LED6_CLOCK       RCC_AHBENR_GPIOCEN
#define LED6_RED         (1u << 6)        /* PC6 */
#define LED6_GREEN       (1u << 7)        /* PC7 */
#define LED6_BLUE        (1u << 8)        /* PC8 */
#define LED6_ALL         (LED6_RED | LED6_GREEN | LED6_BLUE)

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

/* Nur die übergebene Farbe leuchtet, 0 schaltet alles aus */
static void Led6_Set(uint32_t color)
{
    /* untere Hälfte setzt den Pin (aus), obere löscht ihn (an) */
    LED6_PORT->BSRR = (LED6_ALL & ~color) | (color << 16);
}

/* PC6 bis PC8 als Ausgang einstellen */
static void Led6_Initialize(void)
{
    RCC->AHBENR |= LED6_CLOCK;
    Led6_Set(0);                                  /* vorher auf "aus" */

    for (uint32_t pin = 6; pin <= 8; pin++) {
        LED6_PORT->MODER &= ~(3u << (2 * pin));
        LED6_PORT->MODER |= 1u << (2 * pin);
    }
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