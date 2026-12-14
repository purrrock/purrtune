/**
  ******************************************************************************
  * @file    led.c
  * @brief   Non-blocking LED controller
  ******************************************************************************
  */
#include "led.h"
#include "main.h"
#include "rhythm.h"

static uint32_t flash_start;
static uint32_t flash_length;  /* 0 = LED is off */

void Led_Step(uint32_t time, uint8_t step)
{
  if (!Rhythm_IsBeat(step))
  {
    return;
  }

  flash_start = time;
  flash_length = Rhythm_IsBarStart(step) ? LED_BAR_MS : LED_BEAT_MS;
  HAL_GPIO_WritePin(ONBOARD_LED_GPIO_Port, ONBOARD_LED_Pin, GPIO_PIN_RESET);
}

void Led_Update(uint32_t now)
{
  if ((flash_length != 0U) && (now - flash_start >= flash_length))
  {
    HAL_GPIO_WritePin(ONBOARD_LED_GPIO_Port, ONBOARD_LED_Pin, GPIO_PIN_SET);
    flash_length = 0U;
  }
}
