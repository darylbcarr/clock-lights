#ifndef HUEBRIDGE_H
#define HUEBRIDGE_H

#include "main.h"

class UPnP;

// #define DEBUG_HUE Serial
#ifdef DEBUG_HUE
#if defined(ARDUINO_ARCH_ESP32)
#define DEBUG_MSG_HUE(fmt, ...)                              \
    {                                                        \
        DEBUG_HUE.printf_P((PGM_P)PSTR(fmt), ##__VA_ARGS__); \
    }
#else
#error Platform not supported
#endif
#else
#define DEBUG_MSG_HUE(...)
#endif

typedef struct
{
    char *name;
    bool state;
    unsigned char bri;
    char uniqueid[28];
    short ct;
    unsigned int hue;
    unsigned char sat;
    char mode;

} device_t;

typedef std::function<void(unsigned char, bool, unsigned char, short, unsigned int, unsigned char, char)> TSetStateCallback;

class HueBridge
{
public:
    static HueBridge &getInstance()
    {
        static HueBridge instance; // Static instance created once
        return instance;
    }

    // HueBridge(AsyncWebServer *server);

    void start();
    unsigned char addDevice(const char *device_name);
    void handle();
    String deviceJson(unsigned char id);
    // void saveLights(void);
    // void loadLights(void);

    void onSetState(TSetStateCallback fn) { _setCallback = fn; }
    void setHueLights(unsigned char id, bool state, unsigned char bri, short ct, unsigned int hue, unsigned char sat, char mode);
    std::vector<device_t> hueLights;
    TSetStateCallback _setCallback = NULL;

private:
    HueBridge();
    ~HueBridge();
    HueBridge(const HueBridge &) = delete;
    HueBridge &operator=(const HueBridge &) = delete;

    UPnP *upnp;
    String uuid = "";
};

#endif // HUEBRIDGE_H