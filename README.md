# Two-Road Traffic Light System on X-NUCLEO-F103RB (CO3009)

A real-time two-road intersection traffic light controller with environmental monitoring (**DHT20**) and **16x2 I2C LCD** interface built on the **STM32F103RB** (**NUCLEO-F103RB**), driven entirely by an **O(1) Cooperative Task Scheduler** with zero `HAL_Delay()` calls.

---

## 1. Project Folder Structure

```text
Report_Microprocessors_Microcontrollers/
├── Core/
│   ├── Inc/                        # Header files (.h) - Layered module APIs
│   │   ├── main.h                  # GPIO pin & port definitions generated from .ioc
│   │   ├── global.h                # Shared FSM states, validated timings & timer IDs
│   │   ├── scheduler.h             # O(1) Cooperative Scheduler core (Relative Delay & One-shot)
│   │   ├── software_timer.h        # Multi-channel software countdown timers (10ms tick)
│   │   ├── button.h                # 3-sample button debouncing & auto-repeat long-press API
│   │   ├── traffic_light.h         # 2-bit ACLAB_HCMUT traffic light module driver API
│   │   ├── i2c_scan.h              # 7-bit I2C bus scanner & bus lockup recovery API
│   │   ├── dht20.h                 # Non-blocking DHT20 temperature/humidity driver API
│   │   ├── lcd.h                   # Flicker-free 16x2 I2C LCD driver API (PCF8574 / Grove)
│   │   ├── fsm_automatic.h         # Automatic timed 4-phase traffic light FSM API
│   │   ├── fsm_manual.h            # Single-button step Manual traffic control FSM API
│   │   ├── fsm_tuning.h            # Timing configuration FSM & constraint validator
│   │   ├── stm32f1xx_hal_conf.h    # STM32F1xx HAL peripheral configuration
│   │   └── stm32f1xx_it.h          # Interrupt Service Routine (ISR) prototypes
│   ├── Src/                        # Source files (.c) - Module implementations
│   │   ├── main.c                  # Peripheral init, Scheduler registration & Automatic FSM
│   │   ├── global.c                # Shared state & smart 2-line LCD status display
│   │   ├── scheduler.c             # IRQ-safe O(1) SCH_Update, Add/Delete/Dispatch & One-shot
│   │   ├── software_timer.c        # Software timer tick decrement engine
│   │   ├── button.c                # 30ms debounce filter, startup polarity detect & 200ms repeat
│   │   ├── traffic_light.c         # 2-bit state decoder (00:OFF, 01:YEL, 10:GRE, 11:RED)
│   │   ├── i2c_scan.c              # Scans 0x01..0x7F over I2C1 and logs diagnostics via UART2
│   │   ├── dht20.c                 # CRC-8 verified DHT20 driver using One-shot conversion read
│   │   ├── lcd.c                   # 4-bit PCF8574 (0x21/0x27/0x3F) & Grove (0x3E) LCD driver
│   │   ├── fsm_automatic.c         # Automatic 4-phase cycle & countdown logic
│   │   ├── fsm_manual.c            # Single-button 4-phase Manual stepping (holds indefinitely)
│   │   ├── fsm_tuning.c            # Live LED-blinking Tuning menu & R = G + Y validation
│   │   ├── stm32f1xx_hal_msp.c     # Low-level MSP init & STM32F103 I2C1 BUSY Errata workaround
│   │   └── stm32f1xx_it.c          # 10ms TIM2 ISR invoking SCH_Update()
│   └── Startup/
│       └── startup_stm32f103rbtx.s # Cortex-M3 vector table & startup routine
├── Drivers/                        # STMicroelectronics CMSIS & STM32F1xx HAL Drivers
├── Report_Microprocessors_Microcontrollers.ioc                   # STM32CubeMX hardware configuration file
├── STM32F103RBTX_FLASH.ld          # Flash & SRAM linker script for STM32F103RBTx
└── README.md                       # Build, flash, wiring, and operation guide
```

---

## 2. Hardware Pin Mapping

| Peripheral / Module | Shield Header | STM32 Pin | GPIO / Peripheral Mode | `.ioc` User Label |
| :--- | :--- | :--- | :--- | :--- |
| **Traffic Light 1 (`ROAD_1`)** | `D3 - D4` | `PB3`, `PB5` | `GPIO_Output` Push-Pull | `TL1_A`, `TL1_B` |
| **Traffic Light 2 (`ROAD_2`)** | `D5 - D6` | `PB4`, `PB10` | `GPIO_Output` Push-Pull | `TL2_A`, `TL2_B` |
| **Button 1 (Board 1 Left)** | `D7` | `PA8` | `GPIO_Input` Pull-Up | `BTN_1` (Mode / Select) |
| **Button 2 (Board 1 Right)** | `D8` | `PA9` | `GPIO_Input` Pull-Up | `BTN_2` (Save / Auto) |
| **Button 3 (Board 2 Left)** | `D9` | `PC7` | `GPIO_Input` Pull-Up | `BTN_3` (`-1s` / Road 1) |
| **Button 4 (Board 2 Right)** | `D10` | `PB6` | `GPIO_Input` Pull-Up | `BTN_4` (`+1s` / Road 2) |
| **Onboard USER Button** | `B1` (Blue) | `PC13` | `GPIO_Input` | `B1` |
| **Onboard Heartbeat LED** | `LD2` | `PA5` | `GPIO_Output` Push-Pull | `LD2` |
| **DHT20 Sensor & 16x2 LCD** | **I2C** (`D15`/`D14`) | `PB8` (SCL), `PB9` (SDA) | `I2C1` Remap (`AF_OD`, 100 kHz) | `I2C1_SCL`, `I2C1_SDA` |
| **Debug UART (ST-Link VCP)** | USB Mini-B | `PA2` (TX), `PA3` (RX) | `USART2` Async (`115200 8N1`) | `USART_TX`, `USART_RX` |

