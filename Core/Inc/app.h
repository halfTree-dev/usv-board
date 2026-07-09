#ifndef __APP_H
#define __APP_H

#include "main.h"

// 电机转速反馈周期
#define REPORT_INTERVAL_MS      100u

void App_Init(void);
void App_Loop(void);

#endif /* __APP_H */
