#include "motor.h"

// TIM3 配置参数
#define MOTOR_PWM_TIMER_HZ       1000000UL
#define MOTOR_PWM_OUTPUT_HZ      400
#define MOTOR_PWM_ARR            ((MOTOR_PWM_TIMER_HZ / MOTOR_PWM_OUTPUT_HZ) - 1) /* 2499 */
#define MOTOR_PWM_PERIOD_COUNTS  (MOTOR_PWM_ARR + 1)                             /* 2500 */

// 电机控制参数
// 校准于 60%，上下变化 20%
#define MOTOR_NEUTRAL_DUTY_PCT   60.0f
#define MOTOR_DEVIATION_PCT      20.0f

// 上电校准时间
#define MOTOR_ARM_DELAY_MS       2000

extern TIM_HandleTypeDef htim3;

// 设置 PWM 占空比
static void Motor_Set_Duty_Percent(uint32_t channel, float percent)
{
    if (percent < 0.0f) {
        percent = 0.0f;
    }
    if (percent > 100.0f) {
        percent = 100.0f;
    }

    uint32_t pulse = (uint32_t)((percent / 100.0f) * (float)MOTOR_PWM_PERIOD_COUNTS);
    __HAL_TIM_SET_COMPARE(&htim3, channel, pulse);
}

void Motor_Init(void)
{
    // 上电校准
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);

    Motor_Set_Duty_Percent(TIM_CHANNEL_1, MOTOR_NEUTRAL_DUTY_PCT);
    Motor_Set_Duty_Percent(TIM_CHANNEL_2, MOTOR_NEUTRAL_DUTY_PCT);
    HAL_Delay(MOTOR_ARM_DELAY_MS);
}

// 设置电机速度，范围 -1.0 ~ 1.0
void Motor_SetSpeed(uint8_t idx, float speed)
{
    if (speed < -1.0f) {
        speed = -1.0f;
    }
    if (speed > 1.0f) {
        speed = 1.0f;
    }

    float duty_pct = MOTOR_NEUTRAL_DUTY_PCT + speed * MOTOR_DEVIATION_PCT;

    if (idx == 1) {
        Motor_Set_Duty_Percent(TIM_CHANNEL_1, duty_pct);
    } else if (idx == 2) {
        Motor_Set_Duty_Percent(TIM_CHANNEL_2, duty_pct);
    }
}