> **Hardware Notes:**
> - **DHT20** (7-bit address `0x38`) and **16x2 I2C LCD** (`0x21` default on OhStem/HCMUT kits, or `0x27`, `0x3F`, `0x3E`) share the **I2C1** bus (`PB8`/`PB9`).
> - Each **ACLAB_HCMUT Traffic Light Module** decodes 2-bit `(A, B)` signals as: `00 = OFF`, `01 = YELLOW`, `10 = GREEN`, `11 = RED`.

---

## 3. Build & Flash Instructions

1. **Import into STM32CubeIDE:**
   - Open **STM32CubeIDE** -> **File -> Open Projects from File System...** (or **Import -> Existing Projects into Workspace**).
   - Select the project directory containing `.project` and `Repor_MCU.ioc`, check `Repor_MCU`, and click **Finish**.

2. **Build the Firmware:**
   - Press **`Ctrl + B`** (or right-click the project -> **Build Project**) and verify `0 errors` in the build console.

3. **Flash & Run on NUCLEO-F103RB:**
   - Connect the **NUCLEO-F103RB** board via USB Mini-B (`SYS -> Debug` is configured as `Serial Wire`).
   - Click **Run** (green Play icon) to flash and start execution immediately. *(If using **Debug**, press **`F8` / Resume** when halted at `main()`).*
   - *(Optional)* Connect a Serial Monitor (`115200 8-N-1`) to the ST-Link Virtual COM Port to view the startup I2C address scan and live `2.5s` DHT20 telemetry logs.

---

## 4. System Operation Guide

### 4.1. Dual-Button Module Controls

| Button & Header | Automatic Mode (`AUTO`) | Manual Mode (`MANUAL`) | Timing Adjustment (`TUNING`) |
| :--- | :--- | :--- | :--- |
| **`BTN_1` (`D7` – Board 1 Left)** | Switch to **`MANUAL`** | Switch to **`TUNING`** | • **Short press**: Cycle `[RED]` -> `[GRN]` -> `[AMB]`<br>• **Long press (>= 1s)**: Cancel & return to `AUTO` |
| **`BTN_2` (`D8` – Board 1 Right)** | *(Active in Auto)* | **Exit to `AUTO`** | **Validate & Save**, then return to `AUTO` |
| **`BTN_3` (`D9` – Board 2 Left)** | — | **Step Traffic State** (`R1:R,R2:G` -> `R1:R,R2:Y` -> `R1:G,R2:R` -> `R1:Y,R2:R`) | **Decrease `-1s`** *(hold for `200ms` auto-repeat)* |
| **`BTN_4` (`D10` – Board 2 Right)** | — | — | **Increase `+1s`** *(hold for `200ms` auto-repeat)* |
| **`BTN_USER` (`PC13` Nucleo)** | Switch to `MANUAL` | Switch to `TUNING` | Cancel changes & return to `AUTO` |

### 4.2. LCD Display & Operating Modes

1. **Automatic Mode (`AUTO`):**
   - **Row 0**: Current mode, active signal (`R`/`G`/`Y`), and live countdown in seconds for both roads (`AUTO R1:05 G2:03`).
   - **Row 1**: Live temperature (`°C`) and relative humidity (`%`) sampled every `2.5s` from DHT20 (`T:28.5C  H:65.3%`).

2. **Manual Mode (`MANUAL`):**
   - Smoothly inherits the active signal state from `AUTO` and **holds each phase indefinitely** (including Yellow/Amber) without any automatic timeout.
   - Each press of **`BTN_3`** advances both traffic light modules by one step in the safe 4-phase ring:
     `[R1:R R2:G]` -> `[R1:R R2:Y]` -> `[R1:G R2:R]` -> `[R1:Y R2:R]` -> `[R1:R R2:G]`.
   - **Row 0** displays `MANU [R1:x R2:y]`, while **Row 1** continues displaying live **DHT20 temperature & humidity** (`T:28.5C  H:65.3%`).

3. **Timing Adjustment Mode (`TUNING`):**
   - Visually blinks the currently selected LED color at **`2 Hz` (`250ms`)** across the intersection (`[RED]` blinks Red, `[AMB]` blinks Yellow, and `[GRN]` blinks Green in alternating phase so both roads never display Green at the same instant).
   - Displays `TUNE [RED] : 05s` on Row 0 and all three draft durations `R:05 G:03 Y:02` on Row 1.

### 4.3. Timing Validation Constraints

Pressing **`BTN_2` (Save)** in `TUNING` validates two mandatory traffic engineering rules:
1. **Cycle Balance Invariant:**
   $$T_{\text{Red}} = T_{\text{Green}} + T_{\text{Amber}}$$
2. **Minimum & Maximum Phase Bounds:**
   $$T_{\text{Red}} \ge 5\text{s}, \quad T_{\text{Green}} \ge 3\text{s}, \quad T_{\text{Amber}} \ge 2\text{s}, \quad T_{\text{Max}} \le 99\text{s}$$

- **Valid Configuration:** Updates `g_time_red`, `g_time_green`, `g_time_amber`, displays `SAVED! R=G+Y OK` for `1s`, and restarts `AUTO` with the new cycle.
- **Invalid Configuration:** Rejects changes, preserves previous valid timings, and displays **`ERR: R != G + Y`** (or `ERR: R>=5 G3 Y2`) alongside `KEEP Rxx Gxx Yxx` for `2s` before returning safely to `AUTO` (or press `BTN_1`/`BTN_3`/`BTN_4` within `2s` to continue editing immediately).
