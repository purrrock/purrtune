/**
  ******************************************************************************
  * @file    effects.h
  * @brief   Pitch effects inside a note: glide, arpeggio, vibrato
  ******************************************************************************
  */
#ifndef __EFFECTS_H__
#define __EFFECTS_H__

#include "music.h"

/* On a piezo emitter vibrato and the fast arpeggio (25 notes per second) can
 * sound like a rattle. Both are off; set to 1U to try one of them. */
#define EFFECT_VIBRATO   0U
#define EFFECT_ARPEGGIO  0U

/* Returns the frequency the note starts with, 0 for a rest */
uint16_t Effects_Start(const Music_Event *event, uint32_t time);

/* Call from the main loop while the note sounds. Never blocks. */
void Effects_Update(uint32_t now);

#endif /* __EFFECTS_H__ */
