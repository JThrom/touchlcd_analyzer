#include <Arduino.h>
#include "Arduino_GFX_Library.h"
#include "pin_config.h"
#include <Wire.h>
#include "HWCDC.h"

HWCDC USBSerial;

Arduino_DataBus *bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI);

Arduino_GFX *gfx = new Arduino_ST7789(bus, LCD_RST /* RST */,0 /* rotation */, true /* IPS */, LCD_WIDTH, LCD_HEIGHT, 0, 20, 0, 0);

int16_t w, h, text_size;

float cpu_usage = 0;
float cpu_temp = 0;
float gpu_usage = 0;
float gpu_temp = 0;
float npu_usage = 0;
float npu_temp = 0;
int core_usage[8] = {0};
bool cores_received = false;
float mem_usage = 0;
float swap_usage = 0;
float disk_usage = 0;

uint16_t getUsageColor(float value) {
  if (value >= 80) return RGB565_RED;
  if (value >= 50) return RGB565_YELLOW;
  return RGB565_WHITE;
}

uint16_t getTempColor(float value) {
  if (value >= 80) return RGB565_RED;
  if (value >= 50) return RGB565_YELLOW;
  return RGB565_CYAN;
}

bool data_received = false;
String buffer = "";

void setup() {
  Serial.begin(115200);
  USBSerial.begin(115200);
  Serial.println("System Monitor Display");

#ifdef GFX_EXTRA_PRE_INIT
  GFX_EXTRA_PRE_INIT();
#endif

#if defined(LCD_PWR_PIN)
  pinMode(LCD_PWR_PIN, OUTPUT);
  digitalWrite(LCD_PWR_PIN, HIGH);
#endif

  if (!gfx->begin()) {
    Serial.println("gfx->begin() failed!");
  }
  w = gfx->width();
  h = gfx->height();
  text_size = (h < 100) ? 1 : 2;
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);

  gfx->fillScreen(RGB565_BLACK);
  gfx->setTextSize(text_size);
  gfx->setTextColor(RGB565_ORANGE);
  gfx->setCursor(10, 10);
  gfx->print("Waiting for");
  gfx->setCursor(10, 10 + text_size * 8);
  gfx->print("data...");
}

void parseLine(String line) {
  line.trim();
  if (line.startsWith("CPU:")) {
    int comma = line.indexOf(',');
    if (comma > 0) {
      cpu_usage = line.substring(4, comma).toFloat();
      cpu_temp = line.substring(comma + 1).toFloat();
      data_received = true;
    }
  } else if (line.startsWith("GPU0:")) {
    int comma = line.indexOf(',');
    if (comma > 0) {
      gpu_usage = line.substring(5, comma).toFloat();
      gpu_temp = line.substring(comma + 1).toFloat();
      data_received = true;
    }
  } else if (line.startsWith("NPU0:")) {
    int comma = line.indexOf(',');
    if (comma > 0) {
      npu_usage = line.substring(5, comma).toFloat();
      npu_temp = line.substring(comma + 1).toFloat();
      data_received = true;
    }
  } else if (line.charAt(0) == 'C') {
    int coreIdx = line.charAt(1) - '0';
    if (coreIdx >= 0 && coreIdx <= 7) {
      int colonPos = line.indexOf(':');
      if (colonPos > 0) {
        core_usage[coreIdx] = line.substring(colonPos + 1).toInt();
        cores_received = true;
      }
    }
  } else if (line.startsWith("MEM:")) {
    int comma1 = line.indexOf(',');
    int comma2 = line.indexOf(',', comma1 + 1);
    if (comma1 > 0 && comma2 > 0) {
      mem_usage = line.substring(4, comma1).toFloat();
      swap_usage = line.substring(comma1 + 1, comma2).toFloat();
      disk_usage = line.substring(comma2 + 1).toFloat();
      data_received = true;
    }
  }
}

