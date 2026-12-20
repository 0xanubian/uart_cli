## Description

An interrupt-driven UART CLI tool for the `STM32F401CCU6` ("Black Pill"), written **entirely in register level (with no HAL, no LL, only CMSIS device headers)**. A serial terminal on the PC talks to the board (using `FT232RL`): you type commands, the firmware parses them and executes the command and prints the output on screen. It can control the onboard-LED, reports uptime, reads a potentiometer through the ADC, counts the number of times the EXTI button is pressed (implemented with a debouncing logic).

![working demo vide](docs/uart.gif)

*the two frames may seem out of sync. For a better demo build and run on you own machine. This is not a very accurate representation*

## Specifications

#### Summary

| Specs          | Description                                                             |
| -------------- | ----------------------------------------------------------------------- |
| Project type   | Bare-metal embedded firmware (no RTOS, no HAL)                          |
| Target MCU     | STM32F401CCU6, Arm Cortex-M4F                                           |
| Flash / SRAM   | 256 KB / 64 KB                                                          |
| System clock   | 84 MHz from HSE+PLL                                                     |
| Host interface | UART via USB-serial adapter (FT232RL, set to 3.3 V logic)               |
| Debug / flash  | ST-Link V2 over SWD, GDB multiarch                                      |
| Language       | C (GNU11)                                                               |
| Toolchain      | `arm-none-eabi-gcc`, CMake + Ninja (STM32CubeIDE CMake template layout) |
| Vendor code    | CMSIS headers only (cloned into the `vendor/` directory)                |

#### Features
- Interrupt-driven UART **receive** and **transmit** (USART1)
- Line-based command parser with command dispatch
- Character echo while typing
- LED control: `led on`, `led off`, `led status`
- `uptime`: time since reset in milliseconds
- `adc read`: register-level single conversion of a potentiometer(trimpot) on ADC1
- External-interrupt (EXTI) button input with timer-based debouncing

## circuit Diagram

![circuit diagram](./docs/uart_cli_circuit.png)

## Design characteristics

#### Peripheral Usage
| peripheral  | Configuration                                                                                                      | Usage                           |
| ----------- | ------------------------------------------------------------------------------------------------------------------ | ------------------------------- |
| UART1       | baud rate: 115200, 8 data-bits, 0 parity bit, 1 stop bit<br>`TX`: `PA9` and `RX`: `PA10`, `RXNE` and `TXE` enabled | to communicate with the console |
| ADC1        | channel 1 on `PA1`, 84 cycles sampling time, ADC clock: PCLK/4, 12 bit                                             | to read trimpot's potential     |
| GPIO-LED    | `PC13`, push-pull output, active low                                                                               | to control LED output           |
| EXTI button | `PB0`, input with pull down, interrupt at falling edge                                                             | button pressed count            |
| TIMx        | one pulse mode, period: 20ms                                                                                       | for button debouncing logic     |
| SysTick     | 1ms tick                                                                                                           | to count uptime since reset     |
| NVIC        | see priority table below                                                                                           | interrupt setup                 |

| interrupt | priority |
| --------- | -------- |
| UART      | 2        |
| SysTick   | 1        |
| EXTI      | 4        |
| TIMx      | 3        |

#### Command reference
```
help: print the help message
led: turn the internal led on or off. Syntax: led on OR led off
echo: echo or print a word
btnc: prints the button pressed counter. Press the button on the breadboard to increase its counter
uptime: prints the time since which the program has been running
adc: read data from a trimpot. Syntax: adc read"
```
#### working of the CLI
- You interact with the MCU using UART based CLI by entering commands. The main loop fires the UART interrupt and the UART fills up a **ring buffer** and when a newline character is entered, it parses the line and executes the corresponding command. When the CLI prints back at the terminal, it fills another ring buffer and fires the UART interrupt and the UART prints to the terminal. Any overflow character is ignored.
- When you enter the `echo` command the MCU echo backs the string entered after the echo command.
- The led command offers 3 options: status, on and off. status option checks the `ODR` register and prints whether the LED is turned on or off. The on command resets the pin thus turning it on. And off command sets the pin thus turning it off.
- At the start of main loop `SysTick` timer is turned on and after every 1ms the handler for `SysTick` interrupt  increments the time count. And when the user enters the uptime command, the command handlers convert it into seconds and prints the uptime.
- EXTI button is connected to `PB0` and set to pull up so by default it reads high voltage. When the button is pressed it connects the pin to ground and at the falling edge, the EXTI interrupt is fired which clears the pending bit, mask the line and starts the timer. After 20ms the timer interrupt is fired and it increment the button pressed counter if the pin is still low and clears the pending bit and unmask the EXTI line.
- The trimpot is connected to 3.3 volt pin, ground pin and `PA1`. When the user enters the adc read command, it converts the trimpot'ss analogue input to digital input and prints the output.

## Source guide
```
uart_cli/
├── Sources/
│   ├── main.c        # init sequence, main loop
│   ├── uart.c        # USART1 init, RX/TX ISR, buffers, puts and gets
│   ├── command.c     # line handling, parser, command dispatch, LED control
│   ├── adc.c         # ADC1 init and polled single conversion on PA1
│   ├── systick.c     # systick timer init and time counter
│   ├── exti.c        # EXTI interrupt + debounce timer
│   └── init.c        # clock init and led init
├── Startup/          # startup code and vector table
├── vendor/           # CMSIS headers (device + core)
├── Include/          # headers for all the .c files
├── STM32F401CCUX_FLASH.ld   # linker script
├── CMakeLists.txt
├── CMakePresets.json        # Ninja build presets
└── docs/                    # circuit diagram, demo media
```

## Build sequence

```bash
# first clone this repo
git clone https://github.com/0xanubian/uart_cli.git
cd uart_cli/

# then clone and setup the CMSIS headers
mkdir -p vendor && cd vendor
git clone --depth 1 https://github.com/STMicroelectronics/cmsis_device_f4
git clone --depth 1 https://github.com/STMicroelectronics/cmsis_core
cd ..
cp vendor/cmsis_device_f4/Source/Templates/system_stm32f4xx.c Sources/

# build the project
cmake --list-presets
cmake --preset Debug
cmake --build --preset Debug

# flash the .elf to your board
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg   -c "program Debug/uart_cli.elf verify reset exit"

# connect to the board using picocom
picocom -b 115200 /dev/ttyUSB0
```
