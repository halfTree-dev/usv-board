#include "feedback.h"

// TIM4 配置
// 计时器增长频率 1MHz，计时器上限值为 65536
#define FEEDBACK_TIMER_HZ 1000000UL
#define FEEDBACK_TIMER_PERIOD 65536UL

// RPM 计算算子
#define FEEDBACK_RPM_SCALE ((float)FEEDBACK_TIMER_HZ * 60.0f / 10.0f)

// RPM 上限
#define MEASURE_MOTOR_MAX_RPM 6000.0f

// 反馈超时周期度过数，超时时更改转速为 0
#define FEEDBACK_TIMEOUT_PERIOD_CNT 10u

// 低通滤波器因子
#define FEEDBACK_FILTER_ALPHA 0.2f

extern TIM_HandleTypeDef htim4;

// 用于两路电机的回馈
feedback_t feedback1 = {0};
feedback_t feedback2 = {0};

void Feedback_Init(void)
{
    HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_1);
    HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_4);
    HAL_TIM_Base_Start_IT(&htim4);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM4) {
        return;
    }
    feedback1.capture_period_counter++;
    feedback2.capture_period_counter++;
    if (feedback1.capture_period_counter >= FEEDBACK_TIMEOUT_PERIOD_CNT) {
        feedback1.result_rpm = 0.0f;
    }
    if (feedback2.capture_period_counter >= FEEDBACK_TIMEOUT_PERIOD_CNT) {
        feedback2.result_rpm = 0.0f;
    }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM4) {
        return;
    }
    if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {

        uint16_t current_ccr = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        uint32_t overflow_cnt = feedback1.capture_period_counter;
        // 补偿溢出与捕获竞态：若更新标志已置位但尚未被回调处理，手动补计一次
        if (__HAL_TIM_GET_FLAG(htim, TIM_FLAG_UPDATE) != RESET) {
            overflow_cnt++;
        }
        uint32_t passed_ccr_cnt = overflow_cnt * FEEDBACK_TIMER_PERIOD + current_ccr - feedback1.capture_ccr_counter;
        if (passed_ccr_cnt == 0) {
            passed_ccr_cnt = 1;
        }
        feedback1.result_rpm = FEEDBACK_FILTER_ALPHA * feedback1.result_rpm + (1.0f - FEEDBACK_FILTER_ALPHA) * FEEDBACK_RPM_SCALE / passed_ccr_cnt;

        feedback1.capture_period_counter = 0;
        feedback1.capture_ccr_counter = current_ccr;

        if (feedback1.result_rpm > MEASURE_MOTOR_MAX_RPM) {
            feedback1.result_rpm = MEASURE_MOTOR_MAX_RPM;
        }
    } else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_4) {

        uint16_t current_ccr = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_4);
        uint32_t overflow_cnt = feedback2.capture_period_counter;
        // 补偿溢出与捕获竞态：若更新标志已置位但尚未被回调处理，手动补计一次
        if (__HAL_TIM_GET_FLAG(htim, TIM_FLAG_UPDATE) != RESET) {
            overflow_cnt++;
        }
        uint32_t passed_ccr_cnt = overflow_cnt * FEEDBACK_TIMER_PERIOD + current_ccr - feedback2.capture_ccr_counter;
        if (passed_ccr_cnt == 0) {
            passed_ccr_cnt = 1;
        }
        feedback2.result_rpm = FEEDBACK_FILTER_ALPHA * feedback2.result_rpm + (1.0f - FEEDBACK_FILTER_ALPHA) * FEEDBACK_RPM_SCALE / passed_ccr_cnt;

        feedback2.capture_period_counter = 0;
        feedback2.capture_ccr_counter = current_ccr;

        if (feedback2.result_rpm > MEASURE_MOTOR_MAX_RPM) {
            feedback2.result_rpm = MEASURE_MOTOR_MAX_RPM;
        }
    }
}

void Feedback_Update(void)
{
    uint32_t now = HAL_GetTick();
    (void)now;
}

float Feedback_GetRPM(uint8_t idx)
{
    if (idx == 0) {
        return feedback1.result_rpm;
    } else if (idx == 1) {
        return feedback2.result_rpm;
    }
    // 无效索引返回0.0f
    return 0.0f;
}
