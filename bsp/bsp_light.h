#ifndef BSP_LIGHT_H
#define BSP_LIGHT_H

#include <stdint.h>


#define LIGHT_ADC_VREF       3.3f      // ADC参考电压 V
#define LIGHT_ADC_MAX        4095.0f   // 12位ADC
#define LIGHT_RESISTOR_KOHM  20.0f     // 下拉电阻 kΩ
#define LIGHT_SENSITIVITY    0.33f      // 光电流灵敏度 uA/lux
#define LIGHT_FACTOR         1.86f     // 综合补偿系数

//如果光照大于饱和值，说明光照过强，Lux值不可靠，上报 0 lux给PC
#define LIGHT_ADC_SAT_RAW    2608U     //ADC值饱和值,传感器手册给出的理论饱和电压是 2.1 V
typedef enum
{
    LIGHT_OK,
    LIGHT_ERROR,
    LIGHT_TIMEOUT,
    LIGHT_NO_NEW_DATA
} LightStatus_t;

void Light_Init(void);
LightStatus_t Light_GetData(uint16_t *raw);
void Light_Update(void);
LightStatus_t Light_TakeResult(float *lux);
#endif
