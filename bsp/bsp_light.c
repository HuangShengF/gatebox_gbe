#include "bsp_light.h"
#include "n32l40x.h"
#include "gb_protocol.h"
#include "log.h"

#define ADC_INIT_TIMEOUT_MS  1000U

void Light_Init(void)
{
    GPIO_InitType gpio;
    ADC_InitType adc;
    uint16_t start_ms;

    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_ADC, ENABLE);

    GPIO_InitStruct(&gpio);
    gpio.Pin = GPIO_PIN_4;
    gpio.GPIO_Mode = GPIO_Mode_Analog;
    gpio.GPIO_Pull = GPIO_No_Pull;
    GPIO_InitPeripheral(GPIOA, &gpio);

    ADC_DeInit(ADC);
    ADC_ConfigClk(ADC_CTRL3_CKMOD_AHB, RCC_ADCHCLK_DIV16);
    RCC_ConfigAdc1mClk(RCC_ADC1MCLK_SRC_HSE, RCC_ADC1MCLK_DIV8);

    /* 默认单通道、单次转换、右对齐，PA4 对应通道 5。 */
    ADC_InitStruct(&adc);
    adc.MultiChEn      = DISABLE;
    adc.ContinueConvEn = DISABLE;
    adc.ExtTrigSelect  = ADC_EXT_TRIGCONV_NONE;
    adc.DatAlign       = ADC_DAT_ALIGN_R;
    adc.ChsNumber      = 1;

    ADC_Init(ADC, &adc);
    ADC_ConfigRegularChannel(ADC, ADC_CH_5_PA4, 1, ADC_SAMP_TIME_55CYCLES5);
    ADC_Enable(ADC, ENABLE);

    start_ms = TIM7_GetMs();
    while (ADC_GetFlagStatusNew(ADC, ADC_FLAG_RDY) == RESET)
    {
        if ((uint16_t)(TIM7_GetMs() - start_ms) >= ADC_INIT_TIMEOUT_MS)
        {
            log_error("PA4 ADC ready timeout (%u ms)\r\n", ADC_INIT_TIMEOUT_MS);
            return;
        }
    }

    ADC_StartCalibration(ADC);
    start_ms = TIM7_GetMs();
    while (ADC_GetCalibrationStatus(ADC) != RESET)
    {
        if ((uint16_t)(TIM7_GetMs() - start_ms) >= ADC_INIT_TIMEOUT_MS)
        {
            log_error("PA4 ADC calibration timeout (%u ms)\r\n", ADC_INIT_TIMEOUT_MS);
            return;
        }
    }
}

LightStatus_t Light_GetData(uint16_t *raw)
{
    /* Start ADC Software Conversion */
    ADC_EnableSoftwareStartConv(ADC,ENABLE);
    uint16_t timeout = TIM7_GetMs();
    while(ADC_GetFlagStatus(ADC,ADC_FLAG_ENDCA) == 0){
        if((uint16_t)(TIM7_GetMs() - timeout) > 500){  // 500ms 超时
            return LIGHT_TIMEOUT;
        }
    }
    ADC_ClearFlag(ADC,ADC_FLAG_ENDCA);
    ADC_ClearFlag(ADC,ADC_FLAG_STR);
    *raw = ADC_GetDat(ADC);

    return LIGHT_OK;
}
