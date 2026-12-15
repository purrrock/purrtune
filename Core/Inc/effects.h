/**
  ******************************************************************************
  * @file    effects.h
  * @brief   Pitch effects inside a note: meow, glide, arpeggio, vibrato
  ******************************************************************************
  */
#ifndef __EFFECTS_H__
#define __EFFECTS_H__

#include "music.h"

/* Returns the frequency the note starts with, 0 for a rest.
 * step_ms is the length of one step while this note sounds. */
uint16_t Effects_Start(const Music_Event *event, uint32_t time, uint32_t step_ms);

/* Call from the main loop while the note sounds. Never blocks. */
void Effects_Update(uint32_t now);

#endif /* __EFFECTS_H__ */
