// --- 1. SENSOR PIN DEFINITIONS ---
const int trigPin = A5; 
const int echoPin = A4;

// --- 2. MOTOR CONTROL PIN DEFINITIONS (Reverted Left, Keep Fixed Right) ---
// Left Motor Control 
const int IN1 = 13; // Pin 13
const int IN2 = 12; // Pin 12
const int ENA = 11; 

// Right Motor Control 
const int IN3 = 2;  // 
const int IN4 = 1;  // 
const int ENB = 3;  

// --- 3. CONSTANTS AND VARIABLES ---
const int MOTOR_SPEED = 200;       
const int STOP_DISTANCE_CM = 15;   
long duration; 
int distanceCm; 

void setup() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  
  Serial.begin(9600);
  allStop(); 
}

// --- MOTOR CONTROL FUNCTIONS ---

void allStop() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0); 
  analogWrite(ENB, 0);
}

void moveForward() {
  // Left: Forward (LOGIC SWAPPED to correct wiring)
  digitalWrite(IN1, LOW); // Pin 13 LOW
  digitalWrite(IN2, HIGH); // Pin 12 HIGH
  
  // Right: Forward (Correct from previous test)
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  
  analogWrite(ENA, 120);
  analogWrite(ENB, 210);
}

void backUpAndTurnLeft() {
  // Left Motor: Backwards (LOGIC SWAPPED to correct wiring)
  digitalWrite(IN1, HIGH); // Pin 13 HIGH
  digitalWrite(IN2, LOW);  // Pin 12 LOW
  
  // Right Motor: Forward (Correct from previous test)
  digitalWrite(IN3, HIGH); 
  digitalWrite(IN4, LOW);
  
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

// --- SENSOR READING FUNCTION (No Change) ---

int readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2); 
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  duration = pulseIn(echoPin, HIGH, 30000); 
  distanceCm = duration / 58; 
  
  Serial.print("Distance: ");
  Serial.print(distanceCm);
  Serial.println(" cm");
  
  return distanceCm;
}


// --- MAIN LOOP ---

void loop() {
  int currentDistance = readDistance();

  if (currentDistance <= STOP_DISTANCE_CM && currentDistance > 0) {
    Serial.println(">>> OBSTACLE! Initiating avoidance maneuver...");

    allStop();
    delay(100);

    Serial.println("Backing up and turning left...");
    backUpAndTurnLeft();
    delay(500); 

    allStop();
    delay(50); 
    
  } else {
    Serial.println("Path clear. Moving forward.");
    moveForward();
  }
  
  delay(50); 

}
