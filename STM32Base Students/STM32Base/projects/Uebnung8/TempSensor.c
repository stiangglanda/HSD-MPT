/**
  * @file    TempSensor.c
  * @author  Leander Kieweg
  * @brief   Interner Temperatursensor des STM32F072
  */
#include "stm32f0xx_conf.h"
#include "TempSensor.h"

/* Werkskalibrierung, gemessen bei VDDA = 3,3 V */
#define TEMP_CAL1     (*(const uint16_t *)0x1FFFF7B8)  /* Sensor bei 30 Grad  */
#define TEMP_CAL2     (*(const uint16_t *)0x1FFFF7C2)  /* Sensor bei 110 Grad */
#define TEMP_VREFCAL  (*(const uint16_t *)0x1FFFF7BA)  /* interne Referenz    */

#define CH_TEMP   16u
#define CH_VREF   17u
#define SAMPLES   16u
#define TIMEOUT   100000u

/* Wartet, bis ein Bit im Register den gewünschten Zustand hat */
static bool WaitFor(volatile uint32_t *reg, uint32_t mask, bool set)
{
    uint32_t count = TIMEOUT;

    while (((*reg & mask) != 0) != set) {
        if (--count == 0) {
            return false;
        }
    }
    return true;
}

/* Misst einen Kanal mehrmals und bildet den Mittelwert */
static bool ReadChannel(uint32_t channel, uint32_t *value)
{
    uint32_t sum = 0;

    ADC1->CHSELR = 1u << channel;

    for (uint32_t i = 0; i < SAMPLES; i++) {
        ADC1->CR |= ADC_CR_ADSTART;               /* Wandlung starten */
        if (!WaitFor(&ADC1->ISR, ADC_ISR_EOC, true)) {
            return false;
        }
        sum += ADC1->DR;                          /* Lesen löscht EOC */
    }

    *value = sum / SAMPLES;
    return true;
}

bool TempSensor_Initialize(void)
{
    uint32_t count = TIMEOUT;

    RCC->APB2ENR |= RCC_APB2ENR_ADCEN;            /* Takt für den ADC */

    RCC->CR2 |= RCC_CR2_HSI14ON;                  /* 14 MHz ADC-Takt */
    if (!WaitFor(&RCC->CR2, RCC_CR2_HSI14RDY, true)) {
        return false;
    }

    /* Kalibrieren, der ADC ist dabei noch aus */
    ADC1->CR |= ADC_CR_ADCAL;
    if (!WaitFor(&ADC1->CR, ADC_CR_ADCAL, false)) {
        return false;
    }

    /* Einschalten. Direkt nach der Kalibrierung kann ADEN ignoriert
       werden, daher wird es wiederholt gesetzt. */
    ADC1->ISR = ADC_ISR_ADRDY;
    while ((ADC1->ISR & ADC_ISR_ADRDY) == 0) {
        ADC1->CR |= ADC_CR_ADEN;
        if (--count == 0) {
            return false;
        }
    }

    ADC1->SMPR = 7u;                              /* 239,5 Takte Abtastzeit */
    ADC->CCR |= ADC_CCR_TSEN | ADC_CCR_VREFEN;    /* Sensor und Referenz ein */

    return true;
}

bool TempSensor_Read(int32_t *temperature)
{
    uint32_t temp;
    uint32_t vref;

    if (!ReadChannel(CH_TEMP, &temp) || !ReadChannel(CH_VREF, &vref) || vref == 0) {
        return false;
    }

    /* Messwert auf 3,3 V umrechnen */
    int32_t temp33 = (int32_t)(temp * TEMP_VREFCAL / vref);

    /* Gerade durch die beiden Kalibrierpunkte */
    *temperature = (temp33 - TEMP_CAL1) * (110 - 30)
                   / (TEMP_CAL2 - TEMP_CAL1) + 30;

    return true;
}