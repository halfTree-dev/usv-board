#include "app.h"
#include "motor.h"
#include "feedback.h"
#include "command.h"

void App_Init(void)
{
    Motor_Init();
    Feedback_Init();
    Command_Init();
}

void App_Loop(void)
{
    Feedback_Update();

    // 反馈转速
    static uint32_t last_report = 0;
    uint32_t now = HAL_GetTick();
    if ((now - last_report) >= REPORT_INTERVAL_MS) {
        last_report = now;
        float r1 = Feedback_GetRPM(0);
        float r2 = Feedback_GetRPM(1);
        Command_SendFeedback(r1, r2);
    }

    if (Command_Process()) {
        HAL_GPIO_TogglePin(LED_PIN_OUT_GPIO_Port, LED_PIN_OUT_Pin);
    }
}
