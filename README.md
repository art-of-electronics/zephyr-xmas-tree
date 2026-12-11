# zephyr-xmas-tree

**Zephyr RTOS × Christmas × Embedded C**

Xmas Tree is a custom USB-powered Christmas desk decoration combining embedded software, PCB design and 3D printing. A mechanical gift-shaped button cycles through eleven lighting effects, while the golden star remains independently illuminated.

> “Why does a Christmas tree need an RTOS?”
>
> — Because Christmas is a real-time event.

## Gallery

![Xmas Tree](/applications/xmas_tree/doc/xmas-tree.webp)

## Hardware

| Component | Description |
|---|---|
| MCU | STM32F030F4P6, Arm Cortex-M0, 48 MHz |
| Memory | 16 KiB flash, 4 KiB RAM |
| LEDs | 12 WS2812B (one star and eleven baubles, as configured in the overlay) |
| Controls | Cherry MX mechanical switch |
| Power | USB-C, 5 V |
| Mechanical design | 3D-printed stand and gift-shaped keycap |

## Firmware

- **Zephyr RTOS 4.5.0** with two statically created worker threads for button polling and LED rendering.
- Custom WS2812B driver using cycle-timed Cortex-M0 assembly and GPIO BSRR writes, without SPI or DMA.
- Nominal 50 ms animation refresh delay and software button debouncing.
- Randomized bauble palette and Xorshift32 PRNG, seeded by mixing 32 internal temperature sensor ADC samples. A deterministic fallback seed is used if ADC initialization or sampling fails. This source has not been characterized for cryptographic use.

## Animation patterns

| Pattern | Description |
|---|---|
| Static | Steady multicolor illumination |
| Twinkle | Random on/off twinkling |
| Chase | Sequential illumination of baubles |
| Breathe | Periodic brightness ramp |
| Classic Red | Red LEDs with randomized brightness transitions |
| Classic Green | Green LEDs with randomized brightness transitions |
| Classic Blue | Blue LEDs with randomized brightness transitions |
| Classic White | White LEDs with randomized brightness transitions |
| Aurora | Phase-shifted RGB color transitions |
| Snowfall | Moving white light with a colored trail on green |
| Sparkle | Multicolor randomized brightness transitions |

## Repository structure

```text
applications/xmas_tree/   Application, configuration and LED driver
boards/eval/stm32/        Custom STM32F030 evaluation board definition
```

## Building and flashing

An initialized Zephyr workspace and a compatible Zephyr SDK are required. The commands below assume the repository is cloned into `~/VSCodeProjects/zephyr-xmas-tree` and the Zephyr workspace is at `~/zephyrproject`.

```bash
python3 -m venv ~/zephyrproject/.venv
source ~/zephyrproject/.venv/bin/activate
cd ~/zephyrproject

west build -p always \
$HOME/VSCodeProjects/zephyr-xmas-tree/applications/xmas_tree \
-b stm32f030_demo_v1_1 -- \
-DBOARD_ROOT=$HOME/VSCodeProjects/zephyr

west flash -r openocd
```

The application overlay configures PA0 for LED data, PA7 for the active-low button and the internal clock for 48 MHz operation. OpenOCD requires a compatible debug probe and appropriate host permissions.

## License

Apache License 2.0. See [LICENSE](LICENSE).

---

*Designed with passion. Powered by Zephyr. Made with a little Christmas magic.*
