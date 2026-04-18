# Technical Specifications

## Protocol

### Data Format

Text-based protocol with line-delimited metrics:

```
CPU:<usage>,<temp>
C<core>:<usage>
GPU0:<usage>,<temp>
NPU0:<usage>,<temp>
MEM:<mem_usage>,<swap_usage>,<disk_usage>
---
```

### Example

```
CPU:45.2,62
C0:52
C1:48
C2:41
C3:55
C4:38
C5:42
C6:35
C7:40
GPU0:67,58
NPU0:0,45
MEM:72,12,85
---
```

## Implementation Details

### Sender (Rock 5B+)

**File:** `sender/main.cpp`

- Opens serial port at 115200 baud
- Reads from `/proc/stat` for CPU/core usage
- Reads from `/sys/class/thermal/thermal_zone*/temp` for temperatures
- Reads GPU frequency from sysfs for usage approximation
- Reads from `/proc/meminfo` for memory/swap
- Uses `statfs()` for disk usage
- Sends data every 1 second

**Data sources:**

| Metric | Source |
|--------|--------|
| CPU usage | `/proc/stat` (cpu line) |
| Core usage | `/proc/stat` (cpu0-cpu7 lines) |
| CPU temp | `/sys/class/thermal/thermal_zone0/temp` |
| GPU usage | `/sys/devices/platform/fb000000.gpu-panthor/devfreq/cur_freq` |
| GPU temp | `/sys/class/thermal/thermal_zone5/temp` |
| NPU temp | `/sys/class/thermal/thermal_zone6/temp` |
| Memory | `/proc/meminfo` (MemTotal, MemAvailable) |
| Swap | `/proc/meminfo` (SwapTotal, SwapFree) |
| Disk | `statfs("/")` |

### Display (ESP32-S3)

**File:** `TouchAnalyzer/TouchAnalyzer.ino`

- Uses both `Serial` and `HWCDC` for USB receive (ESP32-S3 bug workaround)
- Parses incoming lines and stores metrics
- Displays metrics with color coding
- Update interval: ~1 second

**Libraries:**

- Arduino_GFX_Library (for ST7789 display driver)

### ESP32-S3 USB CDC Bug

The ESP32-S3 USB CDC requires using BOTH `Serial` AND `HWCDC` objects to receive data. Using only one will result in dropped characters. See line 7-8 and 213-214 in `TouchAnalyzer.ino`:

```cpp
HWCDC USBSerial;
Serial.begin(115200);
USBSerial.begin(115200);
```

## Build Instructions

### Sender

```bash
mkdir -p sender/build
cd sender/build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### ESP32 Sketch

```bash
arduino-cli compile -b esp32:esp32:waveshare_esp32_s3_lcd_169 TouchAnalyzer/TouchAnalyzer.ino
arduino-cli upload -p /dev/ttyACM0 -b esp32:esp32:waveshare_esp32_s3_lcd_169 TouchAnalyzer/TouchAnalyzer.ino
```

## Service Configuration

**File:** `/etc/systemd/system/touchlcd-monitor.service`

```ini
[Unit]
Description=Touch LCD System Monitor Sender
After=dev-ttyACM0.device
Requires=dev-ttyACM0.device

[Service]
Type=simple
ExecStart=/usr/local/bin/sys_monitor_sender -p /dev/ttyACM0
Restart=always
RestartSec=5
StandardOutput=journal
StandardError=journal

[Install]
WantedBy=multi-user.target
```

## Display Layout

```
Line 1:      CPU: XX%  XX°C
Line 2:     C0:XX% C1:XX% C2:XX% C3:XX%
Line 3:     C4:XX% C5:XX% C6:XX% C7:XX%
Line 4:     GPU: XX%  XX°C   (if GPU active)
Line 5:     NPU: XX%  XX°C   (if NPU active)
Line 6:     RAM: XX%
Line 7:     SWP: XX%
Line 8:     DSK: XX%
```

Font size: 1 (8px height)
Line height: 18px
Starting Y position: 36px
Temperature column: X=70