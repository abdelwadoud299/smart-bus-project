# Smart Bus Queue System: Incremental Build and Test Plan

> **How to use this file:** Give it to an AI agent at the start of a chat (see the prompt in Section 1). The agent works through the phases one at a time, and you only move on when a phase passes.

---

## 1. Prompt to give the agent

Paste this first, then attach this file:

```
You are my embedded-systems lab guide. Read the attached SMART_BUS_TEST_PLAN.md.
We will build and test my two-Arduino Smart Bus system ONE PHASE AT A TIME.

Rules:
1. Start at the first phase not marked PASS. Never jump ahead.
2. For each phase give me, in this order: Goal, Parts needed, Wiring (pin by pin),
   a small test sketch, Expected result, then STOP and wait for me.
3. Give only ONE phase's instructions per message. Keep each message short enough to follow with a breadboard in front of me.
4. After I report the result, either confirm PASS and update the progress tracker,
   or troubleshoot using the phase's checklist. Ask me for exact serial output or
   a description of what I see, and do not guess.
5. Never rewrite the whole project at once. Only add the new part to what already passed.
6. Warn me before anything that can damage hardware (3.3 V vs 5 V, power, shorts).
7. If something in this plan conflicts with my actual hardware, tell me and ask.
8. Keep a running "Progress Tracker" and re-print it after each PASS.

Begin with Phase 0.
```

---

## 2. Project summary

A two-board **Smart Bus Queue System**.

| | Node 1: Controller | Node 2: Remote display |
|---|---|---|
| Board | Arduino Uno/Nano (ATmega328) | Arduino Uno/Nano |
| Role | Reads RFID cards, keeps the FIFO queue, runs the gate servo, handles the buttons | Shows bus status on its own LCD, with LEDs and a buzzer |
| Link | **NRF24L01 (transmitter)** | **NRF24L01 (receiver)** |

**Behaviour of Node 1 (existing code):**
1. **Registration phase:** each new RFID card is added to a FIFO queue, up to `MAX_SEATS = 5`. A duplicate UID gets a red LED and a beep. A 6th card gets a longer beep.
2. **First press of the "Bus Arrived" button:** `busArrived = true` and scanning stops.
3. **Each later press:** `boardNextPassenger()` takes the next UID, opens the servo gate (90°) for 1.5 s and closes it (0°). `boardedCount++`. The red LED comes on when the bus is full.
4. **Reset button:** clears everything.
5. **After every state change:** it sends the status to Node 2.

**Behaviour of Node 2 (existing code):**
- Validates the data: ranges, `boarded <= registered`, `seats == MAX_SEATS - boarded`.
- Shows Registered, Boarded, Seats and Status on a 20x4 LCD.
- Seats = 0: red LED on, low tone. Otherwise green LED on, with a short beep if the status is `ARRIVED`.

### What changes in this plan
The current code sends `STATUS,a,b,c,STATE` as text over the **wired Serial** link (pins 0/1). The goal is to replace that with an **NRF24L01 wireless link**. That is why the NRF is tested first.

---

## 3. Components and pin map

### 3.1 Components
- 2x Arduino Uno/Nano
- 2x NRF24L01 (non-PA, or PA+LNA with a separate supply)
- 2x 10 µF to 100 µF capacitors (across NRF VCC/GND, **very important**)
- 2x 20x4 LCD (HD44780, parallel 4-bit mode as in the current code)
- MFRC522 RFID reader + cards/tags (Node 1)
- SG90-type servo (Node 1)
- LEDs (red and green on each node) + 220 Ω resistors
- Buzzers (1 per node)
- 2 push buttons (Node 1)
- Breadboards, jumper wires, USB cables, 10 kΩ potentiometer or fixed resistor for LCD contrast

### 3.2 Pin budget problem on Node 1
Node 1 already uses nearly every Uno pin:

`2, 3, 4, 5, 6, 7, 9, 10, A0, A1, A2, A3, A4, A5` (plus 11/12/13 for SPI). Only pin **8** is free (0/1 are Serial/USB). The NRF24L01 needs two extra pins (**CE** and **CSN**), so something has to give.

**Decision for the agent to confirm with the user in Phase 0:**

| Option | Change | Pros / cons |
|---|---|---|
| **A (default)** | Wire the MFRC522 **RST pin to 3.3 V** and use `MFRC522::UNUSED_PIN` in code. This frees pin 9. | No LCD change. The library does a soft reset. Needs a recent MFRC522 library. |
| **B** | Replace Node 1's parallel LCD with an **I2C LCD backpack** (A4/A5). | Frees A0, A1, A3, 2. Cleaner wiring, but changes the LCD code on Node 1. |

