# voice-assisted-robotic-arm
voice assisted robotic arm that moves to specific positions when user speaks in NL. it uses a web application to capture voice commands, which are sent via Bluetooth to an STM32 microcontroller. The STM32 then updates an OLED display and moves a robotic arm to a pre-defined position.

**Components:**
- **MCU:** STM32 NUCLEO-L4R5ZI-P
- **Bluetooth:** HC-06 Module
- **Display:** SSD1306 OLED (128x64, I2C)
- **Robot:** SOARM-101 Robotic Arm
- **Interface:** Web application for voice commands

## Hardware Connections

### HC-06 Bluetooth Module to STM32

The HC-06 is a 5V device, while the STM32 is 3.3V. You may use a voltage divider on the HC-06's transmit (TX) line, but we tested it without. The STM32 was tolerant of the overvoltage.

- **HC-06 VCC** -> **STM32 5V**
- **HC-06 GND** -> **STM32 GND**
- **HC-06 TXD** -> **STM32 PA3 (USART2_RX)**
- **HC-06 RXD** -> **STM32 PA2 (USART2_TX)**

**Voltage Divider:**
- Connect a 2kΩ resistor between HC-06 TXD and STM32 PA3.
- Connect a 1kΩ resistor between STM32 PA3 and GND.
- This steps the 5V signal down to a safe level for the 3.3V STM32 pin.

### SSD1306 OLED Display to STM32

- **OLED VCC** -> **STM32 3.3V**
- **OLED GND** -> **STM32 GND**
- **OLED SDA** -> **STM32 PB9 (I2C1_SDA)**
- **OLED SCL** -> **STM32 PB8 (I2C1_SCL)**

### Feetech STS3215 Servo Controller to STM32

The servos require an external 12V power supply. The controller board communicates with the STM32 over a half-duplex serial connection.

- **Controller GND** -> **STM32 GND**
- **Controller RXD** -> **STM32 PD9 (USART3_RX)**
- **Controller TXD** -> **STM32 PD8 (USART3_TX)**
- **Controller Power Jack** -> **12V DC Power Adapter** (capable of ~3-4A?)

**Warning:** Do not power the motors from the STM32 board.

## Software Setup

### STM32 Firmware

1.  Open the project in STM32CubeIDE.
2.  Built and flash the firmware to the board over ST-Link.

### Web Application (Ubuntu/Linux Recommended)

**Note:** The HC-06 module has poor compatibility with macOS. Use a Linux machine (like Ubuntu 18.04+) for the web app.

#### 1. Connect to Bluetooth

First, find your HC-06's MAC address.

```bash
bluetoothctl scan on
```

Then, pair, connect, and bind it to a serial port.

```bash
bluetoothctl pair <MAC_ADDRESS>
bluetoothctl connect <MAC_ADDRESS>
sudo rfcomm bind 0 <MAC_ADDRESS>
```

#### 2. Run the Web App

1.  Install dependencies:
   ```bash
   # Optionally use a conda environment
   cd webapp
   pip install pyserial flask flask-cors
   ```
2.  Start the server:
   ```bash
   python3 server.py
   ```
3.  Open `http://localhost:8000` in Google Chrome.

#### 3. Use the App

1.  Click **"Connect to HC-06 Bluetooth"**.
2.  Click **"Start Recording"** and speak a position (e.g., "up", "wave").
3.  The command will be sent to the STM32, and the OLED/robot will update.
