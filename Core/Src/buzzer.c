/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    buzzer.c
  * @brief   PWM audio generation using TIM1_CH1 (PA8) and CH1N (PB13)
  *
  * @note    f_pwm = F_counter / (ARR + 1), 50% duty: CCR1 = (ARR + 1) / 2
  *          F_counter is read from the actual clock and prescaler settings.
  *          ARR preload must be enabled for TIM1 in CubeMX.
  *          The piezo is connected between PA8 and PB13. CubeMX must enable
  *          CH1N and OSSR, so that a disabled CH1N is driven low, not floating.
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "buzzer.h"
#include "tim.h"

/* Private variables ---------------------------------------------------------*/
static uint32_t counter_hz;

/* Private functions ---------------------------------------------------------*/

/* Set period and 50% duty, clamping the frequency to the supported range */
static void SetPeriod(uint32_t frequency)
{
  if (frequency < BUZZER_MIN_FREQUENCY)
  {
    frequency = BUZZER_MIN_FREQUENCY;
  }
  else if (frequency > BUZZER_MAX_FREQUENCY)
  {
    frequency = BUZZER_MAX_FREQUENCY;
  }

  /* Period in counter ticks, rounded to the nearest */
  uint32_t period = (counter_hz + frequency / 2U) / frequency;

  __HAL_TIM_SET_AUTORELOAD(&htim1, period - 1U);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, period / 2U);
}

/* Exported functions --------------------------------------------------------*/

/**
  * @brief  Start TIM1 CH1 PWM in the silent state
  */
void Buzzer_Init(void)
{
  uint32_t tim_clock = HAL_RCC_GetPCLK2Freq();

  /* APB2 timers run at 2 x PCLK2 when the APB2 prescaler is not 1 */
  if ((RCC->CFGR & RCC_CFGR_PPRE2) != RCC_CFGR_PPRE2_DIV1)
  {
    tim_clock *= 2U;
  }
  counter_hz = tim_clock / (htim1.Instance->PSC + 1U);

  /* CubeMX sets a non-zero Pulse: mute and load it before the output starts */
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0U);
  htim1.Instance->EGR = TIM_EGR_UG;

  if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief  Start a note, or a rest if frequency is 0
  * @param  frequency: Hz
  * @param  volume: BUZZER_SOFT or BUZZER_LOUD
  */
void Buzzer_PlayNote(uint32_t frequency, Buzzer_Volume volume)
{
  if (frequency == 0U)
  {
    Buzzer_Stop();
    return;
  }
  SetPeriod(frequency);

  /* Load ARR and CCR1 now, so CH1N is not enabled while CCR1 is still 0 */
  htim1.Instance->EGR = TIM_EGR_UG;

  if (volume == BUZZER_LOUD)
  {
    SET_BIT(htim1.Instance->CCER, TIM_CCER_CC1NE);
  }
  else
  {
    CLEAR_BIT(htim1.Instance->CCER, TIM_CCER_CC1NE);
  }
}

/**
  * @brief  Mute both outputs, the timer keeps running
  */
void Buzzer_Stop(void)
{
  /* With CCR1 = 0 an enabled CH1N would stay high: disable it first */
  CLEAR_BIT(htim1.Instance->CCER, TIM_CCER_CC1NE);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0U);
}

/**
  * @brief  Change the pitch of the sounding note, keeping its volume
  * @param  frequency: Hz. Ignored during a rest.
  */
void Buzzer_SetFrequency(uint32_t frequency)
{
  if (__HAL_TIM_GET_COMPARE(&htim1, TIM_CHANNEL_1) != 0U)
  {
    SetPeriod(frequency);
  }
}
