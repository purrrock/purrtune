/**
  ******************************************************************************
  * @file    led.h
  * @brief   On-board LED (PC13, active low): beat flashes, breathing in a pause
  ******************************************************************************
  */
#ifndef __LED_H__
#define __LED_H__

#include <stdint.h>
#include "rhythm.h"

#define LED_BEAT_MS  40U   /* every quarter */
#define LED_BAR_MS   120U  /* first beat of a bar */

/* Breathing during a pause: one cycle per nominal bar, so whole cycles fit */
#define LED_BREATH_MS  (RHYTHM_STEPS_PER_BAR * RHYTHM_STEP_MS)
#define LED_PWM_MS     10U           /* software PWM period, ms */
#define LED_LEVELS     10U           /* brightness steps, 1 ms each */

/* Call at the beginning of every step, after Music_Step(): flashes on quarter
   beats, switches to breathing while the music pauses */
void Led_Step(uint32_t time, uint8_t step);

/* Call from the main loop: ends the flash. Never blocks. */
void Led_Update(uint32_t now);

#endif /* __LED_H__ */
