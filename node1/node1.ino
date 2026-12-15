#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 8);                  // Node 1: CE=9, CSN=8
const byte address[6] = "BUS01";
uint16_t counter = 0;

void setup() {
  Serial.begin(9600);
  if (!radio.begin()) { Serial.println("NRF FAIL"); while (1); }
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_1MBPS);
  radio.setChannel(108);
  radio.openWritingPipe(address);
  radio.stopListening();
  Serial.println("NODE 1 TX READY");
}

void loop() {
  bool ok = radio.write(&counter, sizeof(counter));
  Serial.print("Sent ");
  Serial.print(counter);
  Serial.println(ok ? " ACK" : " NO-ACK");
  counter++;
  delay(1000);
}
