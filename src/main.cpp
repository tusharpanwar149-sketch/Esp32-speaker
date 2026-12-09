#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "BluetoothA2DPSink.h"

const char* ssid = "tushar";
const char* password = "Tushar321";

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
BluetoothA2DPSink a2dp_sink;

#define BTN_PLAY 12
#define BTN_NEXT 13
#define BTN_PREV 14

String songTitle = "Waiting Song...";
String artistName = "Connect BT";
bool isPlaying = false;
unsigned long lastButtonPress = 0;

void updateDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(WiFi.status() == WL_CONNECTED ? "WiFi:ON | " : "WiFi:-- | ");
  display.println(isPlaying ? "PLAYING" : "PAUSED");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  display.setCursor(0, 16);
  display.println("Song:");
  display.setCursor(0, 27);
  display.println(songTitle);

  if (artistName.length() > 0) {
    display.setCursor(0, 52);
    display.print("By: ");
    display.println(artistName);
  }
  display.display();
}

void avrc_metadata_callback(uint8_t id, const uint8_t *text) {
  if (id == ESP_AVRC_MD_ATTR_TITLE) { songTitle = String((char*)text); updateDisplay(); }
  else if (id == ESP_AVRC_MD_ATTR_ARTIST) { artistName = String((char*)text); updateDisplay(); }
}

void avrc_rn_playstatus_callback(esp_avrc_playback_stat_t playback) {
  isPlaying = (playback == ESP_AVRC_PLAYBACK_PLAYING);
  updateDisplay();
}

void setup() {
  pinMode(BTN_PLAY, INPUT_PULLUP);
  pinMode(BTN_NEXT, INPUT_PULLUP);
  pinMode(BTN_PREV, INPUT_PULLUP);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 25);
  display.println("Starting Speaker...");
  display.display();

  WiFi.begin(ssid, password);
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 10) { delay(500); retry++; }

  i2s_pin_config_t my_pin_config = {
    .bck_io_num = I2S_PIN_NO_CHANGE, .ws_io_num = I2S_PIN_NO_CHANGE,
    .data_out_num = I2S_PIN_NO_CHANGE, .data_in_num = I2S_PIN_NO_CHANGE
  };
  a2dp_sink.set_pin_config(my_pin_config);
  a2dp_sink.set_i2s_port((i2s_port_t)0);
  a2dp_sink.set_avrc_metadata_callback(avrc_metadata_callback);
  a2dp_sink.set_avrc_rn_playstatus_callback(avrc_rn_playstatus_callback);
  a2dp_sink.start("ESP32_Smart_Speaker");

  updateDisplay();
}

void loop() {
  if (millis() - lastButtonPress > 300) {
    if (digitalRead(BTN_PLAY) == LOW) {
      if (isPlaying) { a2dp_sink.pause(); isPlaying = false; }
      else { a2dp_sink.play(); isPlaying = true; }
      updateDisplay(); lastButtonPress = millis();
    }
    if (digitalRead(BTN_NEXT) == LOW) { a2dp_sink.next(); lastButtonPress = millis(); }
    if (digitalRead(BTN_PREV) == LOW) { a2dp_sink.previous(); lastButtonPress = millis(); }
  }
}
