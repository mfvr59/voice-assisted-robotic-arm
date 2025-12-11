# voice-assisted-robotic-arm
voice assisted robotic arm that moves to specific positions when user speaks in NL. it uses a web application to capture voice commands, which are sent via Bluetooth to an STM32 microcontroller. The STM32 then updates an OLED display and moves a robotic arm to a pre-defined position.

**components:**
- **MCU:** STM32 NUCLEO-L4R5ZI-P
- **bluetooth:** HC-06 Module
- **display:** SSD1306 OLED (128x64, I2C)
- **robot:** SOARM-101 Robotic Arm
- **interface:** web application for voice commands

## hardware connections

### HC-06 bluetooth module to STM32

the HC-06 is a 5V device, while the STM32 is 3.3V. you may use a voltage divider on the HC-06's transmit (TX) line. the STM32 was tolerant of the overvoltage.

- **HC-06 VCC** -> **STM32 5V**
- **HC-06 GND** -> **STM32 GND**
- **HC-06 TXD** -> **STM32 PA3 (USART2_RX)**
- **HC-06 RXD** -> **STM32 PA2 (USART2_TX)**

### SSD1306 OLED display to STM32

- **OLED VCC** -> **STM32 3.3V**
- **OLED GND** -> **STM32 GND**
- **OLED SDA** -> **STM32 PB9 (I2C1_SDA)**
- **OLED SCL** -> **STM32 PB8 (I2C1_SCL)**

### Feetech STS3215 Servo Controller to STM32

The servos require an external 12V power supply. the controller board communicates with the STM32 over a half-duplex serial connection.

- **Controller GND** -> **STM32 GND**
- **Controller RXD** -> **STM32 PD9 (USART3_RX)**
- **Controller TXD** -> **STM32 PD8 (USART3_TX)**
- **Controller Power Jack** -> **12V DC Power Adapter** (capable of ~3-4A?)

**warning:** do not power the motors from the STM32 board.

## software setup

### STM32 firmware

1.  open the project in STM32CubeIDE.
2.  built and flash the firmware to the board over ST-Link.

### web application (Ubuntu/Linux recommended)

**note:** the HC-06 module has poor compatibility with macOS. use a Linux machine (like Ubuntu 18.04+) for the web app.

#### 1. connect to bluetooth

first, find your HC-06's MAC address.

```bash
bluetoothctl scan on
```

then, pair, connect, and bind it to a serial port.

```bash
bluetoothctl pair <MAC_ADDRESS>
bluetoothctl connect <MAC_ADDRESS>
sudo rfcomm bind 0 <MAC_ADDRESS>
```

#### 2. run the web app

1.  install dependencies:
   ```bash
   # Optionally use a conda environment
   cd webapp
   pip install pyserial flask flask-cors
   ```
2.  start the server:
   ```bash
   python3 server.py
   ```
3.  open `http://localhost:8000` in Google Chrome.

#### 3. use the app

1.  Click **"Connect to HC-06 Bluetooth"**.
2.  Click **"Start Recording"** and speak a position (e.g., "up", "wave").
3.  The command will be sent to the STM32, and the OLED/robot will update.
