/**
  ******************************************************************************
  * @file    music.c
  * @brief   Non-blocking music sequencer and the stage 3 test melody
  ******************************************************************************
  */
#include "music.h"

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

#define LOUD  BUZZER_LOUD
#define SOFT  BUZZER_SOFT

#define ARRAY_SIZE(a)  (sizeof(a) / sizeof((a)[0]))

typedef struct
{
  const Music_Event *events;
  uint16_t count;
} Music_Fragment;

/* Each bar is 16 steps; strong beats are loud */
static const Music_Event part_a[] =
{
  /* Am */
  {A4, 2, LOUD}, {C5, 2, SOFT}, {E5, 2, SOFT}, {C5, 2, SOFT},
  {A5, 4, LOUD}, {E5, 2, SOFT}, {C5, 2, SOFT},
  /* E - Am */
  {B4, 2, LOUD}, {E5, 2, SOFT}, {GS5, 2, SOFT}, {E5, 2, SOFT},
  {A5, 4, LOUD}, {REST, 4, SOFT},
};

static const Music_Event part_b[] =
{
  /* F */
  {F5, 4, LOUD}, {C5, 2, SOFT}, {A4, 2, SOFT},
  {F4, 2, LOUD}, {A4, 2, SOFT}, {C5, 4, SOFT},
  /* Dm - E */
  {D5, 2, LOUD}, {F5, 2, SOFT}, {D5, 2, SOFT}, {A4, 2, SOFT},
  {E5, 2, LOUD}, {GS4, 2, SOFT}, {B4, 2, SOFT}, {REST, 2, SOFT},
};

/* AABA, 8 bars = 19.2 s, then repeats */
static const Music_Fragment song[] =
{
  {part_a, ARRAY_SIZE(part_a)},
  {part_a, ARRAY_SIZE(part_a)},
  {part_b, ARRAY_SIZE(part_b)},
  {part_a, ARRAY_SIZE(part_a)},
};

static uint32_t fragment_index;
static uint32_t event_index;
static uint32_t event_start;
static uint32_t event_length;  /* ms */
static uint8_t released;

static void StartEvent(uint32_t start)
{
  const Music_Event *event = &song[fragment_index].events[event_index];

  event_start = start;
  event_length = event->steps * MUSIC_STEP_MS;
  released = 0U;
  Buzzer_PlayNote(event->frequency, event->volume);
}

void Music_Init(void)
{
  fragment_index = 0U;
  event_index = 0U;
  StartEvent(HAL_GetTick());
}

void Music_Update(void)
{
  /* Unsigned subtraction stays correct when the tick counter wraps */
  uint32_t elapsed = HAL_GetTick() - event_start;

  if ((released == 0U) && (elapsed >= event_length - MUSIC_NOTE_GAP_MS))
  {
    Buzzer_Stop();
    released = 1U;
  }

  if (elapsed < event_length)
  {
    return;
  }

  event_index++;
  if (event_index >= song[fragment_index].count)
  {
    event_index = 0U;
    fragment_index = (fragment_index + 1U) % ARRAY_SIZE(song);
  }

  /* Count from the planned end, not from now, so the tempo does not drift */
  StartEvent(event_start + event_length);
}
