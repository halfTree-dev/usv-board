#ifndef __FEEDBACK_H
#define __FEEDBACK_H

#include "main.h"

void Feedback_Init(void);
void Feedback_Update(void);
float Feedback_GetRPM(uint8_t idx);

typedef struct {
    uint16_t capture_ccr_counter;
    uint32_t capture_period_counter;

    float result_rpm;
} feedback_t;

#endif /* __FEEDBACK_H */
