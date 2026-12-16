/**
  ******************************************************************************
  * @file    led.h
  * @brief   On-board LED (PC13, active low): soft beat flashes, breathing in a pause
  ******************************************************************************
  */
#ifndef __LED_H__
#define __LED_H__

#include <stdint.h>
#include "rhythm.h"

/* Brightness is software PWM with a 1 ms tick: 12 levels at about 83 Hz */
#define LED_PWM_MS       12U
#define LED_LEVELS       12U

/* A beat flash rises quickly, then fades out smoothly */
#define LED_ATTACK_MS    60U
#define LED_BEAT_DECAY   240U  /* ms, quarter beats */
#define LED_BEAT_PEAK    7U    /* brightness of a quarter beat */
#define LED_BAR_DECAY    400U  /* ms, first beat of a bar */
#define LED_BAR_PEAK     LED_LEVELS

/* Breathing during a pause: one cycle per nominal bar, so whole cycles fit */
#define LED_BREATH_MS    (RHYTHM_STEPS_PER_BAR * RHYTHM_STEP_MS)

/* Call at the beginning of every step, after Music_Step(): starts a flash on
   quarter beats, switches to breathing while the music pauses */
void Led_Step(uint32_t time, uint8_t step);

/* Call from the main loop: updates the brightness. Never blocks. */
void Led_Update(uint32_t now);

#endif /* __LED_H__ */
