#include <Arduino.h>
#include "rg15.h"

// ---------------- PIN CONFIG ----------------
#define RG_RX_PIN     21     // ESP32 RX  <- RG-15 TX
#define RG_TX_PIN     22     // ESP32 TX  -> RG-15 RX
#define RG_BAUD       9600

#define RADIO_RX_PIN  16     // ESP32 RX  <- Radio TX
#define RADIO_TX_PIN  17     // ESP32 TX  -> Radio RX
#define RADIO_BAUD    38400  // match your Meshtastic UART

// ---------------- TIMING ----------------
#define READ_INTERVAL_MS 10000UL   // 10 seconds
unsigned long lastRead = 0;

// ---------------- BUFFERS ----------------
char lineBuf[64];

// Radio receive buffer (for Serial2 incoming)
char radioBuf[160];
size_t radioIdx = 0;

// ---------------- READ ONE LINE FROM RG-15 ----------------


// ---------------- READ INCOMING FROM RADIO (Serial2) ----------------
void readRadioAndPrint() {
  while (Serial2.available()) {
    char c = (char)Serial2.read();

    // End of line -> print the collected line
    if (c == '\n' || c == '\r') {
      if (radioIdx == 0) continue;   // ignore empty lines

      radioBuf[radioIdx] = '\0';
      radioIdx = 0;

      Serial.print("RADIO -> ");
      Serial.println(radioBuf);
    }
    else {
      // collect characters
      if (radioIdx < sizeof(radioBuf) - 1) {
        radioBuf[radioIdx++] = c;
      } else {
        // overflow: reset
        radioIdx = 0;
      }
    }
  }
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  Serial1.begin(RG_BAUD, SERIAL_8N1, RG_RX_PIN, RG_TX_PIN);
  Serial2.begin(RADIO_BAUD, SERIAL_8N1, RADIO_RX_PIN, RADIO_TX_PIN);

  delay(500);

  Serial.println("RG-15 reader + Radio monitor started");
  Serial.println("Reading RG-15 every 10 seconds");
  Serial.println("Printing anything received from radio to Serial Monitor");
}

// ---------------- MAIN LOOP ----------------
void loop() {
  // 1) Always show whatever comes from radio
  readRadioAndPrint();

  // 2) Your existing RG-15 periodic read
  unsigned long now = millis();
  if (now - lastRead >= READ_INTERVAL_MS) {
    lastRead = now;

    // Flush old bytes
    while (Serial1.available()) Serial1.read();

    // Request accumulated rainfall
    Serial1.print("A\r\n");

    // Read response
    if (readRG15Line(lineBuf, sizeof(lineBuf), 1500)) {
      Serial.print("RG-15 -> ");
      Serial.println(lineBuf);

      // Send to FloodSerial with ID
      Serial2.print("RF1:");
      Serial2.print(lineBuf);
      Serial2.print("\n");
      Serial2.flush();
    } else {
      Serial.println("RG-15 read timeout");
      Serial2.print("RF1:ERR\n");
      Serial2.flush();
    }
  }
}
