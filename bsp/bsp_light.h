#ifndef BSP_LIGHT_H
#define BSP_LIGHT_H

#include <stdint.h>

typedef enum
{
    LIGHT_OK,
    LIGHT_ERROR,
    LIGHT_TIMEOUT
} LightStatus_t;

void Light_Init(void);
LightStatus_t Light_GetData(uint16_t *raw);

#endif
