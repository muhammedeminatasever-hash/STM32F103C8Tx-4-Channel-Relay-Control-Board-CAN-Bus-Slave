#ifndef RELAY_CAN_H
#define RELAY_CAN_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

#define RELAY_CAN_ID      0x25U

#define RELAY_CMD_OFF     0x00U
#define RELAY_CMD_ON      0x01U
#define RELAY_CMD_TOGGLE  0xFFU

#define PIN_FAR           GPIO_PIN_0
#define PIN_STOP          GPIO_PIN_1
#define PIN_SAG           GPIO_PIN_2
#define PIN_SOL           GPIO_PIN_3
#define PIN_LED           GPIO_PIN_13

void RelayCan_InitOutputs(void);
void RelayCan_OnRxIsr(const CAN_RxHeaderTypeDef *header, const uint8_t data[8]);
uint8_t RelayCan_HasPending(void);
uint8_t RelayCan_ProcessPending(void);

#endif /* RELAY_CAN_H */
