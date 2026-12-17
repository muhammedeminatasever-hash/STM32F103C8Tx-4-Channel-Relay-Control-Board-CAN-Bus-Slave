# STM32F103C8T6 4-Channel CAN-Bus Relay Control Board (Slave)

CAN-bus slave node built on `STM32F103C8T6` (Blue Pill) + `TJA1051` transceiver to control 4 active-low vehicle lighting relays (`PA0–PA3`) via Standard CAN ID `0x25`.

## Hardware & Clock Configuration

- **MCU:** `STM32F103C8T6` (ARM Cortex-M3)
- **Clock Tree:** `8 MHz HSE` crystal + `PLL x9` → `72 MHz SYSCLK`, `36 MHz PCLK1`, `72 MHz PCLK2` (`FLASH_LATENCY_2`)
- **CAN Bit Timing (`250 kbps`):** `PCLK1 = 36 MHz`, `Prescaler = 9`, `SJW = 1 TQ`, `BS1 = 13 TQ`, `BS2 = 2 TQ` (`16 TQ` total, `87.5%` sample point)
- **CAN Reliability:** Hardware `AutoBusOff = ENABLE` (ABOM) and `AutoRetransmission = ENABLE`
- **Debug:** Serial Wire Debug (`SWD`) kept enabled (`__HAL_AFIO_REMAP_SWJ_NOJTAG()`)

## Pinout & CAN Frame Mapping

- **CAN1:** `PA11` (`CAN_RX`), `PA12` (`CAN_TX`)
- **Status LED:** `PC13` (toggles on each processed valid frame)
- **CAN Filter:** 16-bit ID+Mask (`StdId = 0x25`, Mask `0xFFF8` covering `STID[10:0]`, `RTR`, and `IDE` so only Standard Data Frames pass)

| Payload Byte | Pin | Channel | Logic | Supported Commands |
| :--- | :--- | :--- | :--- | :--- |
| `data[0]` | `PA0` | Headlight (Far) | Active-Low | `0x00`: Off · `0x01`: On · `0xFF`: Toggle |
| `data[1]` | `PA1` | Brake (Stop) | Active-Low | `0x00`: Off · `0x01`: On · `0xFF`: Toggle |
| `data[2]` | `PA2` | Right Turn (Sağ) | Active-Low | `0x00`: Off · `0x01`: On · `0xFF`: Toggle |
| `data[3]` | `PA3` | Left Turn (Sol) | Active-Low | `0x00`: Off · `0x01`: On · `0xFF`: Toggle |

- **Fail-Safe Command Handling:** Any byte value other than `0x00`, `0x01`, or `0xFF` is ignored (`default: break`). If `DLC < 4`, omitted channels remain unchanged.
- **Low-Power Sleep Loop:** ISR (`RelayCan_OnRxIsr`) validates and copies the frame to a `volatile` buffer; `main()` processes it via `RelayCan_ProcessPending()` and enters `WFI` sleep (`HAL_SuspendTick` + `HAL_PWR_EnterSLEEPMode`) under `PRIMASK` protection against missed wakeups.

## Repository Structure

- `Core/Inc/relay_can.h`, `Core/Src/relay_can.c` — Modular CAN relay command parser, fail-safe decoder, and atomic RX handoff
- `Core/Src/main.c` — 72 MHz HSE clock, 250 kbps CAN1 + ABOM init, `0xFFF8` hardware filter, WFI sleep loop
- `Core/Src/stm32f1xx_hal_msp.c` — Global MSP with SWD enabled (`NOJTAG`) and CAN1 GPIO/NVIC init
- `STM_FAR_ROLE.ioc` — Synced CubeMX project file (`Serial Wire`, `HSE 8 MHz → 72 MHz`, `250 kbps CAN`, `ABOM`, `AutoRetransmission`)

## Verification Status

- **Build:** v2 firmware full compile & link verified with `arm-none-eabi-gcc` (`-Wall -Wextra -Werror`); physical Blue Pill CAN bus test pending.
- **CubeMX Note:** `.ioc` is synced with `Core/Src/main.c` `USER CODE` blocks. If regenerating `MX_GPIO_Init`, set `PA0–PA3` GPIO Output Level to `High` in CubeMX to avoid an active-low boot glitch.
