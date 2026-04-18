#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  Serial.begin(115200);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println("Screen failed to start");
  }
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 10);
  display.println("System Booting...");
  display.display();
  delay(1000); 
}

void loop() {
  int pot1 = analogRead(A0);
  int pot2 = analogRead(A1);
  int pot3 = analogRead(A2);
  int pot4 = analogRead(A3);

  Serial.print(pot1);
  Serial.print(",");
  Serial.print(pot2);
  Serial.print(",");
  Serial.print(pot3);
  Serial.print(",");
  Serial.println(pot4); 

  display.clearDisplay();
  
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.print("STATUS: ALL WORKING");

  display.setCursor(0, 16);
  display.print("L1:"); display.print(pot1);
  display.print(" L2:"); display.print(pot2);
  
  display.setCursor(0, 24);
  display.print("L3:"); display.print(pot3);
  display.print(" L4:"); display.print(pot4);

  display.display();

  delay(30); 
}