The pin maps below assume **Option A**. The agent must ask the user which option they want before wiring.

### 3.3 Proposed pin map (Option A)

**Node 1 (Controller)**

| Function | Pin |
|---|---|
| MFRC522 SS | 10 |
| MFRC522 RST | not used (tie to 3.3 V) |
| NRF24L01 CE | 9 |
| NRF24L01 CSN | 8 |
| SPI SCK / MISO / MOSI (shared by RFID and NRF) | 13 / 12 / 11 |
| Bus Arrived button | 3 (INPUT_PULLUP to GND) |
| Reset button | 4 (INPUT_PULLUP to GND) |
| Green LED | 5 |
| Red LED | 7 |
| Buzzer | A2 |
| Servo signal | 6 |
| LCD RS, E, D4, D5, D6, D7 | A0, 2, A1, A3, A4, A5 (as in the current code: `LiquidCrystal(A0, A1, A3, A4, A5, 2)` means RS=A0, E=A1, D4=A3, D5=A4, D6=A5, D7=2. **Check the argument order against your real wiring** because the pin order in that line is `rs, enable, d4, d5, d6, d7`.) |

**Node 2 (Remote display)**

| Function | Pin |
|---|---|
| NRF24L01 CE | 9 |
| NRF24L01 CSN | 10 |
| SPI SCK / MISO / MOSI | 13 / 12 / 11 |
| Green LED | 5 |
| Red LED | 6 |
| Buzzer | 7 |
| LCD (`LiquidCrystal(A0, A1, A2, A3, A4, A5)`) | RS=A0, E=A1, D4=A2, D5=A3, D6=A4, D7=A5 |

### 3.4 NRF24L01 wiring (identical on both nodes except CE/CSN)

| NRF pin | Connect to |
|---|---|
| GND | GND |
| VCC | **3.3 V ONLY** (never 5 V) |
| CE | per node table above |
| CSN | per node table above |
| SCK | 13 |
| MOSI | 11 |
| MISO | 12 |
| IRQ | not connected |

**Critical NRF rules (the agent must repeat these in Phase 2):**
1. Use 3.3 V. The signal pins tolerate 5 V, but VCC does not.
2. Solder or clip a **10 µF to 100 µF capacitor directly across the NRF's VCC and GND**. Most "not working" cases are caused by missing decoupling.
3. The Uno's 3.3 V pin is weak. If the module is flaky, use an NRF adapter board with its own regulator.
4. PA+LNA (long antenna) modules need their own supply, not the Arduino's 3.3 V pin.
5. Both radios use the same SPI bus as the MFRC522 on Node 1. Each has its own CS/CSN pin, and unused chips must stay deselected (CS HIGH).

---

## 4. Packet design (replaces the `STATUS,...` text string)

The agent should introduce this in Phase 7 and not earlier.

```cpp
struct BusPacket {
  uint8_t version;      // protocol version, start at 1
  uint8_t sequence;     // increments per packet, lets Node 2 spot loss
  uint8_t registered;   // 0..5
  uint8_t boarded;      // 0..5
  uint8_t seatsLeft;    // 0..5 (must equal 5 - boarded)
  uint8_t state;        // 0 = WAITING, 1 = ARRIVED
};
```

Node 2 keeps the same validation rules as today. It also tracks the **time since the last valid packet** to show "LINK LOST" if nothing arrives for a few seconds. Node 1 sends the current state on every change **and** as a heartbeat (about every 1 to 2 s).

Radio settings to use on both sides: `RF24_250KBPS`, `RF24_PA_LOW` for bench testing, channel 108 (away from Wi-Fi), 5-byte address such as `"BUS01"`.

---

## 5. Progress tracker

Re-print this after every phase.

| Phase | Name | Status |
|---|---|---|
| 0 | Prep, pin decision, library install | ☐ |
| 1 | Each board alone: upload + Serial sanity | ☐ |
| 2 | NRF24L01 detection (each board separately) | ☐ |
| 3 | NRF24L01 one-way link (Node 1 to Node 2) | ☐ |
| 4 | LCD on Node 2 | ☐ |
| 5 | LCD on Node 1 | ☐ |
| 6 | LEDs + buzzer (both nodes) | ☐ |
| 7 | Buttons (Node 1) | ☐ |
| 8 | Servo gate (Node 1) | ☐ |
| 9 | RFID reader (Node 1) | ☐ |
| 10 | RFID + NRF on the shared SPI bus | ☐ |
| 11 | Node 1 logic alone (queue, boarding, reset) | ☐ |
| 12 | Packet format over NRF + Node 2 display | ☐ |
| 13 | Full integration | ☐ |
| 14 | Edge cases + reliability | ☐ |
| 15 | Cleanup + final code | ☐ |

