#include <Wire.h>
#include <LiquidCrystal.h>

// MPU6050 I2C address
const int MPU_ADDR = 0x68;

// LCD setup for LCD Keypad Shield (pins 8, 9, 4, 5, 6, 7)
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// Motor pins (L298N driver)
const int IN1 = 12;  // Left motor direction
const int IN2 = 13;  // Left motor direction
const int IN3 = A3;  // Right motor direction
const int IN4 = A2;  // Right motor direction
const int ENA = 11;  // Left motor speed (PWM)
const int ENB = 3;   // Right motor speed (PWM)

// MPU6050 variables
int16_t accelX, accelY, accelZ;
int16_t gyroX, gyroY, gyroZ;
float pitch = 0;
float roll = 0;

// Calibration offsets
float accelXOffset = 0;
float accelYOffset = 0;
float accelZOffset = 0;

// State machine
enum State {
  CLIMBING,
  STOPPED,
  SPINNING,
  DONE
};

State currentState = CLIMBING;
unsigned long stateTimer = 0;
unsigned long climbStartTime = 0;

// Time-based control
const int CLIMB_DURATION = 1800;   // Climb for 1.8 seconds
const int STOP_DURATION = 4000;    // Stop for 4 seconds
const int SPIN_DURATION = 1910;    // Spin for 1.95 seconds

void setup() {
  Serial.begin(9600);
  
  // Initialize motor pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  
  // Initialize I2C
  Wire.begin();
  
  // Initialize LCD
  lcd.begin(16, 2); // 16 columns, 2 rows
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Ramp Angle:");
  
  // Initialize MPU6050
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B); // PWR_MGMT_1 register
  Wire.write(0);    // Wake up MPU6050
  Wire.endTransmission(true);
  
  delay(100);
  
  // Calibrate
  calibrateMPU();
  
  // Start the climb timer
  climbStartTime = millis();
  
  Serial.println("Setup complete. Starting climb...");
}

void loop() {
  readMPU();
  calculateAngles();
  
  // Update LCD with current angle
  lcd.setCursor(0, 1);
  lcd.print("                "); // Clear line
  lcd.setCursor(0, 1);
  lcd.print(pitch, 1); // Show pitch with 1 decimal place
  lcd.print(" degrees");
  
  Serial.print("Pitch: ");
  Serial.print(pitch);
  Serial.print(" | State: ");
  Serial.print(currentState);
  Serial.print(" | Time: ");
  Serial.print((millis() - climbStartTime) / 1000.0);
  Serial.println("s");
  
  switch(currentState) {
    case CLIMBING:
      moveForward(200);
      
      // Stop after climbing for the set duration
      if (millis() - climbStartTime >= CLIMB_DURATION) {
        Serial.println("Climb time complete! Stopping...");
        stopMotors();
        currentState = STOPPED;
        stateTimer = millis();
      }
      break;
      
    case STOPPED:
      stopMotors();
      
      if (millis() - stateTimer >= STOP_DURATION) {
        Serial.println("Starting 360 spin...");
        currentState = SPINNING;
        stateTimer = millis();
      }
      break;
      
    case SPINNING:
      spinRight(200);
      
      if (millis() - stateTimer >= SPIN_DURATION) {
        Serial.println("Spin complete!");
        stopMotors();
        currentState = DONE;
      }
      break;
      
    case DONE:
      stopMotors();
      Serial.println("Sequence complete!");
      // Stay in DONE state (will reset when powered off/on)
      break;
  }
  
  delay(50);
}

void readMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B); // Starting register for accelerometer
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 14, true);
  
  accelX = Wire.read() << 8 | Wire.read();
  accelY = Wire.read() << 8 | Wire.read();
  accelZ = Wire.read() << 8 | Wire.read();
  int16_t temp = Wire.read() << 8 | Wire.read();
  gyroX = Wire.read() << 8 | Wire.read();
  gyroY = Wire.read() << 8 | Wire.read();
  gyroZ = Wire.read() << 8 | Wire.read();
}

void calculateAngles() {
  // Apply offsets
  float ax = accelX - accelXOffset;
  float ay = accelY - accelYOffset;
  float az = accelZ - accelZOffset;
  
  // Calculate pitch and roll from accelerometer
  pitch = atan2(-ax, sqrt(ay * ay + az * az)) * 180.0 / PI;
  roll = atan2(ay, az) * 180.0 / PI;
}

void calibrateMPU() {
  Serial.println("Calibrating in 3 seconds...");
  Serial.println("Place car on FLAT surface now!");
  delay(3000);
  
  Serial.println("Calibrating... Keep car still");
  long sumX = 0, sumY = 0, sumZ = 0;
  int samples = 200;
  
  for (int i = 0; i < samples; i++) {
    readMPU();
    sumX += accelX;
    sumY += accelY;
    sumZ += accelZ;
    delay(10);
  }
  
  accelXOffset = sumX / samples;
  accelYOffset = sumY / samples;
  accelZOffset = (sumZ / samples) - 16384;
  
  Serial.print("Calibration complete. Offsets: X=");
  Serial.print(accelXOffset);
  Serial.print(" Y=");
  Serial.print(accelYOffset);
  Serial.print(" Z=");
  Serial.println(accelZOffset);
}

// Motor control functions (L298N driver)
void moveForward(int speed) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, speed);
  analogWrite(ENB, speed);
}

void spinRight(int speed) {
  // Left motor forward, right motor backward for clockwise spin
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, speed);
  analogWrite(ENB, speed);
}

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}