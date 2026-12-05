#include <Ethernet.h>
#include <SPI.h>

#define ETH_SCLK 15
#define ETH_MISO 14
#define ETH_MOSI 13
#define ETH_CS 16
#define ETH_RST 39

byte mac[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};
IPAddress ip(192, 168, 50, 2);

unsigned long last = 0;

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);
}

void loop() {
  // Receive: echo whatever you type
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();
    Serial.print("Received: ");
    Serial.println(msg);
  }

  // Every second: blink and report
  if (millis() - last >= 1000) {
    last = millis();
    digitalWrite(2, !digitalRead(2));
    Serial.printf("alive, uptime %lu s\n", last / 1000);
  }
}
