/**
  ******************************************************************************
  * @file    effects.c
  * @brief   Non-blocking pitch effects, integer arithmetic only
  ******************************************************************************
  */
#include "effects.h"
#include "rhythm.h"

#define GLIDE_MS          60U
#define ARPEGGIO_MS       40U
#define VIBRATO_MIN_STEPS 6U    /* only long notes */
#define VIBRATO_DELAY_MS  200U
#define VIBRATO_PERIOD_MS 160U  /* about 6 Hz */
#define VIBRATO_DIVIDER   2600  /* depth about 1.5 % */

static Music_Event note;
static uint32_t start_time;
static uint32_t step_length;  /* ms */
static uint16_t previous;  /* last pitch, start of a glide */

/* Straight line from a to b, t = 0..length */
static uint16_t Slide(uint32_t a, uint32_t b, uint32_t t, uint32_t length)
{
  return (uint16_t)((int32_t)a +
                    ((int32_t)b - (int32_t)a) * (int32_t)t / (int32_t)length);
}

static uint16_t Pitch(uint32_t t)
{
  uint32_t f = note.frequency;
  uint32_t length = note.steps * step_length;

  if ((note.flags & MUSIC_MEOW) != 0U)
  {
    /* "me-" goes up, "-ow" comes down slowly */
    uint32_t rise = length / 3U;

    if (t < rise)
    {
      return Slide(f * 6U / 5U, f * 2U, t, rise);
    }
    if (t < length)
    {
      return Slide(f * 2U, f * 13U / 10U, t - rise, length - rise);
    }
    return (uint16_t)(f * 13U / 10U);
  }
  if (((note.flags & MUSIC_GLIDE) != 0U) && (previous != 0U) && (t < GLIDE_MS))
  {
    return Slide(previous, f, t, GLIDE_MS);
  }
  if ((note.flags & MUSIC_ARPEGGIO) != 0U)
  {
    uint32_t index = (t / ARPEGGIO_MS) % 3U;

    return (index == 0U) ? note.frequency : note.arpeggio[index - 1U];
  }
  if ((note.steps >= VIBRATO_MIN_STEPS) && (t >= VIBRATO_DELAY_MS))
  {
    int32_t phase = (int32_t)((t - VIBRATO_DELAY_MS) % VIBRATO_PERIOD_MS);
    int32_t half = (int32_t)(VIBRATO_PERIOD_MS / 2U);
    /* Triangle wave -40..40 */
    int32_t wave = (phase < half) ? (phase - half / 2) : (half + half / 2 - phase);

    return (uint16_t)((int32_t)f + (int32_t)f * wave / VIBRATO_DIVIDER);
  }
  return note.frequency;
}

uint16_t Effects_Start(const Music_Event *event, uint32_t time, uint32_t step_ms)
{
  if (note.frequency != 0U)
  {
    previous = note.frequency;
  }
  note = *event;
  start_time = time;
  step_length = step_ms;

  return (note.frequency == 0U) ? 0U : Pitch(0U);
}

void Effects_Update(uint32_t now)
{
  if (note.frequency != 0U)
  {
    Buzzer_SetFrequency(Pitch(now - start_time));
  }
}
