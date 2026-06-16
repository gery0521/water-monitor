#ifndef __ADC_H
#define __ADC_H

#include "stm32f10x.h"

// 更新后的数组下标映射
#define CH_TURB  0  // PA0: 浊度
#define CH_PH    1  // PA1: PH
#define CH_LIGHT 2  // PA4: 光敏
#define CH_TDS   3  // PA5: TDS
#define CH_ORP   4  // PA6: ORP

extern uint16_t ADC_Value[5]; 

void ADC_DataInit(void);
float ADC_Get_Turbidity(void);
float ADC_Get_PH(void);
float ADC_Get_TDS(void);
float ADC_Get_Light(void);
float ADC_Get_ORP(void);

#endif
