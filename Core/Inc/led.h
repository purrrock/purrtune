/**
  ******************************************************************************
  * @file    led.h
  * @brief   Beat indication on the on-board LED (PC13, active low)
  ******************************************************************************
  */
#ifndef __LED_H__
#define __LED_H__

#include <stdint.h>

#define LED_BEAT_MS  40U   /* every quarter */
#define LED_BAR_MS   120U  /* first beat of a bar */

/* Call at the beginning of every step, flashes on quarter beats */
void Led_Step(uint32_t time, uint8_t step);

/* Call from the main loop: ends the flash. Never blocks. */
void Led_Update(uint32_t now);

#endif /* __LED_H__ */
