/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    buzzer.c
  * @brief   PWM audio generation using TIM1_CH1 (PA8)
  *
  * @note    Clock configuration:
  *          TIM1 clock = 72 MHz
  *          Prescaler (PSC) = 71
  *          Counter frequency = 72 MHz / 72 = 1 MHz
  *          PWM frequency calculation:
  *            f_pwm = (Counter_Freq / ARR) / 2 for 50% duty cycle
  ******************************************************************************
  * @attention
  *
  * All functions are interrupt-free and use polling
  ******************************************************************************/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "buzzer.h"
#include "tim.h"

/* Private define -----------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/

/* Private user code ---------------------------------------------------------*/

/* Exported functions --------------------------------------------------------*/

/**
  * @brief  Initialize TIM1 PWM module
  * @note   Starts TIM1 counter and enables PWM output on CH1
  * @retval None
  */
void Buzzer_Init(void)
{
  /* Start TIM1 counter - enables counter operation */
  // Note: PWM generation starts automatically after counter starts
  __HAL_TIM_ENABLE(&htim1);

  /* Start PWM generation in channel 1 */
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
}

/**
  * @brief  Start playing a tone at specified frequency with 50% duty cycle
  * @param  frequency: Desired output frequency in Hz (5-5000 Hz)
  * @retval None
  * @note   Adjusts ARR Register to target frequency
  *         Calculates CCR1 = ARR / 2 for 50% duty cycle
  */
void Buzzer_PlayNote(uint32_t frequency)
{
  uint32_t arr;
  uint32_t ccr_value;

  /* Validate frequency range */
  if (frequency < BUZZER_MIN_FREQUENCY)
  {
    frequency = BUZZER_MIN_FREQUENCY;
  }
  else if (frequency > BUZZER_MAX_FREQUENCY)
  {
    frequency = BUZZER_MAX_FREQUENCY;
  }

  /* Calculate ARR (auto-reload register) for target frequency
   * f_pwm = (Counter_Freq / ARR) / 2 => ARR = Counter_Freq / (2 * frequency)
   * Counter_Freq = 1 MHz (1,000,000 Hz)
   */
  arr = 1000000U / (2U * frequency);

  /* Calculate CCR1 for 50% duty cycle
   * Duty cycle = CCR1 / (ARR + 1)
   * For 50%: CCR1 = (ARR + 1) / 2
   */
  ccr_value = (arr + 1U) / 2U;

  /* Update ARR register using polling (no interrupts) */
  htim1.Instance->ARR = arr;

  /* Update CCR1 using polling (no interrupts) */
  htim1.Instance->CCR1 = ccr_value;
}

/**
  * @brief  Stop audio output using zero duty cycle
  * @note   Sets CCR1 to 0 while keeping timer running
  * @retval None
  * @note   This method is interrupt-free
  */
void Buzzer_Stop(void)
{
  /* Set pulse width to 0 - generates silence */
  htim1.Instance->CCR1 = 0U;
}

/**
  * @brief  Change operating frequency without reinitializing timer
  * @param  frequency: Desired new frequency in Hz (5-5000 Hz)
  * @retval None
  * @note   Adjusts ARR and CCR1 dynamically
  *         Uses current timer state without reconfiguration
  */
void Buzzer_SetFrequency(uint32_t frequency)
{
  uint32_t arr;
  uint32_t ccr_value;

  /* Validate frequency range */
  if (frequency < BUZZER_MIN_FREQUENCY)
  {
    frequency = BUZZER_MIN_FREQUENCY;
  }
  else if (frequency > BUZZER_MAX_FREQUENCY)
  {
    frequency = BUZZER_MAX_FREQUENCY;
  }

  /* Calculate ARR */
  arr = 1000000U / (2U * frequency);

  /* Calculate CCR1 for 50% duty cycle */
  ccr_value = (arr + 1U) / 2U;

  /* Update registers using polling - no interrupts */
  htim1.Instance->ARR = arr;
  htim1.Instance->CCR1 = ccr_value;
}
