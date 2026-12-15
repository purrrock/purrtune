/**
  ******************************************************************************
  * @file    led.c
  * @brief   Non-blocking LED controller: beat flashes, breathing in a pause
  *
  *          The breathing is software PWM with a 1 ms tick: 10 levels at 100 Hz.
  ******************************************************************************
  */

#include "led.h"
#include "main.h"
#include "music.h"
#include "rhythm.h"

static uint32_t flash_start;
static uint32_t flash_length;  /* 0 = LED is off */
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

/* Brightness 0..LED_LEVELS: dark, light up, dark. The square makes it smooth */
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
      breath_start = time;
      flash_length = 0U;
      Set(0U);
    }
    return;
  }

  if (breathing)
  {
    breathing = 0U;
    Set(0U);
  }

  if (!Rhythm_IsBeat(step))
  {
    return;
  }

  flash_start = time;
  flash_length = Rhythm_IsBarStart(step) ? LED_BAR_MS : LED_BEAT_MS;
  Set(1U);
}

void Led_Update(uint32_t now)
{
  if (breathing)
  {
    Set((now % LED_PWM_MS) < BreathLevel(now));
    return;
  }

  if ((flash_length != 0U) && (now - flash_start >= flash_length))
  {
    Set(0U);
    flash_length = 0U;
  }
}
