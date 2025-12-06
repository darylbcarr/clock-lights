#ifndef EFFECTS_H
#define EFFECTS_H

#include "main.h"
#include "Leds.h"

class Effects
{
private:
    hw_timer_t *_timerEffects = nullptr; // Declare the timer as a class member
    bool _isTimerInitialized = false;
    bool _timerTripped = false; // Flag to indicate timer interrupt

    const char *effectsList[3] = {"Rolling", "Twinkle", "Comet"};
    int effectListSize = 3;

    // Effects(const Effects &) = delete;
    // Effects &operator=(const Effects &) = delete;
    bool isInList(const char *target);
    static void IRAM_ATTR onTimerTrigger();
    Leds leds;

public:
    // static Effects &getInstance()
    // {
    //     static Effects instance; // Static instance created once
    //     return instance;
    // };

    Effects(Leds& leds){   
    loadEffects();
    // Initialize the timer in the constructor
    _timerEffects = timerBegin(0, 80, true); // Timer 0, prescaler 80 (1 MHz), count up
    _isTimerInitialized = (_timerEffects != nullptr);
    timerAttachInterrupt(_timerEffects, onTimerTrigger, true); // Edge-triggered
};

    void loadEffects();
    void saveEffects();
    void checkEffects();
    void startTimer(uint64_t alarmValue);
    void stopTimer();
    bool checkTimer();
    bool inEffectsList(const char *);
    void turnOffEffects();

    volatile bool _inEffects;
    volatile bool _isRolling;
    volatile bool _isSparkle;
    volatile bool _isTwinkle;
    volatile bool _isComet;

    uint8_t rollMultiplier = 5;

    volatile uint64_t alarmFade = 40000;
    volatile uint64_t alarmRolling = 20000;
    volatile uint64_t alarmSparkle = 50000;
    volatile uint64_t alarmTwinkle = 20000;
    volatile uint64_t alarmComet = 5000;

    volatile uint8_t cometLength = 5;
    volatile uint8_t cometTail = 50;
    volatile uint8_t cometColor = 5;
    volatile uint8_t cometSpeed = 50;

    volatile uint8_t rollingSpeed = 25;

    volatile uint8_t twinkleDensity = 150; // Adjust for more or fewer twinkles
    volatile uint8_t twinkleSpeed = 50;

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