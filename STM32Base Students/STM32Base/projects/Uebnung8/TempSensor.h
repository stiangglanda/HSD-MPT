/**
  * @file    TempSensor.h
  * @author  Leander Kieweg
  * @brief   Interner Temperatursensor des STM32F072
  */
#ifndef TEMPSENSOR_H
#define TEMPSENSOR_H

#include <stdbool.h>
#include <stdint.h>

/* ADC und Sensor einschalten. false bei Timeout. */
bool TempSensor_Initialize(void);

/* Temperatur in ganzen Grad Celsius lesen. false bei Timeout. */
bool TempSensor_Read(int32_t *temperature);

#endif