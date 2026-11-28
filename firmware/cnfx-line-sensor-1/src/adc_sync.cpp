#include "adc_sync.h"

#include <Arduino.h>
#include <stm32f1xx_hal.h>

#include "pins.h"

namespace {

TIM_HandleTypeDef htim1;
ADC_HandleTypeDef hadc1;
ADC_HandleTypeDef hadc2;
DMA_HandleTypeDef hdma_adc1;
DMA_HandleTypeDef hdma_adc2;

volatile uint16_t adc_on[10];
volatile uint16_t adc_off[10];

constexpr uint32_t kTimerPrescaler = 71;
constexpr uint32_t kTimerClockHz = 1000000;
constexpr uint32_t kMinPhaseCounts = 80;

void configure_adc_channels(ADC_HandleTypeDef& adc) {
  for (uint8_t i = 0; i < 10; ++i) {
    ADC_ChannelConfTypeDef channel = {};
    channel.Channel = ADC_CHANNEL_0 + i;
    channel.Rank = i + 1;
    channel.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    HAL_ADC_ConfigChannel(&adc, &channel);
  }
}

void configure_adc(ADC_HandleTypeDef& adc, ADC_TypeDef* instance,
                   uint32_t trigger) {
  adc.Instance = instance;
  adc.Init.ScanConvMode = ADC_SCAN_ENABLE;
  adc.Init.ContinuousConvMode = DISABLE;
  adc.Init.DiscontinuousConvMode = DISABLE;
  adc.Init.ExternalTrigConv = trigger;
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

  htim1.Instance = TIM1;
  htim1.Init.Prescaler = kTimerPrescaler;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = (kTimerClockHz / modulation_hz) - 1;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  HAL_TIM_PWM_Init(&htim1);

  TIM_OC_InitTypeDef channel = {};
  channel.OCMode = TIM_OCMODE_PWM1;
  channel.OCPolarity = TIM_OCPOLARITY_HIGH;
  channel.OCFastMode = TIM_OCFAST_DISABLE;

  channel.Pulse = (htim1.Init.Period * led_duty) / 255;
  HAL_TIM_PWM_ConfigChannel(&htim1, &channel, TIM_CHANNEL_1);

  channel.Pulse = 1;
  HAL_TIM_PWM_ConfigChannel(&htim1, &channel, TIM_CHANNEL_2);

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

  configure_dma(hdma_adc1, DMA1_Channel1);
  configure_dma(hdma_adc2, DMA1_Channel2);
  __HAL_LINKDMA(&hadc1, DMA_Handle, hdma_adc1);
  __HAL_LINKDMA(&hadc2, DMA_Handle, hdma_adc2);

  configure_adc(hadc1, ADC1, ADC_EXTERNALTRIGCONV_T1_CC2);
  configure_adc(hadc2, ADC2, ADC_EXTERNALTRIGCONV_T1_CC1);

  configure_timer(modulation_hz, led_duty);
  adc_sync_set(modulation_hz, led_duty);

  HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_on, 10);
  HAL_ADC_Start_DMA(&hadc2, (uint32_t*)adc_off, 10);

  __HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_TC | DMA_IT_TE);
  __HAL_DMA_DISABLE_IT(&hdma_adc2, DMA_IT_TC | DMA_IT_TE);

  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
}

void adc_sync_set(uint16_t modulation_hz, uint8_t led_duty) {
  if (modulation_hz < 100) {
    modulation_hz = 100;
  } else if (modulation_hz > 1000) {
    modulation_hz = 1000;
  }

  uint32_t period = (kTimerClockHz / modulation_hz) - 1;
  uint32_t compare = (period * led_duty) / 255;

  if (led_duty > 0) {
    if (compare < kMinPhaseCounts) {
      compare = kMinPhaseCounts;
    }
    if (compare > period - kMinPhaseCounts) {
      compare = period - kMinPhaseCounts;
    }
  }

  __HAL_TIM_SET_AUTORELOAD(&htim1, period);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, compare);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 1);
}

void adc_sync_read(uint16_t values[10]) {
  for (uint8_t i = 0; i < 10; ++i) {
    const int32_t difference =
        static_cast<int32_t>(adc_on[i]) - static_cast<int32_t>(adc_off[i]);
    values[i] = difference > 0 ? static_cast<uint16_t>(difference) : 0;
  }
}
