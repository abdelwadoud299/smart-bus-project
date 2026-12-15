#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);                 // Node 2: CE=9, CSN=10 (try 7 if Pin 9 fails)
const byte address[6] = "BUS01";

void setup() {
  Serial.begin(9600);
  if (!radio.begin()) { Serial.println("NRF FAIL"); while (1); }
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_1MBPS);
  radio.setChannel(108);
  radio.openReadingPipe(1, address);
  radio.startListening();
  Serial.println("NODE 2 RX READY");
}

void loop() {
  if (radio.available()) {
    uint16_t value;
    radio.read(&value, sizeof(value));
    Serial.print("Received ");
    Serial.println(value);
  }
}
