/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    buzzer.h
  * @brief   This file contains API for frequency generation using PWM on TIM1_CH1
  ******************************************************************************
  * @attention
  *
  * @note    Uses TIM1 upcounter mode with internal clock (72MHz)
  *          Prescaler = 71, Counter Period = 2271
  *          Effective counter frequency = 1 MHz
  *          Frequency = (Counter_Freq / ARR) / 2 for 50% duty cycle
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
#define BUZZER_MIN_FREQUENCY  5    /* Minimum audible frequency ~5 Hz */
#define BUZZER_MAX_FREQUENCY 5000 /* Maximum frequency ~5000 Hz */

/* Exported types ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
void Buzzer_Init(void);
void Buzzer_PlayNote(uint32_t frequency);
void Buzzer_Stop(void);
void Buzzer_SetFrequency(uint32_t frequency);

#ifdef __cplusplus
}
#endif

#endif /* __BUZZER_H__ */
