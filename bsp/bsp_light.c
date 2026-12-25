#include "bsp_light.h"
#include "n32l40x.h"
#include "gb_protocol.h"
#include "log.h"

#define ADC_INIT_TIMEOUT_MS  1000U

static float s_lux = 0.0f;
static LightStatus_t s_result = LIGHT_NO_NEW_DATA;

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
        if((uint16_t)(TIM7_GetMs() - timeout) > 50){  // 50ms 超时
            return LIGHT_TIMEOUT;
        }
    }
    ADC_ClearFlag(ADC,ADC_FLAG_ENDCA);
    ADC_ClearFlag(ADC,ADC_FLAG_STR);
    *raw = ADC_GetDat(ADC);

    return LIGHT_OK;
}

static float Light_CalculateLux(float adc_avg)
{
    float voltage;
    float current;
    float lux;

    // 1. 暗环境归零

    // 2. ADC转换为电压 V
    voltage = adc_avg * LIGHT_ADC_VREF / LIGHT_ADC_MAX;

    // 3. 电压转换为光电流 uA
    current = voltage * 1000.0f / LIGHT_RESISTOR_KOHM;

    // 4. 光电流转换为照度 lux
    lux = current / LIGHT_SENSITIVITY;

    // 5. 综合补偿
    lux *= LIGHT_FACTOR;

    return lux;
}

// 5 ms 定时采样 + 500 ms 均值滤波
#define LIGHT_SAMPLE_INTERVAL_MS   5U
#define LIGHT_FILTER_INTERVAL_MS   500U

void Light_Update(void)
{
    static uint16_t last_sample_ms = 0;
    static uint16_t last_filter_ms = 0;

    static uint32_t adc_sum = 0;
    static uint16_t adc_count = 0;
    static uint16_t adc_max = 0;// 记录最大ADC值

    uint16_t adc_value;
    uint16_t current_ms = TIM7_GetMs();
    float adc_avg;

    // 算出最终的lux
    float lux;

    //1. 每5ms采集一次ADC
    if ((uint16_t)(current_ms - last_sample_ms) >= LIGHT_SAMPLE_INTERVAL_MS)
    {
        last_sample_ms = current_ms;

        if (Light_GetData(&adc_value) == LIGHT_OK)
        {
            adc_sum += adc_value;
            adc_count++;
            if (adc_value > adc_max)
            {
                adc_max = adc_value;
            }
        }
    }

    //2. 每500ms计算一次平均值
    if ((uint16_t)(current_ms - last_filter_ms) >= LIGHT_FILTER_INTERVAL_MS)
    {
        last_filter_ms = current_ms;

        // 默认本轮采集失败
        s_lux = 0.0f;
        s_result = LIGHT_ERROR;

        if (adc_count == 0)
        {
            log_error("ADC sample error\r\n");
        }
        else if (adc_max >= LIGHT_ADC_SAT_RAW)
        {
            log_error("Light over range, ADC max: %u\r\n",
                      (unsigned)adc_max);
        }
        else
        {
            adc_avg = (float)adc_sum / adc_count;
            lux = Light_CalculateLux(adc_avg);

        // 保存本轮有效结果
        s_lux = lux;
        s_result = LIGHT_OK;

            // log_debug("ADC avg: %.2f, max: %u, count: %u, Lux: %.1f\r\n",
            //           adc_avg, (unsigned)adc_max,
            //           (unsigned)adc_count, lux);
        }

        // 3. 清零，开始下一轮采样
        adc_sum = 0;
        adc_count = 0;
        adc_max = 0;
    }    
}

LightStatus_t Light_TakeResult(float *lux)
{
    LightStatus_t status = s_result;

    if (lux == NULL)
        return LIGHT_ERROR;

    if (status == LIGHT_NO_NEW_DATA)
        return status;

    *lux = s_lux;

    // 数据已经取走，防止重复上报
    s_result = LIGHT_NO_NEW_DATA;

    return status;
}