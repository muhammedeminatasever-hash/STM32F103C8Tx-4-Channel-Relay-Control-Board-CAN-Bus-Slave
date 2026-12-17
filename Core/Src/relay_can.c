#include "relay_can.h"
#include <stddef.h>

typedef struct {
    uint8_t  byteIndex;
    uint16_t pin;
} RelayMap_t;

static const RelayMap_t relay_map[] = {
    { 0U, PIN_FAR  },
    { 1U, PIN_STOP },
    { 2U, PIN_SAG  },
    { 3U, PIN_SOL  },
};

#define RELAY_COUNT  (sizeof(relay_map) / sizeof(relay_map[0]))

static volatile uint8_t pending_data[8] = {0};
static volatile uint8_t pending_dlc = 0U;
static volatile uint8_t frame_pending = 0U;

static void Relay_Set(uint16_t pin, uint8_t active)
{
    HAL_GPIO_WritePin(GPIOA, pin, active ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

static void Relay_ApplyCmd(uint16_t pin, uint8_t cmd)
{
    switch (cmd)
    {
        case RELAY_CMD_ON:
            Relay_Set(pin, 1U);
            break;

        case RELAY_CMD_OFF:
            Relay_Set(pin, 0U);
            break;

        case RELAY_CMD_TOGGLE:
            HAL_GPIO_TogglePin(GPIOA, pin);
            break;

        default:
            /* Fail-safe: ignore unknown command bytes without altering relay state */
            break;
    }
}

static void Relay_Control(const uint8_t *data, uint8_t dlc)
{
    if (data == NULL)
    {
        return;
    }

    for (size_t i = 0U; i < RELAY_COUNT; i++)
    {
        if (relay_map[i].byteIndex < dlc)
        {
            Relay_ApplyCmd(relay_map[i].pin, data[relay_map[i].byteIndex]);
        }
    }
}

void RelayCan_InitOutputs(void)
{
    for (size_t i = 0U; i < RELAY_COUNT; i++)
    {
        Relay_Set(relay_map[i].pin, 0U);
    }
}

void RelayCan_OnRxIsr(const CAN_RxHeaderTypeDef *header, const uint8_t data[8])
{
    if ((header == NULL) || (data == NULL))
    {
        return;
    }

    if ((header->IDE != CAN_ID_STD) ||
        (header->RTR != CAN_RTR_DATA) ||
        (header->StdId != RELAY_CAN_ID))
    {
        return;
    }

    uint8_t dlc = (header->DLC <= 8U) ? (uint8_t)header->DLC : 8U;
    for (uint8_t i = 0U; i < dlc; i++)
    {
        pending_data[i] = data[i];
    }
    pending_dlc = dlc;
    frame_pending = 1U;
}

uint8_t RelayCan_HasPending(void)
{
    return frame_pending;
}

uint8_t RelayCan_ProcessPending(void)
{
    uint8_t local_data[8];
    uint8_t local_dlc;

    if (frame_pending == 0U)
    {
        return 0U;
    }

    __disable_irq();
    local_dlc = pending_dlc;
    for (uint8_t i = 0U; i < local_dlc; i++)
    {
        local_data[i] = pending_data[i];
    }
    frame_pending = 0U;
    __enable_irq();

    Relay_Control(local_data, local_dlc);
    return 1U;
}
