/**
  ******************************************************************************
  * @file    led.c
  * @brief   Non-blocking LED controller: soft beat flashes, breathing in a pause
  *
  *          Brightness comes from software PWM driven by the 1 ms tick.
  ******************************************************************************
  */

#include "led.h"
#include "main.h"
#include "music.h"
#include "rhythm.h"

static uint32_t flash_start;
static uint32_t flash_decay;   /* ms, 0 = no flash */
static uint32_t flash_peak;
static uint32_t breath_start;
static uint8_t breathing;
static uint8_t lit;

static void Set(uint8_t on)
{
  if (on != lit)
  {
    lit = on;
    HAL_GPIO_WritePin(ONBOARD_LED_GPIO_Port, ONBOARD_LED_Pin,
                      on ? GPIO_PIN_RESET : GPIO_PIN_SET);
  }
}

/* Flash: a short rise, then a fade that slows down towards the end */
static uint32_t FlashLevel(uint32_t now)
{
  uint32_t t = now - flash_start;

  if (t < LED_ATTACK_MS)
  {
    return flash_peak * t / LED_ATTACK_MS;
  }
  t -= LED_ATTACK_MS;
  if (t >= flash_decay)
  {
    flash_decay = 0U;
    return 0U;
  }
  uint32_t left = flash_decay - t;

  return flash_peak * left * left / (flash_decay * flash_decay);
}

/* Breathing: dark, light up, dark. The square makes it smooth */
static uint32_t BreathLevel(uint32_t now)
{
  uint32_t t = (now - breath_start) % LED_BREATH_MS;
  uint32_t half = LED_BREATH_MS / 2U;
  uint32_t ramp = (t < half) ? t : (LED_BREATH_MS - t);

  return (ramp * ramp * LED_LEVELS) / (half * half);
}

void Led_Step(uint32_t time, uint8_t step)
{
  if (Music_IsPause())
  {
    if (!breathing)
    {
      breathing = 1U;
      breath_start = time;  /* the last flash keeps fading meanwhile */
    }
    return;
  }

  breathing = 0U;

  if (!Rhythm_IsBeat(step))
  {
    return;
  }

  flash_start = time;
  flash_decay = Rhythm_IsBarStart(step) ? LED_BAR_DECAY : LED_BEAT_DECAY;
  flash_peak = Rhythm_IsBarStart(step) ? LED_BAR_PEAK : LED_BEAT_PEAK;
}

void Led_Update(uint32_t now)
{
  uint32_t level = 0U;

  if (flash_decay != 0U)
  {
    level = FlashLevel(now);
  }
  if (breathing)
  {
    uint32_t breath = BreathLevel(now);

    level = (breath > level) ? breath : level;
  }
  Set((now % LED_PWM_MS) < level);
}
