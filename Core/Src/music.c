/**
  ******************************************************************************
  * @file    music.c
  * @brief   Non-blocking music sequencer and the test melody
  ******************************************************************************
  */
#include "music.h"
#include "rhythm.h"

/* Note frequencies, Hz (A harmonic minor) */
#define REST  0U
#define F4    349U
#define GS4   415U
#define A4    440U
#define B4    494U
#define C5    523U
#define D5    587U
#define E5    659U
#define F5    698U
#define GS5   831U
#define A5    880U

#define ACC   MUSIC_ACCENT

#define ARRAY_SIZE(a)  (sizeof(a) / sizeof((a)[0]))

typedef struct
{
  const Music_Event *events;
  uint16_t count;
} Music_Fragment;

/* Each bar is 16 steps. Strong beats are loud automatically. */
static const Music_Event part_a[] =
{
  /* Am */
  {A4, 2, 0}, {C5, 2, 0}, {E5, 2, 0}, {C5, 2, 0},
  {A5, 4, 0}, {E5, 2, 0}, {C5, 2, 0},
  /* E - Am */
  {B4, 2, 0}, {E5, 2, 0}, {GS5, 2, 0}, {E5, 2, 0},
  {A5, 4, 0}, {REST, 4, 0},
};

static const Music_Event part_b[] =
{
  /* F */
  {F5, 4, 0}, {C5, 2, 0}, {A4, 2, 0},
  {F4, 2, 0}, {A4, 2, 0}, {C5, 4, 0},
  /* Dm - E */
  {D5, 3, 0}, {F5, 3, ACC}, {D5, 2, 0},  /* syncopation */
  {E5, 2, 0}, {GS4, 2, 0}, {B4, 2, 0}, {REST, 2, 0},
};

/* AABA, 8 bars = 19.2 s, then repeats */
static const Music_Fragment song[] =
{
  {part_a, ARRAY_SIZE(part_a)},
  {part_a, ARRAY_SIZE(part_a)},
  {part_b, ARRAY_SIZE(part_b)},
  {part_a, ARRAY_SIZE(part_a)},
};

static uint32_t fragment_index;  /* position of the next event */
static uint32_t event_index;
static uint8_t steps_left;       /* of the current event */
static uint32_t note_start;
static uint32_t note_length;     /* ms, 0 = already released */

void Music_Init(void)
{
  fragment_index = 0U;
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

  const Music_Event *event = &song[fragment_index].events[event_index];
  uint8_t loud = Rhythm_IsStrongBeat(step) || ((event->flags & MUSIC_ACCENT) != 0U);

  steps_left = event->steps;
  note_start = time;
  note_length = event->steps * RHYTHM_STEP_MS;
  Buzzer_PlayNote(event->frequency, loud ? BUZZER_LOUD : BUZZER_SOFT);

  event_index++;
  if (event_index >= song[fragment_index].count)
  {
    event_index = 0U;
    fragment_index = (fragment_index + 1U) % ARRAY_SIZE(song);
  }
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
