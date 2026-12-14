#include "adc_sync.h"

#include <Arduino.h>
#include <stm32f1xx_hal.h>

#include "pins.h"

namespace {

TIM_HandleTypeDef timer;
ADC_HandleTypeDef on_phase_adc;
ADC_HandleTypeDef off_phase_adc;
DMA_HandleTypeDef on_phase_dma;
DMA_HandleTypeDef off_phase_dma;

volatile uint16_t on_phase_samples[10];
volatile uint16_t off_phase_samples[10];

constexpr uint32_t kTimerPrescaler = 71;
constexpr uint32_t kTimerClockHz = 1000000;
constexpr uint32_t kMinPhaseCounts = 80;
constexpr uint32_t kNoModulationSampleHz = 1000;

bool modulation_enabled = true;

void configure_adc_channels(ADC_HandleTypeDef& adc) {
  for (uint8_t i = 0; i < 10; ++i) {
    ADC_ChannelConfTypeDef channel_config = {};
    channel_config.Channel = ADC_CHANNEL_0 + i;
    channel_config.Rank = i + 1;
    channel_config.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    HAL_ADC_ConfigChannel(&adc, &channel_config);
  }
}

void configure_adc(ADC_HandleTypeDef& adc, ADC_TypeDef* instance,
                   uint32_t trigger_source) {
  adc.Instance = instance;
  adc.Init.ScanConvMode = ADC_SCAN_ENABLE;
  adc.Init.ContinuousConvMode = DISABLE;
  adc.Init.DiscontinuousConvMode = DISABLE;
  adc.Init.ExternalTrigConv = trigger_source;
  adc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  adc.Init.NbrOfConversion = 10;
  HAL_ADC_Init(&adc);
  configure_adc_channels(adc);
  HAL_ADCEx_Calibration_Start(&adc);
}

void configure_dma(DMA_HandleTypeDef& dma, DMA_Channel_TypeDef* instance) {
  dma.Instance = instance;
  dma.Init.Direction = DMA_PERIPH_TO_MEMORY;
  dma.Init.PeriphInc = DMA_PINC_DISABLE;
  dma.Init.MemInc = DMA_MINC_ENABLE;
  dma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
  dma.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
  dma.Init.Mode = DMA_CIRCULAR;
  dma.Init.Priority = DMA_PRIORITY_HIGH;
  HAL_DMA_Init(&dma);
}

void configure_timer(uint16_t modulation_hz, uint8_t led_duty) {
  if (modulation_hz < 100) {
    modulation_hz = 100;
  } else if (modulation_hz > 1000) {
    modulation_hz = 1000;
  }

  __HAL_RCC_TIM1_CLK_ENABLE();

  timer.Instance = TIM1;
  timer.Init.Prescaler = kTimerPrescaler;
  timer.Init.CounterMode = TIM_COUNTERMODE_UP;
  timer.Init.Period = (kTimerClockHz / modulation_hz) - 1;
  timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  timer.Init.RepetitionCounter = 0;
  timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  HAL_TIM_PWM_Init(&timer);

  TIM_OC_InitTypeDef channel_config = {};
  channel_config.OCMode = TIM_OCMODE_PWM1;
  channel_config.OCPolarity = TIM_OCPOLARITY_HIGH;
  channel_config.OCFastMode = TIM_OCFAST_DISABLE;

  channel_config.Pulse = (timer.Init.Period * led_duty) / 255;
  HAL_TIM_PWM_ConfigChannel(&timer, &channel_config, TIM_CHANNEL_1);

  channel_config.Pulse = 1;
  HAL_TIM_PWM_ConfigChannel(&timer, &channel_config, TIM_CHANNEL_2);

  pinMode(LED_PWM_PIN, OUTPUT);
  GPIOA->CRH = (GPIOA->CRH & ~0x0000000FUL) | 0x0000000BUL;
}

}  // namespace