void displayMetrics() {
  gfx->fillScreen(RGB565_BLACK);
  
  int16_t y = 36;
  int16_t line_height = 18;
  int16_t col2 = 70;
  
  gfx->setTextSize(1);
  
  gfx->setTextColor(RGB565_ORANGE);
  gfx->setCursor(5, y);
  gfx->print("CPU:");
  
  gfx->setTextColor(getUsageColor(cpu_usage));
  gfx->print((int)(cpu_usage + 0.5));
  gfx->print("%");
  
  gfx->setTextColor(getTempColor(cpu_temp));
  gfx->setCursor(col2, y);
  gfx->print((int)(cpu_temp + 0.5));
  gfx->print("C");
  y += line_height;
  
  gfx->setTextColor(RGB565_ORANGE);
  for (int i = 0; i < 8; i++) {
    gfx->setCursor(5 + (i % 4) * 55, y + (i / 4) * line_height);
    gfx->print("C");
    gfx->print(i);
    gfx->print(":");
    gfx->setTextColor(getUsageColor(core_usage[i]));
    gfx->print(core_usage[i]);
    gfx->print("%");
    gfx->setTextColor(RGB565_ORANGE);
  }
  y += line_height * 2;
  
  if (gpu_usage > 0 || gpu_temp > 0) {
    gfx->setTextColor(RGB565_ORANGE);
    gfx->setCursor(5, y);
    gfx->print("GPU:");
    gfx->setTextColor(getUsageColor(gpu_usage));
    gfx->print((int)(gpu_usage + 0.5));
    gfx->print("%");
    
    gfx->setTextColor(getTempColor(gpu_temp));
    gfx->setCursor(col2, y);
    gfx->print((int)(gpu_temp + 0.5));
    gfx->print("C");
    y += line_height;
  }
  
  if (npu_usage > 0 || npu_temp > 0) {
    gfx->setTextColor(RGB565_ORANGE);
    gfx->setCursor(5, y);
    gfx->print("NPU:");
    gfx->setTextColor(getUsageColor(npu_usage));
    gfx->print((int)(npu_usage + 0.5));
    gfx->print("%");
    
    gfx->setTextColor(getTempColor(npu_temp));
    gfx->setCursor(col2, y);
    gfx->print((int)(npu_temp + 0.5));
    gfx->print("C");
    y += line_height;
  }
  
  if (mem_usage > 0 || swap_usage > 0 || disk_usage > 0) {
    gfx->setTextColor(RGB565_ORANGE);
    gfx->setCursor(5, y);
    gfx->print("RAM:");
    gfx->setTextColor(getUsageColor(mem_usage));
    gfx->print((int)(mem_usage + 0.5));
    gfx->print("%");
    y += line_height;
    
    gfx->setTextColor(RGB565_ORANGE);
    gfx->setCursor(5, y);
    gfx->print("SWP:");
    gfx->setTextColor(getUsageColor(swap_usage));
    gfx->print((int)(swap_usage + 0.5));
    gfx->print("%");
    y += line_height;
    
    gfx->setTextColor(RGB565_ORANGE);
    gfx->setCursor(5, y);
    gfx->print("DSK:");
    gfx->setTextColor(getUsageColor(disk_usage));
    gfx->print((int)(disk_usage + 0.5));
    gfx->print("%");
  }
}

void loop() {
  static int rx_count = 0;
  
  while (Serial.available() || USBSerial.available()) {
    int c = Serial.available() ? Serial.read() : USBSerial.read();
    if (c >= 0) {
      rx_count++;
      buffer += (char)c;
      if (c == '\n') {
        parseLine(buffer);
        buffer = "";
      }
    }
  }
  
  static int displayCount = 0;
  if (data_received) {
    if (cores_received) {
      displayMetrics();
    } else {
      static int waitCounter = 0;
      waitCounter++;
      if (waitCounter > 30) {
        displayMetrics();
        waitCounter = 0;
      }
    }
    data_received = false;
    cores_received = false;
    rx_count = 0;
  }
  
  delay(100);
}

