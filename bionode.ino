#include <ESP32Servo.h>

Servo baseServo;    
Servo shoulderServo; 
Servo elbowServo;    
Servo wristServo;    

const int basePin = 10;
const int shoulderPin = 11;
const int elbowPin = 4; 
const int wristPin = 5; 

void setup() {
  Serial.begin(115200); 
  
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  baseServo.attach(basePin, 500, 2400);
  shoulderServo.attach(shoulderPin, 500, 2400);
  elbowServo.attach(elbowPin, 500, 2400);
  wristServo.attach(wristPin, 500, 2400);

  baseServo.write(90);
  shoulderServo.write(90);
  elbowServo.write(90);
  wristServo.write(90);
}

void loop() {
  if (Serial.available() > 0) {
    String data = Serial.readStringUntil('\n');
    data.trim(); 
    
    int commaIndex1 = data.indexOf(',');
    int commaIndex2 = data.indexOf(',', commaIndex1 + 1);
    int commaIndex3 = data.indexOf(',', commaIndex2 + 1);

    if (commaIndex1 > 0 && commaIndex2 > 0 && commaIndex3 > 0) {
      baseServo.write(data.substring(0, commaIndex1).toInt());
      shoulderServo.write(data.substring(commaIndex1 + 1, commaIndex2).toInt());
      elbowServo.write(data.substring(commaIndex2 + 1, commaIndex3).toInt());
      wristServo.write(data.substring(commaIndex3 + 1).toInt());
    }
  }
}