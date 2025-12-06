#ifndef CLOCK_H
#define CLOCK_H

#include "main.h"
#include <map>

class ClockMgr
{
private:
    ClockMgr() {};
    ClockMgr(const ClockMgr &) = delete;
    ClockMgr &operator=(const ClockMgr &) = delete;
    static void IRAM_ATTR onStepTimerTrigger();

public:
    static ClockMgr &getInstance()
    {
        static ClockMgr instance; // Static instance created once
        return instance;
    }

    void begin();
    void setClock();
    void timeTick();
    void motorTick();
    void minuteTick();
    void motorFinished();
    void determineMinuteSteps();
    static String formatTime(int, int);
    void moveMinute(int);
    String getClockTime();
    void saveClockTime(const char *);
    // void saveStepsHour(int);
    void rotate(int step);
    String formatMotorPins();
    int readSensor();
    void turnOnSensorLED();
    void turnOffSensorLED();
    void getAverageSensor();
    void configSensor();
    void configSensorFinish();
    void configSensorStep(int);
    void checkSensorPosition(int, int, bool);
    uint32_t getCurrentInterval();
    void syncHour();

    enum RotateMode
    {
        MOVE_MINUTE,
        CLOCK_SET,
        CONFIG_SENSOR,
        GET_SENSOR_AVERAGE,
        SYNC_CLOCK,
        FIND_SENSOR,
        NONE
    };

    String modeNames[7] = {"MOVE_MINUTE",
                           "CLOCK_SET",
                           "CONFIG_SENSOR",
                           "GET_SENSOR_AVERAGE",
                           "SYNC_CLOCK",
                           "FIND_SENSOR",
                           "NONE"};

    RotateMode rotateState = NONE;

    String clockTime = "";
    bool isMotorTimerTriggered = false;
    bool isMovingMotor = false;
    bool isRandomColor = false; // True if random color selected

    int lastMinute = 0;
    int stepsMinute = 0; // motor steps / minute
    int stepsHour = 0;
    int addStepsFive = 0; // add motor steps every fifth minute
    int addStepsHour = 0; // add motor steps at the end of each hour
    int stepCount = 0;
    int sensorHitTime = 0;
    int sensorBaseline = 70;
    ulong sensorTotal = 0;
    bool sensorOn = false;
    bool sensorFineTune = false;
    const int sensorTrigger = 30;
    int sensorCountUp = 0;
    int sensorCountDown = 0;
    int sensorMax = 0;
    int sensorFinishSteps = 300;

    int clockSetStep = 1;

    const uint32_t cruiseInterval = 1000; // us at cruising speed (e.g., 800us = 1250 steps/s)
    const uint32_t startInterval = 5000; // us at start (e.g., 5000us = 200 steps/s)
    const uint32_t rampLength = 200;     // Number of steps to accelerate over

    // String timezone;      // Timezone
    // String ntpPool;       // NTP pool

    // Next three are used in the move minute routine. Dependent on stepsHour
    int stepTestCycles;
    ulong steps_minus_completed;
    ulong steps_plus_completed;

    // Web page drop-down-lists (selections) with defaulted value selected
    //   For Timezone and Level
    //   These are passed up using the processor() function
    String selectTimeZones[10][2] = {
        {"AKST9AKDT,M3.2.0,M11.1.0", "America/Anchorage"},
        {"MST7MDT,M3.2.0,M11.1.0", "America/Boise"},
        {"CST6CDT,M3.2.0,M11.1.0", "America/Chicago"},
        {"MST7MDT,M3.2.0,M11.1.0", "America/Denver"},
        {"EST5EDT,M3.2.0,M11.1.0", "America/Detroit"},
        {"EST5EDT,M3.2.0,M11.1.0", "America/Louisville"},
        {"PST8PDT,M3.2.0,M11.1.0", "America/Los Angeles"},
        {"CST6CDT,M4.1.0,M10.5.0", "America/Mexico City"},
        {"EST5EDT,M3.2.0,M11.1.0", "America/New York"},
        {"HST10", "America/Puerto Rico"}};

#ifdef ESP32S3MCU
    int stepperPortsNormal[4] = {STEP_IN1, STEP_IN2, STEP_IN3, STEP_IN4};
    int stepperPortsReverse[4] = {STEP_IN4, STEP_IN3, STEP_IN2, STEP_IN1};
#else
    int stepperPortsNormal[4] = {18, 19, 23, 33};
    int stepperPortsReverse[4] = {33, 23, 19, 18};
#endif

    int *stepperPorts = stepperPortsNormal; // ports used to control the stepper motor
    int stepperSequence[8][4] = {
        {LOW, HIGH, HIGH, LOW},
        {LOW, LOW, HIGH, LOW},
        {LOW, LOW, HIGH, HIGH},
        {LOW, LOW, LOW, HIGH},
        {HIGH, LOW, LOW, HIGH},
        {HIGH, LOW, LOW, LOW},
        {HIGH, HIGH, LOW, LOW},
        {LOW, HIGH, LOW, LOW}};
    int g_stepperDelaytime = 1; // Stepper motor delay between steps

    volatile int stepperCurrentStep = 0;
    volatile int stepperTargetSteps = 0;
    volatile uint8_t stepperPhase = 0;
    volatile uint8_t stepperDelta = 0;

    hw_timer_t *stepTimer = nullptr; // Declare the timer as a class member
};

#endif // CLOCK_H