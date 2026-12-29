#define TRIG_PIN 5
#define ECHO_PIN 18
#define RELAY_PIN 23
#define MODE_PIN 19
#define MANUAL_PIN 21
#define LED_PIN 22

#define EMPTY_DISTANCE 100.0
#define FULL_DISTANCE 10.0

#define MOTOR_ON_LEVEL 20.0
#define MOTOR_OFF_LEVEL 90.0

int motorState = 0;

float distance;
float level;

long duration;

int mode;
int manualCommand;


/* Sensor reading function */

void readSensor()
{
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);

    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);

    digitalWrite(TRIG_PIN, LOW);

    duration = pulseIn(ECHO_PIN, HIGH, 30000);

    distance = duration * 0.0343 / 2;
}


/* Water level calculation */

void calculateLevel()
{
    level = ((EMPTY_DISTANCE - distance) /
            (EMPTY_DISTANCE - FULL_DISTANCE)) * 100;

    if (level < 0)
    {
        level = 0;
    }

    if (level > 100)
    {
        level = 100;
    }
}


/* Automatic mode function */

void automaticMode()
{
    readSensor();

    if (duration == 0)
    {
        motorState = 0;

        Serial.println("Sensor Error!");
    }
    else if (distance < FULL_DISTANCE - 1 ||
             distance > EMPTY_DISTANCE + 2)
    {
        motorState = 0;

        Serial.println("Invalid sensor reading!");
    }
    else
    {
        calculateLevel();

        Serial.print("Water Level: ");
        Serial.print(level);
        Serial.println("%");

        if (level <= MOTOR_ON_LEVEL)
        {
            motorState = 1;
        }
        else if (level >= MOTOR_OFF_LEVEL)
        {
            motorState = 0;
        }
    }

    Serial.println("MODE: AUTO");
}


/* Manual mode function */

void manualMode()
{
    manualCommand = digitalRead(MANUAL_PIN);

    if (manualCommand == HIGH)
    {
        motorState = 1;
    }
    else
    {
        motorState = 0;
    }

    Serial.println("MODE: MANUAL");
}


/* Relay and LED control */

void outputControl()
{
    if (motorState == 1)
    {
        digitalWrite(RELAY_PIN, HIGH);
        digitalWrite(LED_PIN, HIGH);

        Serial.println("MOTOR STATUS: ON");
    }
    else
    {
        digitalWrite(RELAY_PIN, LOW);
        digitalWrite(LED_PIN, LOW);

        Serial.println("MOTOR STATUS: OFF");
    }

    Serial.println("----------------------------");
}


/* Initialization */

void setup()
{
    Serial.begin(115200);

    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);

    pinMode(RELAY_PIN, OUTPUT);
    pinMode(MODE_PIN, INPUT);

    pinMode(MANUAL_PIN, INPUT);
    pinMode(LED_PIN, OUTPUT);

    digitalWrite(RELAY_PIN, LOW);
    digitalWrite(LED_PIN, LOW);

    Serial.println("SMART WATER TANK CONTROLLER");
    Serial.println("----------------------------");
}


/* Main execution */

void loop()
{
    mode = digitalRead(MODE_PIN);

    if (mode == LOW)
    {
        automaticMode();
    }
    else
    {
        manualMode();
    }

    outputControl();

    delay(1000);
}
