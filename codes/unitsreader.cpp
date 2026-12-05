#include <Ethernet.h>
#include <PubSubClient.h>
#include <SPI.h>

#define ETH_SCLK 15
#define ETH_MISO 14
#define ETH_MOSI 13
#define ETH_CS 16
#define ETH_RST 39

#define DI2_PIN 5      // digital input 2
#define DEBOUNCE_MS 20 // ignore re-triggers closer than this

byte mac[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};
IPAddress ip(192, 168, 111, 193);   // the board
IPAddress broker(192, 168, 111, 1); // the laptop (Mosquitto)

EthernetClient ethClient;
PubSubClient mqtt(ethClient);

volatile uint32_t pulses = 0;
volatile uint32_t lastPulseMs = 0;

uint32_t reported = 0;  // bottles already reported
uint32_t hourCount = 0; // bottles in the current hour window
uint32_t hourNumber = 0;
unsigned long hourStart = 0;
unsigned long lastTry = 0;

void IRAM_ATTR onBottle() {
  uint32_t now = millis();
  if (now - lastPulseMs >= DEBOUNCE_MS) {
    pulses++;
    lastPulseMs = now;
  }
}

void reconnect() {
  if (millis() - lastTry < 5000)
    return; // retry every 5 s
  lastTry = millis();
  Serial.print("Connecting to MQTT broker... ");
  if (mqtt.connect("esp32-bottles")) {
    Serial.println("connected");
  } else {
    Serial.print("failed, rc=");
    Serial.println(mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(DI2_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(DI2_PIN), onBottle, FALLING);

  pinMode(ETH_RST, OUTPUT);
  digitalWrite(ETH_RST, LOW);
  delay(100);
  digitalWrite(ETH_RST, HIGH);
  delay(500);

  SPI.begin(ETH_SCLK, ETH_MISO, ETH_MOSI, ETH_CS);
  Ethernet.init(ETH_CS);
  Ethernet.begin(mac, ip);

  Serial.print("IP: ");
  Serial.println(Ethernet.localIP());

  mqtt.setServer(broker, 1883);
  hourStart = millis();
}

void loop() {
  if (!mqtt.connected())
    reconnect();
  mqtt.loop();

  // One message per bottle
  uint32_t p = pulses;
  while (reported < p) {
    reported++;
    hourCount++;
    char msg[64];
    snprintf(msg, sizeof(msg), "n=%lu hour_count=%lu", (unsigned long)reported,
             (unsigned long)hourCount);
    Serial.println(msg);
    if (mqtt.connected())
      mqtt.publish("bottles/event", msg);
  }

  // Every 60 minutes of uptime: publish the hour's total and restart it
  if (millis() - hourStart >= 3600000UL) {
    hourStart += 3600000UL;
    hourNumber++;
    char msg[64];
    snprintf(msg, sizeof(msg), "hour=%lu count=%lu total=%lu",
             (unsigned long)hourNumber, (unsigned long)hourCount,
             (unsigned long)reported);
    if (mqtt.connected())
      mqtt.publish("bottles/hour", msg);
    hourCount = 0;
  }
}
