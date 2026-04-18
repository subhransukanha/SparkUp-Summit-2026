#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

#define SERVOMIN  150 
#define SERVOMAX  600 

#define I2C_SDA 21
#define I2C_SCL 22

int FL_HIP_FWD = 110;  int FL_HIP_BWD = 70;
int FL_KNEE_UP = 130;  int FL_KNEE_DWN = 90;

int FR_HIP_FWD = 110;  int FR_HIP_BWD = 70;
int FR_KNEE_UP = 70;   int FR_KNEE_DWN = 90;

int BL_HIP_FWD = 70;   int BL_HIP_BWD = 110;
int BL_KNEE_UP = 110;  int BL_KNEE_DWN = 90;

int BR_HIP_FWD = 70;   int BR_HIP_BWD = 110;
int BR_KNEE_UP = 50;   int BR_KNEE_DWN = 90;

int currentAngles[8] = {90, 90, 90, 90, 90, 90, 90, 90};
int standPose[8]     = {90, 90, 90, 90, 90, 90, 90, 90};

int pairAStep[8] = {
  FL_HIP_FWD, FL_KNEE_UP,  
  FR_HIP_BWD, FR_KNEE_DWN, 
  BL_HIP_BWD, BL_KNEE_DWN, 
  BR_HIP_FWD, BR_KNEE_UP   
};

int pairAPlant[8] = {
  FL_HIP_FWD, FL_KNEE_DWN, 
  FR_HIP_BWD, FR_KNEE_DWN, 
  BL_HIP_BWD, BL_KNEE_DWN, 
  BR_HIP_FWD, BR_KNEE_DWN  
};

int pairBStep[8] = {
  FL_HIP_BWD, FL_KNEE_DWN,  
  FR_HIP_FWD, FR_KNEE_UP,   
  BL_HIP_FWD, BL_KNEE_UP,   
  BR_HIP_BWD, BR_KNEE_DWN   
};

int pairBPlant[8] = {
  FL_HIP_BWD, FL_KNEE_DWN, 
  FR_HIP_FWD, FR_KNEE_DWN, 
  BL_HIP_FWD, BL_KNEE_DWN, 
  BR_HIP_BWD, BR_KNEE_DWN  
};

int stepSpeed = 25;  
int plantSpeed = 15; 

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  pwm.begin();
  pwm.setPWMFreq(50);  

  Serial.println("🐕 Booting up... Standing straight!");
  
  for(int i=0; i<8; i++){
     int pulse = map(standPose[i], 0, 180, SERVOMIN, SERVOMAX);
     pwm.setPWM(i, 0, pulse);
  }
  delay(3000); 
}

void loop() {
  smoothMove(pairAStep, stepSpeed); 
  smoothMove(pairAPlant, plantSpeed);
  delay(250); 

  smoothMove(pairBStep, stepSpeed); 
  smoothMove(pairBPlant, plantSpeed);
  delay(250); 
}

void smoothMove(int targetAngles[8], int speedDelay) {
  int steps = 25; 
  for (int s = 1; s <= steps; s++) {
    for (int i = 0; i < 8; i++) {
      float stepAngle = currentAngles[i] + ((targetAngles[i] - currentAngles[i]) * s / (float)steps);
      int pulse = map((int)stepAngle, 0, 180, SERVOMIN, SERVOMAX);
      pwm.setPWM(i, 0, pulse); 
    }
    delay(speedDelay); 
  }
  for (int i = 0; i < 8; i++) {
    currentAngles[i] = targetAngles[i];
  }
}