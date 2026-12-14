/**
  ******************************************************************************
  * @file    music.h
  * @brief   Non-blocking music sequencer
  ******************************************************************************
  */
#ifndef __MUSIC_H__
#define __MUSIC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "buzzer.h"

#define MUSIC_NOTE_GAP_MS     20U  /* silence at the end of each note */

/* Play loud even off a strong beat (syncopation) */
#define MUSIC_ACCENT          0x01U

typedef struct
{
  uint16_t frequency;    /* Hz, 0 = rest */
  uint8_t steps;         /* duration in 1/16 steps, at least 1 */
  uint8_t flags;         /* MUSIC_ACCENT or 0 */
} Music_Event;

/* Reset the sequence to the beginning */
void Music_Init(void);

/* Call at the beginning of every 1/16 step: switches to the next event */
void Music_Step(uint32_t time, uint8_t step);

/* Call from the main loop: ends notes before the next one. Never blocks. */
void Music_Update(uint32_t now);

#ifdef __cplusplus
}
#endif

#endif /* __MUSIC_H__ */
