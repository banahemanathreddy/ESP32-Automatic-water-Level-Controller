#include <stdio.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TRIG_PIN   GPIO_NUM_5
#define ECHO_PIN   GPIO_NUM_18
#define RELAY_PIN  GPIO_NUM_23
#define MODE_PIN   GPIO_NUM_19
#define MANUAL_PIN GPIO_NUM_21
#define LED_PIN    GPIO_NUM_22

#define EMPTY_DISTANCE 100.0f
#define FULL_DISTANCE 10.0f
#define MOTOR_ON_LEVEL 20.0f
#define MOTOR_OFF_LEVEL 90.0f
#define TIMEOUT_US 30000

static int motorState = 0;
static float distance;
static float level;
static int64_t duration;

static int waitForLevel(int pin, int target)
{
    int64_t start = esp_timer_get_time();

    while (gpio_get_level(pin) != target)
    {
        if (esp_timer_get_time() - start >= TIMEOUT_US)
        {
            return 0;
        }
    }

    return 1;
}

static void readSensor(void)
{
    int64_t start;

    gpio_set_level(TRIG_PIN, 0);
    esp_rom_delay_us(2);

    gpio_set_level(TRIG_PIN, 1);
    esp_rom_delay_us(10);

    gpio_set_level(TRIG_PIN, 0);

    duration = 0;

    /* Finish any previous pulse, then wait for a new echo. */
    if (!waitForLevel(ECHO_PIN, 0) ||
        !waitForLevel(ECHO_PIN, 1))
    {
        return;
    }

    start = esp_timer_get_time();

    if (!waitForLevel(ECHO_PIN, 0))
    {
        return;
    }

    duration = esp_timer_get_time() - start;
    distance = duration * 0.0343f / 2.0f;
}

static void calculateLevel(void)
{
    level = ((EMPTY_DISTANCE - distance) /
             (EMPTY_DISTANCE - FULL_DISTANCE)) * 100.0f;

    if (level < 0.0f)
        level = 0.0f;

    if (level > 100.0f)
        level = 100.0f;
}

static void automaticMode(void)
{
    readSensor();

    if (duration == 0)
    {
        motorState = 0;
        printf("Sensor Error!\n");
    }
    else if (distance < FULL_DISTANCE - 1.0f ||
             distance > EMPTY_DISTANCE + 2.0f)
    {
        motorState = 0;
        printf("Invalid sensor reading!\n");
    }
    else
    {
        int hundredths;

        calculateLevel();

        hundredths = (int)(level * 100.0f + 0.5f);
        printf("Water Level: %d.%02d%%\n",
               hundredths / 100, hundredths % 100);

        if (level <= MOTOR_ON_LEVEL)
            motorState = 1;
        else if (level >= MOTOR_OFF_LEVEL)
            motorState = 0;
    }

    printf("MODE: AUTO\n");
}

static void manualMode(void)
{
    int manualCommand = gpio_get_level(MANUAL_PIN);

    if (manualCommand == 1)
        motorState = 1;
    else
        motorState = 0;

    printf("MODE: MANUAL\n");
}

static void outputControl(void)
{
    if (motorState == 1)
    {
        gpio_set_level(RELAY_PIN, 1);
        gpio_set_level(LED_PIN, 1);
        printf("MOTOR STATUS: ON\n");
    }
    else
    {
        gpio_set_level(RELAY_PIN, 0);
        gpio_set_level(LED_PIN, 0);
        printf("MOTOR STATUS: OFF\n");
    }

    printf("----------------------------\n");
}

static void setup(void)
{
    gpio_set_direction(TRIG_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(ECHO_PIN, GPIO_MODE_INPUT);
    gpio_set_direction(RELAY_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(MODE_PIN, GPIO_MODE_INPUT);
    gpio_set_direction(MANUAL_PIN, GPIO_MODE_INPUT);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    gpio_set_level(RELAY_PIN, 0);
    gpio_set_level(LED_PIN, 0);

    printf("SMART WATER TANK CONTROLLER\n");
    printf("----------------------------\n");
}

void app_main(void)
{
    setup();

    while (1)
    {
        int mode = gpio_get_level(MODE_PIN);

        if (mode == 0)
            automaticMode();
        else
            manualMode();

        outputControl();

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