Mark each phase **PASS** only when its pass criteria are met and the user confirms.

---

## 6. Phases

Every phase has: **Goal, Wiring, Test, Pass criteria, If it fails.**

### Phase 0: Preparation
- **Goal:** Confirm hardware, choose Option A or B for Node 1 pins, install libraries.
- **Agent asks the user:** Which boards (Uno/Nano)? NRF type (plain or PA+LNA)? LCD type (parallel or I2C)? Which pin option? Which Arduino IDE version?
- **Libraries (Library Manager):** `RF24` by TMRh20, `MFRC522` by GithubCommunity, `LiquidCrystal` (built in), `Servo` (built in).
- **Pass:** The user has the parts, the libraries are installed, and the pin option is decided.

### Phase 1: Each board alone
- **Goal:** Prove each Arduino uploads and runs.
- **Test:** Upload a sketch that blinks the built-in LED and prints `"NODE 1 OK"` / `"NODE 2 OK"` every second at 9600 baud. Label the boards physically as Node 1 and Node 2.
- **Pass:** Both boards upload and print in the Serial Monitor.
- **If it fails:** Check the cable (data cable, not charge-only), board and port selection, and the CH340 driver on clones.

### Phase 2: NRF24L01 detection (one module at a time)
- **Goal:** Confirm each radio is wired correctly, powered correctly and talks over SPI. **Nothing else is connected yet.**
- **Wiring:** Section 3.4. Only the NRF is connected, plus the capacitor. On Node 1 use CE=9, CSN=8. On Node 2 use CE=9, CSN=10.
- **Test sketch** (change `CE`/`CSN` per node):

```cpp
#include <SPI.h>
#include <RF24.h>

#define CE_PIN  9
#define CSN_PIN 8      // Node 2: use 10

RF24 radio(CE_PIN, CSN_PIN);

void setup() {
  Serial.begin(9600);
  delay(500);

  if (!radio.begin()) {
    Serial.println("NRF NOT RESPONDING (begin failed)");
    while (1);
  }

  if (radio.isChipConnected()) {
    Serial.println("NRF CHIP DETECTED - PASS");
  } else {
    Serial.println("NRF CHIP NOT CONNECTED - FAIL");
  }

  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(108);

  Serial.print("Channel read back: ");
  Serial.println(radio.getChannel());      // should print 108
  Serial.print("Data rate read back: ");
  Serial.println(radio.getDataRate());     // 250KBPS enum value
}

void loop() {}
```

- **Pass:** Each of the two modules prints `NRF CHIP DETECTED - PASS` and channel 108.
- **If it fails (checklist):**
  1. Is VCC on **3.3 V**?
  2. Is the capacitor installed?
  3. MOSI/MISO not swapped? (11 = MOSI, 12 = MISO)
  4. CE and CSN match the `#define`s in the sketch?
  5. Dupont wires are often bad. Swap them.
  6. Try the other module. One may be faulty or a counterfeit.
  7. If an adapter board is available, use it.

### Phase 3: NRF24L01 one-way link
- **Goal:** Node 1 transmits, Node 2 receives, wirelessly.
- **Setup:** Both boards on the bench, 1 to 2 m apart, powered by two USB ports (two Serial Monitors, or two IDE windows). Still nothing else attached.
- **TX sketch (Node 1):**

```cpp
#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 8);                  // CE, CSN
const byte address[6] = "BUS01";
uint16_t counter = 0;

void setup() {
  Serial.begin(9600);
  if (!radio.begin()) { Serial.println("NRF FAIL"); while (1); }
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(108);
  radio.openWritingPipe(address);
  radio.stopListening();
  Serial.println("TX READY");
}

void loop() {
  bool ok = radio.write(&counter, sizeof(counter));
  Serial.print("Sent ");
  Serial.print(counter);
  Serial.println(ok ? " ACK" : " NO-ACK");
  counter++;
  delay(1000);
}
```

- **RX sketch (Node 2):**