void adc_sync_begin(uint16_t modulation_hz, uint8_t led_duty) {
  pinMode(LS1_PIN, INPUT_ANALOG);
  pinMode(LS2_PIN, INPUT_ANALOG);
  pinMode(LS3_PIN, INPUT_ANALOG);
  pinMode(LS4_PIN, INPUT_ANALOG);
  pinMode(LS5_PIN, INPUT_ANALOG);
  pinMode(LS6_PIN, INPUT_ANALOG);
  pinMode(LS7_PIN, INPUT_ANALOG);
  pinMode(LS8_PIN, INPUT_ANALOG);
  pinMode(LS9_PIN, INPUT_ANALOG);
  pinMode(LS10_PIN, INPUT_ANALOG);

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_ADC1_CLK_ENABLE();
  SET_BIT(RCC->APB2ENR, RCC_APB2ENR_ADC2EN);
  __HAL_RCC_DMA1_CLK_ENABLE();

  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_ADCPRE) | RCC_CFGR_ADCPRE_DIV6;

  configure_dma(on_phase_dma, DMA1_Channel1);
  configure_dma(off_phase_dma, DMA1_Channel2);
  __HAL_LINKDMA(&on_phase_adc, DMA_Handle, on_phase_dma);
  __HAL_LINKDMA(&off_phase_adc, DMA_Handle, off_phase_dma);

  configure_adc(on_phase_adc, ADC1, ADC_EXTERNALTRIGCONV_T1_CC2);
  configure_adc(off_phase_adc, ADC2, ADC_EXTERNALTRIGCONV_T1_CC1);

  configure_timer(modulation_hz, led_duty);
  adc_sync_set(modulation_hz, led_duty);

  HAL_ADC_Start_DMA(&on_phase_adc, (uint32_t*)on_phase_samples, 10);
  HAL_ADC_Start_DMA(&off_phase_adc, (uint32_t*)off_phase_samples, 10);

  __HAL_DMA_DISABLE_IT(&on_phase_dma, DMA_IT_TC | DMA_IT_TE);
  __HAL_DMA_DISABLE_IT(&off_phase_dma, DMA_IT_TC | DMA_IT_TE);

  HAL_TIM_PWM_Start(&timer, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&timer, TIM_CHANNEL_2);
}

void adc_sync_set(uint16_t modulation_hz, uint8_t led_duty) {
  if (modulation_hz == 0) {
    // No modulation: keep the LED constantly on and sample the ADC once per
    // period. adc_sync_read() then returns the raw on-phase values.
    const uint32_t period_ticks =
        (kTimerClockHz / kNoModulationSampleHz) - 1;

    __HAL_TIM_SET_AUTORELOAD(&timer, period_ticks);
    __HAL_TIM_SET_COMPARE(&timer, TIM_CHANNEL_1, period_ticks + 1);
    __HAL_TIM_SET_COMPARE(&timer, TIM_CHANNEL_2, 1);
    modulation_enabled = false;
    return;
  }

  modulation_enabled = true;

  if (modulation_hz < 100) {
    modulation_hz = 100;
  } else if (modulation_hz > 1000) {
    modulation_hz = 1000;
  }

  uint32_t period_ticks = (kTimerClockHz / modulation_hz) - 1;
  uint32_t compare_ticks = (period_ticks * led_duty) / 255;

  if (led_duty > 0) {
    if (compare_ticks < kMinPhaseCounts) {
      compare_ticks = kMinPhaseCounts;
    }
    if (compare_ticks > period_ticks - kMinPhaseCounts) {
      compare_ticks = period_ticks - kMinPhaseCounts;
    }
  }

  __HAL_TIM_SET_AUTORELOAD(&timer, period_ticks);
  __HAL_TIM_SET_COMPARE(&timer, TIM_CHANNEL_1, compare_ticks);
  __HAL_TIM_SET_COMPARE(&timer, TIM_CHANNEL_2, 1);
}

void adc_sync_read(uint16_t values[10]) {
  if (!modulation_enabled) {
    for (uint8_t i = 0; i < 10; ++i) {
      values[i] = on_phase_samples[i];
    }
    return;
  }

  for (uint8_t i = 0; i < 10; ++i) {
    const int32_t difference =
        static_cast<int32_t>(on_phase_samples[i]) -
        static_cast<int32_t>(off_phase_samples[i]);
    values[i] = difference > 0 ? static_cast<uint16_t>(difference) : 0;
  }
}
