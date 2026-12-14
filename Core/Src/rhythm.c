/**
  ******************************************************************************
  * @file    rhythm.c
  * @brief   4/4 step clock
  ******************************************************************************
  */
#include "rhythm.h"

static uint32_t step_time;
static uint8_t step;
static uint8_t first_pending;

void Rhythm_Start(uint32_t now)
{
  step_time = now;
  step = 0U;
  first_pending = 1U;
}

uint8_t Rhythm_Update(uint32_t now)
{
  if (first_pending != 0U)
  {
    first_pending = 0U;
    return 1U;
  }

  if (now - step_time < RHYTHM_STEP_MS)
  {
    return 0U;
  }

  /* Count from the planned time, not from now, so the tempo does not drift */
  step_time += RHYTHM_STEP_MS;
  step = (step + 1U) % RHYTHM_STEPS_PER_BAR;
  return 1U;
}

uint8_t Rhythm_GetStep(void)
{
  return step;
}

uint32_t Rhythm_GetStepTime(void)
{
  return step_time;
}
