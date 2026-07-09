#include "command.h"
#include "motor.h"
#include <string.h>

extern UART_HandleTypeDef huart1;

// 接受帧状态机
typedef enum {
    FSM_WAIT_HEAD0,
    FSM_WAIT_HEAD1,
    FSM_READ_TYPE,
    FSM_READ_LEN,
    FSM_READ_DATA,
    FSM_WAIT_TAIL
} frame_fsm_t;

static volatile frame_fsm_t fsm_state = FSM_WAIT_HEAD0;

// 命令详情记录
static uint8_t rx_byte;
static uint8_t frame_type;
static uint8_t frame_len;
static uint8_t frame_data[FRAME_MAX_DATA_LEN];
static uint8_t frame_data_idx;

// 发送帧记录
static volatile uint8_t frame_ready = 0;
static uint8_t pending_type;
static uint8_t pending_len;
static uint8_t pending_data[FRAME_MAX_DATA_LEN];

static void UART_Feed_Frame(uint8_t b)
{
    switch (fsm_state) {
    // 头帧 27
    case FSM_WAIT_HEAD0:
        if (b == FRAME_HEAD0) {
            fsm_state = FSM_WAIT_HEAD1;
        }
        break;

    // 头帧 CC
    case FSM_WAIT_HEAD1:
        if (b == FRAME_HEAD1) {
            fsm_state = FSM_READ_TYPE;
        } else if (b == FRAME_HEAD0) {
            fsm_state = FSM_WAIT_HEAD1;
        } else {
            fsm_state = FSM_WAIT_HEAD0;
        }
        break;

    // 命令类型接受
    case FSM_READ_TYPE:
        frame_type = b;
        fsm_state = FSM_READ_LEN;
        break;

    // 数据长度接受
    case FSM_READ_LEN:
        frame_len = b;
        frame_data_idx = 0;
        if (frame_len == 0) {
            fsm_state = FSM_WAIT_TAIL;
        } else if (frame_len > FRAME_MAX_DATA_LEN) {
            fsm_state = FSM_WAIT_HEAD0;
        } else {
            fsm_state = FSM_READ_DATA;
        }
        break;

    // 数据接受
    case FSM_READ_DATA:
        frame_data[frame_data_idx++] = b;
        if (frame_data_idx >= frame_len) {
            fsm_state = FSM_WAIT_TAIL;
        }
        break;

    // 尾帧接受
    case FSM_WAIT_TAIL:
        if (b == FRAME_TAIL) {
            if (!frame_ready) {
                pending_type = frame_type;
                pending_len = frame_len;
                memcpy(pending_data, frame_data, frame_len);
                frame_ready = 1;
            }
        }
        if (b == FRAME_HEAD0) {
            fsm_state = FSM_WAIT_HEAD1;
        } else {
            fsm_state = FSM_WAIT_HEAD0;
        }
        break;

    default:
        fsm_state = FSM_WAIT_HEAD0;
        break;
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        UART_Feed_Frame(rx_byte);
        HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
    }
}

void Command_Init(void)
{
    fsm_state = FSM_WAIT_HEAD0;
    frame_ready = 0;
    frame_data_idx = 0;
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

uint8_t Command_Process(void)
{
    if (!frame_ready) {
        return 0;
    }

    uint8_t type = pending_type;
    uint8_t len = pending_len;
    uint8_t data[FRAME_MAX_DATA_LEN];
    memcpy(data, pending_data, len);
    frame_ready = 0;

    if (type == CMD_TYPE_SET_MOTOR && len == 8) {
        float f1 = 0;
        float f2 = 0;
        // 解读两个浮点数设置为转速
        memcpy(&f1, data, 4);
        memcpy(&f2, data + 4, 4);
        Motor_SetSpeed(1, f1);
        Motor_SetSpeed(2, f2);
        return 1;
    }

    return 0;
}

void Command_SendFeedback(float r1, float r2)
{
    // 发回转速
    uint8_t buf[13];
    buf[0] = FRAME_HEAD0;
    buf[1] = FRAME_HEAD1;
    buf[2] = CMD_TYPE_FEEDBACK_RPM;
    buf[3] = 8;
    memcpy(&buf[4], &r1, 4);
    memcpy(&buf[8], &r2, 4);
    buf[12] = FRAME_TAIL;

    HAL_UART_Transmit(&huart1, buf, sizeof(buf), 100);
}