```cpp
#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);                 // CE, CSN
const byte address[6] = "BUS01";

void setup() {
  Serial.begin(9600);
  if (!radio.begin()) { Serial.println("NRF FAIL"); while (1); }
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(108);
  radio.openReadingPipe(1, address);
  radio.startListening();
  Serial.println("RX READY");
}

void loop() {
  if (radio.available()) {
    uint16_t value;
    radio.read(&value, sizeof(value));
    Serial.print("Received ");
    Serial.println(value);
  }
}
```

- **Pass:** Node 2 prints an increasing number every second, and Node 1 shows `ACK`. Then walk away about 5 m and confirm it still works.
- **If it fails:** Same address, channel and data rate on both sides? TX in `stopListening()` mode and RX in `startListening()` mode? Check power and capacitors again. Try `RF24_PA_MIN` when the boards are close, because strong signals at very short range can cause trouble with some modules.

### Phase 4: LCD on Node 2
- **Goal:** The 20x4 LCD shows text correctly. NRF stays connected but unused.
- **Wiring:** `LiquidCrystal(A0, A1, A2, A3, A4, A5)`. Contrast pot on VO, 5 V on VDD and A, GND on VSS and K (with a resistor on the backlight if the module has none).
- **Test:** Print 4 labelled lines, then update a counter on line 4 once per second **without** `lcd.clear()` (this tests the flicker fix: overwrite and pad with spaces).
- **Pass:** All 4 lines readable, the counter updates without flicker.
- **If it fails:** Blocks only on row 1 means a contrast problem. Garbage characters mean data-pin order is wrong. Blank means check power and VO.

### Phase 5: LCD on Node 1
- **Goal:** Same as Phase 4, with Node 1's pin order. The agent must verify which pin is RS/E/D4..D7 against the physical wiring.
- **Test:** Show the real Node 1 screen text from `updateLCD()` with fake numbers.
- **Pass:** Screen text matches the layout on the user's LCD.

### Phase 6: LEDs and buzzer (both nodes)
- **Goal:** Each output works on its own.
- **Test:** A sketch that cycles green, red, then buzzer (500 Hz and 1000 Hz tones), with a 1 s gap.
- **Pass:** Each output behaves as expected on both nodes.
- **Note:** Node 1's buzzer is on **A2**, Node 2's on **7**. LEDs need resistors.

### Phase 7: Buttons (Node 1)
- **Goal:** Clean press detection.
- **Test:** Print `BUS BUTTON` and `RESET BUTTON` once per press (using `INPUT_PULLUP` and the `waitRelease()` logic from the real code).
- **Pass:** One press = exactly one message. No bounce, no repeated triggers.

### Phase 8: Servo gate (Node 1)
- **Goal:** The servo moves 0° to 90° to 0° reliably.
- **Wiring:** Servo power from a stable 5 V source. If the Arduino resets or the NRF acts up when the servo moves, **power the servo from a separate 5 V supply with common GND**.
- **Test:** Sweep 0 to 90 and back, with a 1.5 s hold at 90.
- **Pass:** Smooth movement and no Arduino resets.
- **Important:** Servo current spikes are a very common cause of NRF flakiness later. Add a bulk capacitor (470 µF) on the servo supply if needed.

### Phase 9: RFID reader (Node 1)
- **Goal:** Read card UIDs.
- **Wiring:** MFRC522 SS=10, RST per the chosen option (tied to 3.3 V in Option A), **3.3 V power**. NRF not connected yet, or kept disabled with CSN HIGH.
- **Test:** Print the UID in hex (`getCardUID()`), and print "already scanned" for repeats.
- **Pass:** Each card has a stable, unique UID and repeats are detected.
- **If it fails:** Wrong voltage (must be 3.3 V), SS pin wrong, bad solder joints on the header.

### Phase 10: RFID + NRF on the same SPI bus (Node 1)
- **Goal:** The two SPI devices coexist.
- **Test:** In one sketch, scan cards and transmit the UID's first byte every time via NRF. Node 2 runs the Phase 3 RX sketch (modified to print a byte).
- **Pass:** Cards scan and the transmitted values arrive, with neither device breaking the other.
- **If it fails:** Make sure both CS lines are driven HIGH at the start (`pinMode(SS, OUTPUT); digitalWrite(SS, HIGH);` for the idle device) and call `rfid.PCD_Init()` and `radio.begin()` in setup. Check that no pin is used twice.

