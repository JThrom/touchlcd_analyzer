# Touch LCD System Monitor

A system monitor display for the Rock 5B+ single-board computer using a Waveshare ESP32-S3 Touch LCD 1.69 device.

## Hardware

- **Display:** Waveshare ESP32-S3 Touch LCD 1.69 (240x280 IPS, ST7789V)
- **Host:** Rock 5B+ single-board computer
- **Connection:** USB serial (CDC ACM)

## Metrics Displayed

| Metric | Description | Temperature |
|--------|-------------|--------------|
| CPU | Overall CPU usage | CPU temp (thermal_zone0) |
| C0-C7 | Per-core CPU usage | - |
| GPU | GPU usage (frequency-based) | GPU temp (thermal_zone5) |
| NPU | NPU usage | NPU temp (thermal_zone6) |
| RAM | Memory usage | - |
| SWP | Swap usage | - |
| DSK | Root disk usage | - |

## Color Coding

**Usage values:**
- White: < 50%
- Yellow: 50-80%
- Red: > 80%

**Temperatures:**
- Cyan: < 50°C
- Yellow: 50-80°C
- Red: > 80°C

## Installation

### 1. Build the sender

```bash
./startup.sh build-sender
```

### 2. Flash the ESP32

```bash
./startup.sh flash
```

### 3. Install systemd service (optional)

```bash
sudo ./startup.sh install-service
```

## Usage

### Manual run

```bash
./startup.sh run-sender
```

### With custom serial port

```bash
./startup.sh run-sender -p /dev/ttyACM1
```

### Service commands

```bash
sudo systemctl start touchlcd-monitor
sudo systemctl status touchlcd-monitor
sudo journalctl -u touchlcd-monitor -f
```

## Project Structure

```
.
├── README.md              # This file
├── spec.md               # Technical specifications
├── startup.sh            # Build/flash/service script
├── sender/               # Rock 5B+ sender program
│   ├── main.cpp
│   └── CMakeLists.txt
├── TouchAnalyzer/       # ESP32 display sketch
│   ├── TouchAnalyzer.ino
│   └── pin_config.h
└── include/             # Headers (from sys-vis)
```

## Dependencies

- g++
- cmake
- arduino-cli with esp32:esp32:waveshare_esp32_s3_lcd_169 board
- GFX Library for Arduino

## Troubleshooting

**No data on display:**
- Check USB connection: `ls /dev/ttyACM*`
- Verify ESP32 is flashed: check serial monitor output
- Run sender manually to see error messages

**Build fails:**
- Ensure all dependencies are installed
- Run `cmake --version` and `g++ --version` to verify

**Service won't start:**
- Check serial port exists: `ls -l /dev/ttyACM0`
- View logs: `sudo journalctl -u touchlcd-monitor -n 50`