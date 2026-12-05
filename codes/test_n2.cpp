#include <Ethernet.h>
#include <PubSubClient.h>
#include <SPI.h>

#define ETH_SCLK 15
#define ETH_MISO 14
#define ETH_MOSI 13
#define ETH_CS 16
#define ETH_RST 39

byte mac[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};
IPAddress ip(192, 168, 111, 193);   // the board
IPAddress broker(192, 168, 111, 1); // the laptop (Mosquitto)
const char *topic = "meter/data";   // where readings go

EthernetClient ethClient;
PubSubClient mqtt(ethClient);

unsigned long last = 0;
unsigned long lastTry = 0;
unsigned long counter = 0;
float kwh = 0;

void reconnect() {
  if (millis() - lastTry < 5000)
    return; // retry every 5 s
  lastTry = millis();
  Serial.print("Connecting to MQTT broker... ");
  if (mqtt.connect("esp32-jwell")) {
    Serial.println("connected");
  } else {
    Serial.print("failed, rc=");
    Serial.println(mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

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
}

void loop() {
  if (!mqtt.connected())
    reconnect();
  mqtt.loop();

  if (millis() - last >= 2000) {
    last = millis();

    // Simulated meter readings
    float v = 220.0 + random(-30, 31) / 10.0;
    float a = 3.0 + random(-50, 51) / 100.0;
    float w = v * a * 0.95;
    kwh += w * 2.0 / 3600000.0;

    char msg[96];
    snprintf(msg, sizeof(msg), "n=%lu,V=%.1f,A=%.2f,W=%.1f,kWh=%.4f", counter++,
             v, a, w, kwh);

    if (mqtt.connected())
      mqtt.publish(topic, msg);
    Serial.println(msg);
  }
}
