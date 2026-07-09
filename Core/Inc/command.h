#ifndef __COMMAND_H
#define __COMMAND_H

#include "main.h"

/* Binary framed protocol over USART1:
 *   27 CC <type> <len> <data...> AF
 * RX is byte-interrupt driven with a resync-capable state machine; frames are
 * dispatched from the main loop. TX is blocking. */

#define FRAME_HEAD0              0x27
#define FRAME_HEAD1              0xCC
#define FRAME_TAIL               0xAF

/* RX command types (host -> board). */
#define CMD_TYPE_SET_MOTOR       0x01
/* TX command types (board -> host). */
#define CMD_TYPE_FEEDBACK_RPM    0x02

/* Largest accepted data payload; anything bigger aborts the frame. */
#define FRAME_MAX_DATA_LEN       32u

void Command_Init(void);
uint8_t Command_Process(void);
void Command_SendFeedback(float r1, float r2);

#endif /* __COMMAND_H */
