#ifndef LIGHTS_H
#define LIGHTS_H

#include "main.h"
#include "Effects.h"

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
private:
    // Leds();
    // Leds(const Leds &) = delete;
    // Leds &operator=(const Leds &) = delete;

    int _ledCount = MAX_LEDS;
    int _ledBrightness = 0;
    String _ledColor = "";
    Effects _effects;

    uint32_t ctToHex(uint16_t ct);
    long hueSaturationToColor(uint16_t hue, uint8_t saturation);

public:
    Leds(): _effects(*this){};

    // enum LEDBranch
    // {
    //     LEFT_RING,
    //     RIGHT_BASE,
    //     BOTH
    // };
    // LEDBranch _branch = BOTH;

    // static Leds &getInstance()
    // {
    //     static Leds instance; // Static instance created once
    //     return instance;
    // }

    void begin();
    void resizeLights(int);
    void setHueLights(unsigned char id, bool state, unsigned char bri, short ct, unsigned int hue, unsigned char sat, char mode);
    void updateLights();
    void fillRandom(int);

    int getLEDCount() { return _ledCount; }
    // int getRightCount() { return _rightCount; }
    void putLEDCount(int count) { _ledCount = count; }
    // void putRightCount(int count) { _rightCount = count; }
    // void saveLedCount();

    String getColor() { return _ledColor; }
    void putColor(String val) { _ledColor = val; }
    int getBrightness(){ return _ledBrightness; }
    void putBrightness(int val) { _ledBrightness = val; }
    // void saveColorBri();
    void updateWebLighting();

    // String ledLevelNumber(int lvl);
    // void rollEffect();
    // void setupLighting();
    // long colToLong(String);
    uint64_t colorToValue(String);
    String valueToColor(long);

    // sched_type schedules[25];
    // int scheduleCount = 0;

    // const char *ledColBriPath = "/ledcol.txt";
    // const char *ledCountPath = "/ledcount.txt";
    // const char *ledStatePath = "/ledstate.txt";

    CRGB _leds[MAX_LEDS];
    // CRGB _rightLEDS[MAX_LEDS];

    CLEDController *LEDs;

    static const String colorValues[LED_NUM_COLORS][2];
};

extern Leds g_LEDsLeft;
extern Leds g_LEDsRight;

#endif // LIGHTS_H