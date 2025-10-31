#include <Arduino.h>

// Motor variables 
const int MOTOR_SPEED_STEP = 5;
const int MOTOR_SPEED_UPDATE_DELAY = 110;

#define IN1_PIN 11 // PWM
#define IN2_PIN 10

// Motor's PWM
const int freq = 5000;
const int ledChannel = 0;
const int resolution = 8;

// Button
#define BTN_PIN 2

// IR receiver
#define IR_RECEIVE_PIN 3

#define DECODE_NEC
#include <IRremote.hpp>


void increaseMotorSpeed();
void decreaseMotorSpeed();
void reWriteMotorSpeed();

void setup() {
  Serial.begin(115200);
  while(!Serial){
    delay(15);
  }
  // motor
  ledcSetup(ledChannel, freq, resolution);
  ledcAttachPin(IN1_PIN, ledChannel);
  pinMode(IN2_PIN, OUTPUT);

  pinMode(BTN_PIN, INPUT_PULLUP);
  
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
}

byte motorSpeed = 0;

bool isMotorAllowed = false;
unsigned long lastMotorSpeedUpdateTime = 0;
unsigned long lastButtonPressTime = 0;
unsigned long now = 0;

int motorSpeedUpdateRepeats = 0;

void loop() {
  now = millis();
  if(!digitalRead(BTN_PIN) && now - lastButtonPressTime >= 300){
    isMotorAllowed = !isMotorAllowed;
    if(!isMotorAllowed){
      ledcWrite(ledChannel, 0);
    }
    lastButtonPressTime = now;
  }

  if(IrReceiver.decode()){
    switch (IrReceiver.decodedIRData.command)
    {
      case 0x1C:
        Serial.println("OK");
        break;
      case 0x5A:
        Serial.println("RIGHT");
        break;
      case 0x8:
        Serial.println("LEFT");
        break;
      case 0x52:
        Serial.println("DOWN");
        decreaseMotorSpeed();
        break;
      case 0x18:
        Serial.println("UP");
        increaseMotorSpeed();
        break;
    }
    Serial.printf("Motor speed: %d\n", motorSpeed);
    Serial.printf("Repeats: %d\n", motorSpeedUpdateRepeats);
    IrReceiver.printIRResultShort(&Serial);
    IrReceiver.resume();
  }
}

void increaseMotorSpeed(){
  long delay = now - lastMotorSpeedUpdateTime;
  Serial.printf("Delay: %d\n", delay);
  if(isMotorAllowed && 
      delay >= MOTOR_SPEED_UPDATE_DELAY && 
      motorSpeed + MOTOR_SPEED_STEP <= 255
    ){ 
    if(delay <= MOTOR_SPEED_UPDATE_DELAY + 500){
      if(motorSpeedUpdateRepeats < 4)
        motorSpeedUpdateRepeats++;
    }else
      motorSpeedUpdateRepeats = 0;

    if(motorSpeedUpdateRepeats == 4 && motorSpeed + 3*MOTOR_SPEED_STEP <= 255){
      motorSpeed += 2*MOTOR_SPEED_STEP;
    }
    motorSpeed += MOTOR_SPEED_STEP;
    reWriteMotorSpeed();
  }
}

void decreaseMotorSpeed(){
  long delay = now - lastMotorSpeedUpdateTime;
  Serial.printf("Delay: %d\n", delay);
  if(isMotorAllowed &&
     delay >= MOTOR_SPEED_UPDATE_DELAY &&
     motorSpeed - MOTOR_SPEED_STEP >= 0
    ){ 
    if(delay <= MOTOR_SPEED_UPDATE_DELAY + 500){
      if(motorSpeedUpdateRepeats < 4)
        motorSpeedUpdateRepeats++;
    }else
      motorSpeedUpdateRepeats = 0;

    if(motorSpeedUpdateRepeats == 4 && motorSpeed - 3*MOTOR_SPEED_STEP >= 0){
      motorSpeed -= 2*MOTOR_SPEED_STEP;
    }
    motorSpeed -= MOTOR_SPEED_STEP;
    reWriteMotorSpeed();
  }
}

void reWriteMotorSpeed(){
  ledcWrite(ledChannel, motorSpeed);
  lastMotorSpeedUpdateTime = now;
}