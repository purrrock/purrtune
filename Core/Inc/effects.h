/**
  ******************************************************************************
  * @file    effects.h
  * @brief   Pitch effects inside a note: glide, arpeggio, vibrato
  ******************************************************************************
  */
#ifndef __EFFECTS_H__
#define __EFFECTS_H__

#include "music.h"

#define EFFECT_VIBRATO   1U

/* On a piezo emitter fast arpeggio (25 notes per second) can
 * sound like a rattle. It off; set to 1U to try them. */
#define EFFECT_ARPEGGIO  0U

/* Returns the frequency the note starts with, 0 for a rest */
uint16_t Effects_Start(const Music_Event *event, uint32_t time);

/* Call from the main loop while the note sounds. Never blocks. */
void Effects_Update(uint32_t now);

#endif /* __EFFECTS_H__ */
