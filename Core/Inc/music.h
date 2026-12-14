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

#define MUSIC_BPM             100U
#define MUSIC_STEP_MS         (60000U / MUSIC_BPM / 4U)  /* one 1/16 = 150 ms */
#define MUSIC_STEPS_PER_BAR   16U
#define MUSIC_NOTE_GAP_MS     20U  /* silence at the end of each note */

typedef struct
{
  uint16_t frequency;    /* Hz, 0 = rest */
  uint8_t steps;         /* duration in 1/16 steps, at least 1 */
  Buzzer_Volume volume;
} Music_Event;

/* Start the sequence from the beginning. Call after Buzzer_Init(). */
void Music_Init(void);

/* Call from the main loop as often as possible. Never blocks. */
void Music_Update(void);

#ifdef __cplusplus
}
#endif

#endif /* __MUSIC_H__ */
