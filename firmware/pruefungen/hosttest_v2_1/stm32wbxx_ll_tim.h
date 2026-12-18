#pragma once
typedef struct{int d;} TIM_TypeDef; static TIM_TypeDef t1,t16; 
#define TIM1 (&t1)
#define TIM16 (&t16)
#define LL_TIM_IsActiveFlag_UPDATE(t) 1
#define LL_TIM_ClearFlag_UPDATE(t)
static uint32_t isr_out; 
#define LL_TIM_OC_SetCompareCH1(t,v) (isr_out=(v))
#define LL_TIM_SetRepetitionCounter(t,v)
#define LL_TIM_GenerateEvent_UPDATE(t)
#define LL_TIM_EnableIT_UPDATE(t)
#define LL_TIM_DisableIT_UPDATE(t)
#define LL_TIM_DisableCounter(t)
#define LL_TIM_EnableCounter(t)
#define LL_TIM_SetPrescaler(t,v)
#define LL_TIM_SetAutoReload(t,v)
#define LL_TIM_CHANNEL_CH1 1
#define LL_TIM_OC_EnablePreload(t,c)
