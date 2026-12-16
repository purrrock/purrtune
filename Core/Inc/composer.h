/**
  ******************************************************************************
  * @file    composer.h
  * @brief   Rule-based melody generator, A harmonic minor, AABA form
  ******************************************************************************
  */
#ifndef __COMPOSER_H__
#define __COMPOSER_H__

#include "music.h"

#define COMPOSER_SEED           0x50555252U  /* any non-zero value */
#define COMPOSER_OCTAVE_SHIFT   0U           /* 0: A3-A5, 1: A4-A6 */
#define COMPOSER_MAX_EVENTS     8U           /* per bar */

/* What the last bar returned by Composer_NextBar() is. Used by the trace. */
typedef struct
{
  const char *section;     /* "A1", "A2", "B", "A3", "END1", "END2", "PAUSE" */
  const char *chord;       /* "Am", "F", "Dm", "E" or "" */
  uint8_t bar;             /* 1..4 inside a part, 0 outside */
  uint8_t new_composition; /* 1 for the first bar of a composition */
  uint8_t tempo_pct;       /* step length of the composition, % */
  uint8_t density;         /* 0..2 */
  uint8_t prog_a;
  uint8_t prog_b;
  uint8_t long_ending;
} Composer_Info;

void Composer_Init(uint32_t seed);

const Composer_Info *Composer_GetInfo(void);

/* Fill one bar (16 steps) and return the number of events */
uint8_t Composer_NextBar(Music_Event *events);

#endif /* __COMPOSER_H__ */
