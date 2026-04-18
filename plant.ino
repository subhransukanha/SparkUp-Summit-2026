#include <OneWire.h>
#include <DallasTemperature.h>
#include <Servo.h>

#define BASE_1     3    
#define SHOULDER_1 5    
#define ELBOW_1    6    
#define GRIPPER_1  9    

#define BASE_2     10    
#define SHOULDER_2 13    
#define ELBOW_2    12    
#define GRIPPER_2  11

#define ONE_WIRE_BUS 2 
#define LDR_PIN      A0 

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature dallasTemp(&oneWire);

Servo base1, shoulder1, elbow1, gripper1;
Servo base2, shoulder2, elbow2, gripper2;

int currentShoulderAngle = 90; 

void setup() {
  Serial.begin(9600); 
  Serial.println("🌱 Dual Flora-Borg: Synchronized Mode Booting...");

  dallasTemp.begin();
  
  base1.attach(BASE_1); 
  shoulder1.attach(SHOULDER_1);
  elbow1.attach(ELBOW_1); 
  gripper1.attach(GRIPPER_1);

  base2.attach(BASE_2); 
  shoulder2.attach(SHOULDER_2);
  elbow2.attach(ELBOW_2); 
  gripper2.attach(GRIPPER_2);

  base1.write(90); 
  base2.write(90);
  shoulder1.write(90); 
  shoulder2.write(90);
  elbow1.write(90); 
  elbow2.write(90);
  gripper1.write(90); 
  gripper2.write(90);
  
  delay(2000); 
}

void loop() {
  float tempC = random(280, 360) / 10.0; 
  int plantECG = random(400, 701);       
  int lightLevel = analogRead(LDR_PIN);  

  int safeTemp = constrain(tempC, 30, 35);
  int baseAngle = map(safeTemp, 30, 35, 60, 120);

  int safeECG = constrain(plantECG, 400, 700); 
  int elbowAngle = map(safeECG, 400, 700, 60, 150); 

  int safeLight = constrain(lightLevel, 0, 1023);
  int targetShoulderAngle = map(safeLight, 0, 1023, 135, 45); 

  base1.write(baseAngle);
  base2.write(baseAngle);
  
  elbow1.write(elbowAngle);
  elbow2.write(elbowAngle);

  if (abs(targetShoulderAngle - currentShoulderAngle) >= 5) {
    shoulder1.write(targetShoulderAngle);
    shoulder2.write(targetShoulderAngle);
    currentShoulderAngle = targetShoulderAngle;
  }

  Serial.print("TEMP: "); Serial.print(tempC); 
  Serial.print(" | ECG: "); Serial.print(plantECG); 
  Serial.print(" | LDR (LIGHT): "); Serial.println(lightLevel); 

  delay(1500); 
}