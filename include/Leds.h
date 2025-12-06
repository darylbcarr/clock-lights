#ifndef LEDS_H
#define LEDS_H

#include "main.h"
#include "Effects.h"
#include <driver/timer.h>

#ifdef ESP32S3MCU
#define LED_PIN_L LED_L_ESP32S3
#define LED_PIN_R LED_R_ESP32S3
#endif

#ifdef CLOCKS
#define MAX_LEDS LED_MAX_CLOCK
#endif

#ifdef LIGHTS
#define MAX_LEDS LED_MAX_LIGHTS
#endif

class Leds
{
protected:
    timer_group_t _timerGroup;
    timer_idx_t _timerIndex;
    bool _initialized;
    char _id;
    int _pin;

public:
    Leds(int pin, char id, timer_group_t timerGroup, timer_idx_t timerIndex);
    virtual ~Leds() = default;
    Effects *_effects;

    bool begin();
    // void update();

    // void resizeLights(int);
    // void setHueLights(unsigned char id, bool state, unsigned char bri, short ct, unsigned int hue, unsigned char sat, char mode);
    void updateLights();
    void fillRandom(int);

    int getLEDCount() { return _ledCount; }
    void putLEDCount(int count) { _ledCount = count; }
    String getColor() { return _ledColor; }
    void putColor(String val) { _ledColor = val; }
    int getBrightness() { return _ledBrightness; }
    void putBrightness(int val) { _ledBrightness = val; }
    char getID() { return _id; }

    uint64_t colorToValue(String);
    String valueToColor(long);
    uint32_t ctToHex(uint16_t ct);
    long hueSaturationToColor(uint16_t hue, uint8_t saturation);

    int _ledCount = MAX_LEDS;
    int _ledBrightness = 70;
    String _ledColor = "White";

    CLEDController *LEDs;
    CRGB _leds[MAX_LEDS];

    static const String colorValues[LED_NUM_COLORS][2];
};

#endif // LEDS_H