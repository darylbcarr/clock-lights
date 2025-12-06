#ifndef WEB_H
#define WEB_H

#include "main.h"

// #define DEBUG_WEB Serial
#ifdef DEBUG_WEB
#if defined(ARDUINO_ARCH_ESP32)
#define DEBUG_MSG_WEB(fmt, ...)                              \
    {                                                        \
        DEBUG_WEB.printf_P((PGM_P)PSTR(fmt), ##__VA_ARGS__); \
    }
#else
#error Platform not supported
#endif
#else
#define DEBUG_MSG_WEB(...)
#endif

class Web
{
public:
    static Web &getInstance()
    {
        static Web instance; // Static instance created once
        return instance;
    }

    void initWebSocket();
    bool setupWiFi(String, String);
    void checkWiFi();
    void startAPWebServer();
    void startSTAWebServer();
    void updateWebLighting();

    static void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);
    static String staProcessor(const String &var);
    static String apProcessor(const String &var);
    static void gotoSTAMode(AsyncWebServerRequest *request);
    String getLocalIPAddress() { return ipLocalAddress; }
    String getInternetIPAddress() { return ipLocalAddress; }

    const long wifiTimeout = 10000; // WiFi connection attemp limit - 10 seconds

    AsyncWebServer *apWebServer;
    AsyncWebServer *staWebServer;
    AsyncWebSocket ws;

private:
    Web();
    Web(const Web &) = delete;
    Web &operator=(const Web &) = delete;

    String ipLocalAddress;
    String ipInternetAddress;

    void getDescription(AsyncWebServerRequest *request);
    void getState(AsyncWebServerRequest *request);
    void putState(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);
    void postDeviceType(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);
    // void postDeviceType(AsyncWebServerRequest *request);
    void setState(unsigned char id, bool state, unsigned char bri, short ct, unsigned int hue, unsigned char sat, char mode);
    // void bridgeclip(AsyncWebServerRequest *request);

    static void handleWebSocketMessage(void *arg, uint8_t *data, size_t len);
};

#endif // WEB_H