/**
  ******************************************************************************
  * @file    music.c
  * @brief   Non-blocking music sequencer for the composed bars
  ******************************************************************************
  */
#include "music.h"
#include "rhythm.h"
#include "composer.h"

static Music_Event events[COMPOSER_MAX_EVENTS];  /* current bar */
static uint8_t event_count;
static uint8_t event_index;      /* next event */
static uint8_t steps_left;       /* of the current event */
static uint32_t note_start;
static uint32_t note_length;     /* ms, 0 = already released */

void Music_Init(void)
{
  Composer_Init(COMPOSER_SEED);
  event_count = 0U;
  event_index = 0U;
  steps_left = 0U;
  note_length = 0U;
  Buzzer_Stop();
}

void Music_Step(uint32_t time, uint8_t step)
{
  if (steps_left > 0U)
  {
    steps_left--;
  }
  if (steps_left > 0U)
  {
    return;
  }

  if (event_index >= event_count)
  {
    event_count = Composer_NextBar(events);
    event_index = 0U;
  }

  const Music_Event *event = &events[event_index++];
  uint8_t loud = Rhythm_IsStrongBeat(step) || ((event->flags & MUSIC_ACCENT) != 0U);

  steps_left = event->steps;
  note_start = time;
  note_length = event->steps * RHYTHM_STEP_MS;
  Buzzer_PlayNote(event->frequency, loud ? BUZZER_LOUD : BUZZER_SOFT);
}

void Music_Update(uint32_t now)
{
  /* Unsigned subtraction stays correct when the tick counter wraps */
  if ((note_length != 0U) && (now - note_start >= note_length - MUSIC_NOTE_GAP_MS))
  {
    Buzzer_Stop();
    note_length = 0U;
  }
}
