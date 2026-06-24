#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include "esp32-hal-ledc.h"

uint8_t IRBUFFER[512];

#define IRRECIEVERPIN 39
#define IRTRANSMITTERPIN 16
SPIClass sd_spi(VSPI);
void setup() {
static uint64_t lastMicros;
pinMode(IRRECIEVERPIN, INPUT_PULLUP);
pinMode(IRTRANSMITTERPIN, OUTPUT);
Serial.begin(115200);
sd_spi.begin(18, 19, 23, 5);
SD.begin(5, sd_spi, 2500000);
if (!SD.exists("/IRrawSignals")) {
  SD.mkdir("/IRrawSignals");
}
if (SD.exists("/IRrawSignals/test.ir")) {
  SD.remove("/IRrawSignals/test.ir");
}
File file = SD.open("/IRrawSignals/test.ir", "w");
digitalWrite(IRTRANSMITTERPIN, 0);
while(millis() < 5000) {
  if (micros() - lastMicros >= 17) {
    lastMicros = micros();
    file.write(!digitalRead(IRRECIEVERPIN));
  }
}
file.close();
file = SD.open("/IRrawSignals/test.ir", "r");
const uint32_t fsize = file.size();
uint32_t position = 0;
while (file.available()) {
  position++;
  Serial.print((bool)file.read());
  file.seek(position);
}
Serial.println();
Serial.println("количество байт в файле: " + String(fsize) + " из 190000 ожидаемых  (192307)");
}

void loop() {
 
}

