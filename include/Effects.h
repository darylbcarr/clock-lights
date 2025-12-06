#ifndef EFFECTS_H
#define EFFECTS_H

#include "main.h"
#include <driver/timer.h>

class Leds;

class Effects
{
private:
    Leds *myLeds;

    timer_group_t _timerGroup;
    timer_idx_t _timerIndex;
    bool _isTimerInitialized;
    bool _timerTripped; // Flag to indicate timer interrupt

    // Timer configuration
    uint64_t _timerIntervalUs;
    bool _autoReload;

    // Static method for ISR - must return bool
    static bool IRAM_ATTR timerISR(void *arg);

    const char *effectsList[3] = {"Rolling", "Twinkle", "Comet"};
    int effectListSize = 3;
    bool isInList(const char *target);
    // static void IRAM_ATTR onTimerTrigger();

public:
    Effects(timer_group_t timerGroup, timer_idx_t timerIndex);
    ~Effects();

    void setLedsParent(Leds* leds) { myLeds = leds; }  // Set parent reference

    bool begin();
    void update();

    // Timer control
    void setTimerInterval(uint64_t microseconds, bool autoReload = true);
    void startTimer();
    void stopTimer();

    // Pure virtual function for timer callback implementation
    virtual void onTimer(){};

    // void loadEffects();
    // void saveEffects();
    void checkEffects();
    void startTimer(uint64_t alarmValue);
    bool checkTimer();
    bool inEffectsList(const char *);
    void turnOffEffects();

    volatile bool _inEffects;
    volatile bool _isRolling;
    volatile bool _isSparkle;
    volatile bool _isTwinkle;
    volatile bool _isComet;

    uint8_t cycleCount = 0;

    uint8_t rollMultiplier = 5;

    volatile uint64_t alarmFade = 40000;
    volatile uint64_t alarmRolling = 10000;
    volatile uint64_t alarmSparkle = 50000;
    volatile uint64_t alarmTwinkle = 20000;
    volatile uint64_t alarmComet = 5000;

    volatile uint8_t cometLength = 5;
    volatile uint8_t cometTail = 50;
    volatile uint8_t cometColor = 5;
    volatile uint8_t cometSpeed = 50;
    volatile uint8_t cometHue = HUE_RED;
    volatile uint8_t cometDirection = 1;
    volatile uint8_t cometPos = 0;

    volatile uint8_t rollingSpeed = 25;
    volatile uint8_t rollingOffset = 5;

    volatile uint8_t twinkleDensity = 150; // Adjust for more or fewer twinkles
    volatile uint8_t twinkleSpeed = 5;
    volatile uint8_t twinkleMaxSpeed = 10;

    // Variables for dynamic control of Rolling effect
    volatile uint8_t hue = 0;          // Hue for color (0-255)
    volatile int fadeBrightness = 100; // Brightness (0-255)
    volatile int fadeOffset = 1;

    struct effs
    {
        struct
        {
            int density;
            int speed;
        } twinkle;

        struct
        {
            int length;
            int tail;
            int color;
            int speed;
        } comet;
    } allEffects;
};

#endif // EFFECTS_H