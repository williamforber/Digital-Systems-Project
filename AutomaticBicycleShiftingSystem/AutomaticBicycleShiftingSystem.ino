const short SOLENOID_PINS[] = { 8, 7, 6, 5 };  // 8 (FRONT UP), 7 (FRONT DOWN), 6(REAR UP), 5 (REAR DOWN)
const short NUM_REAR_GEARS = 8;
const short NUM_FRONT_GEARS = 3;
const short CADENCE_RANGE[] = { 60, 90 };  // range of 60rpm at lowest to 90 rpm at the highest
const short CADENCE_PIN = 2;
const unsigned long TIMEOUT = 2000000;
const unsigned long DEBOUNCE_TIME = 100000;
volatile unsigned long cycleTime = 0;
volatile unsigned long lastTime = 0;
short current_rear_gear = 1;
short current_front_gear = 1;

void getCadence() {
  unsigned long currentTime = micros();
  if (currentTime - lastTime > DEBOUNCE_TIME) {
    cycleTime = currentTime - lastTime;
    lastTime = currentTime;
  }
}


void setup() {
  pinMode(SOLENOID_PINS[0], OUTPUT);
  pinMode(SOLENOID_PINS[1], OUTPUT);
  pinMode(SOLENOID_PINS[2], OUTPUT);
  pinMode(SOLENOID_PINS[3], OUTPUT);
  pinMode(CADENCE_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(CADENCE_PIN), getCadence, RISING);
  randomSeed(analogRead(0));  // for the random rpm testing
  Serial.begin(9600);
}


short* canShift(short num_to_shift) {
  static short allowed_shifts[2];
  allowed_shifts[0] = 1;
  allowed_shifts[1] = 1;

  if (current_rear_gear + num_to_shift > NUM_REAR_GEARS || current_rear_gear + num_to_shift < 1) {
    allowed_shifts[0] = 0;
  }

  if (current_front_gear + num_to_shift > NUM_FRONT_GEARS || current_front_gear + num_to_shift < 1) {
    allowed_shifts[1] = 0;
  }

  return allowed_shifts;
}


void fireSolenoid(short index) {
  //Serial.println("Firing Solenoid:  " + String(index));
  digitalWrite(SOLENOID_PINS[index], HIGH);
  delay(500);
  digitalWrite(SOLENOID_PINS[index], LOW);
  delay(500);
}


void shiftFrontUp() {
  fireSolenoid(0);
  //Serial.println("Shifting up front!");
  current_front_gear++;
}

void shiftFrontDown() {
  fireSolenoid(1);
  //Serial.println("Shifting down front!");
  current_front_gear--;
}

void shiftRearUp() {
  fireSolenoid(2);
  //Serial.println("Shifting up rear!");
  current_rear_gear++;
}

void shiftRearDown() {
  fireSolenoid(3);
  //Serial.println("Shifting down rear!");
  current_rear_gear--;
}

void shiftUp() {
  Serial.println("Shifting up!");
  short* allowedShifts = canShift(1);
  if (allowedShifts[0] == 1 && allowedShifts[1] == 1) {
    if (current_rear_gear > 1 && current_rear_gear % NUM_FRONT_GEARS == 0) {
      shiftFrontUp();
      shiftRearDown();
    } else {
      shiftRearUp();
    }
  } else if (allowedShifts[0] == 1 && allowedShifts[1] == 0) {
    shiftRearUp();
  }
}

void shiftDown() {
  Serial.println("Shifting down!");
  short* allowedShifts = canShift(-1);
  if (allowedShifts[0] == 1 && allowedShifts[1] == 1) {
    if (current_rear_gear > 1 && current_rear_gear % NUM_FRONT_GEARS == 0) {
      shiftFrontDown();
      shiftRearUp();
    } else {
      shiftRearDown();
    }
  } else if (allowedShifts[0] == 1 && allowedShifts[1] == 0) {
    shiftRearDown();
  }
}


float convertToRpm(unsigned long cycleTime) {
  if (cycleTime == 0) return 0;
  float cycleSeconds = cycleTime / 1000000.0;
  float rpm = (60.0 / cycleSeconds);
  if (rpm > 160) {
    rpm = 70;
  }
  return rpm;
}


void decideShift(float rpm) {
  if (rpm >= CADENCE_RANGE[1]) {
    shiftUp();
  }
  if (rpm <= CADENCE_RANGE[0]) {
    shiftDown();
  }
}

void loop() {
  static unsigned long lastCheckTime = 0;

  if (micros() - lastTime > TIMEOUT) {
    cycleTime = 0;
  }

  //if (cycleTime > 0 || (micros() - lastCheckTime > 500000)) {
    lastCheckTime = micros();
    //float rpm = convertToRpm(cycleTime); for the real rpm sensor
    float rpm = random(30,140);  // testing reliablity
    if (rpm > 0) {
      Serial.print("RPM: ");
      Serial.println(rpm)
      decideShift(rpm);
      Serial.print("Current Front Gear: ");
      Serial.println(current_front_gear);
      Serial.print("Current Rear Gear: ");
      Serial.println(current_rear_gear);
    }
    cycleTime = 0;
    //}
    delay(2000);
 // }
}