### Phase 11: Node 1 logic alone
- **Goal:** The queue logic works with all local hardware and **no radio use**.
- **Test script (user performs, agent verifies against Serial output):**
  1. Scan card A, B, C: Registered = 3, green LED flash and beep.
  2. Scan card A again: `DUPLICATE CARD`, red LED.
  3. Scan D, E: Registered = 5. Scan F: `BUS QUEUE FULL`.
  4. Press Bus button: `BUS ARRIVED!`. Scanning stops.
  5. Press Bus button 5 times: UIDs boarded in the same order A, B, C, D, E. The gate opens each time.
  6. Press once more: `BUS IS FULL!`, red LED on.
  7. Press Reset: everything is cleared.
- **Pass:** All 7 steps behave as described.
- **Agent should note** the known design issues (Section 7) and ask whether to fix them now or later.

### Phase 12: Packet format over NRF + Node 2 display
- **Goal:** Node 1 sends `BusPacket` (Section 4). Node 2 validates and displays.
- **Test first with fake data:** Node 1 sends scripted packets, for example (0,0,5,WAITING), (3,0,5,WAITING), (3,0,5,ARRIVED), (3,3,2,ARRIVED), (5,5,0,ARRIVED).
- **Also test bad data:** `boarded > registered`, `seats != 5 - boarded`. Node 2 must reject these and print `INVALID DATA`.
- **Pass:** Node 2's LCD and LEDs match each scripted packet. Invalid packets are rejected.
- **Add:** Heartbeat and "LINK LOST" after N seconds of silence.

### Phase 13: Full integration
- **Goal:** Real Node 1 logic sends live packets to Node 2.
- **Test:** Repeat the Phase 11 script and verify Node 2 mirrors every step.
- **Pass:** The display and LEDs on Node 2 always agree with Node 1 within about a second.

### Phase 14: Edge cases and reliability
- Switch Node 2 off, then on again. It should recover on the next heartbeat.
- Switch Node 1 on **after** Node 2. Node 2 should show the correct state.
- Move Node 2 out of range. "LINK LOST" should appear. Move it back and it should recover.
- Press buttons rapidly while cards are being scanned, and see whether anything is missed (blocking `delay()` calls).
- Run 20 full boarding cycles and look for drift, resets or lock-ups.
- Run with the servo moving, to check for power noise.
- **Pass:** No freezes, no wrong display, recovery from every disconnect.

### Phase 15: Cleanup and final code
Apply the agreed improvements from Section 7, then produce the two final, documented sketches and a short wiring diagram table.

---

## 7. Known issues in the current code (to fix when the agent and user decide)

1. **Serial link:** Node 1 sends debug text on the same Serial used for status. Moving to NRF removes the shared-wire problem, and Serial then becomes debug-only.
2. **Two identical arrays:** `passengerQueue` and `registeredCards` hold the same data. One is enough.
3. **Blocking `delay()`:** `delay(1500)` in boarding and `delay(300)` after scans can miss button presses. Consider `millis()`.
4. **Late passengers:** After the bus arrives, scanning stops permanently until reset, even if seats remain. Decide whether this is intended.
5. **Red LED state:** After "No passengers waiting" the red LED isn't explicitly set, which is fragile if the logic changes.
6. **Node 2 beeps** on every `ARRIVED` update, duplicating Node 1's own beep. Decide whether it should beep only on the transition.
7. **Node 2 LCD flicker:** `lcd.clear()` on every update. Overwrite and pad instead.
8. **Node 2 startup:** Both LEDs are off until the first packet. Show "WAITING FOR NODE 1" or a link state at boot.
9. **Duplicate check bug risk:** `cardAlreadyScanned()` only searches the registered list, which is correct, but make sure it still behaves after reset.

---

## 8. Troubleshooting quick reference

| Symptom | Likely cause |
|---|---|
| NRF "not responding" | Wrong CE/CSN, no 3.3 V, no capacitor, MOSI/MISO swapped |
| NRF works alone, fails with servo | Power noise: separate servo supply, add capacitors |
| RFID stops working after NRF added | CS lines not idle-HIGH, pin conflict, SPI settings |
| LCD shows blocks or nothing | Contrast pot, wrong pin order, no 5 V |
| Random Arduino resets | Servo current spike, weak USB port |
| Packets arrive but display is wrong | Struct mismatch between the two sketches (use the same struct definition) |
| Works close, fails at distance | PA level too low, antenna orientation, interference on the channel |

---

## 9. Agent reply template (per phase)

```
PHASE N: <name>
Goal: ...
Parts: ...
Wiring: (table)
Sketch: (code)
What you should see: ...
Reply with: PASS, or paste your Serial output / describe what you see.
```

The agent never gives the next phase until the user replies with PASS or the problem is resolved.
