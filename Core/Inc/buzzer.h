/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    buzzer.h
  * @brief   This file contains API for frequency generation using PWM on TIM1_CH1
  ******************************************************************************
  * @attention
  *
  * @note    See buzzer.c for the timer setup and frequency formula
  *
  ******************************************************************************/
/* USER CODE END Header */

#ifndef __BUZZER_H__
#define __BUZZER_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Exported constants --------------------------------------------------------*/
#define BUZZER_MIN_FREQUENCY  16   /* ARR must fit in 16 bits at 1 MHz */
#define BUZZER_MAX_FREQUENCY 5000 /* Maximum frequency ~5000 Hz */

/* Exported types ------------------------------------------------------------*/
typedef enum
{
  BUZZER_SOFT = 0,  /* only PA8 switches, PB13 is held low */
  BUZZER_LOUD       /* PA8 and PB13 switch in antiphase */
} Buzzer_Volume;

/* Exported functions prototypes ---------------------------------------------*/
void Buzzer_Init(void);
void Buzzer_PlayNote(uint32_t frequency, Buzzer_Volume volume);
void Buzzer_Stop(void);
void Buzzer_SetFrequency(uint32_t frequency);

#ifdef __cplusplus
}
#endif

#endif /* __BUZZER_H__ */
