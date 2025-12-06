#include "Web.h"
#include <ArduinoJson.h>

Web::Web() : apWebServer(nullptr), staWebServer(nullptr), ws("/ws") {}

void Web::startAPWebServer()
{
    Serial.printf("\nSetting AP (Access Point)\n");
    MainSys &sys = MainSys::getInstance();

    String networkName = WiFi.macAddress().c_str();
    networkName = networkName.substring(6);
#ifdef CLOCKS
    networkName = "Clock_" + networkName; // Add MAC address to name
#else
    networkName = "Light_" + networkName; // Add MAC address to name
#endif

    WiFi.softAP(networkName.c_str(), NULL, 6, 0, 4); // Channel 6, max 4 clients

    // Manually set IP (critical for ESP32-S3!)
    IPAddress apIP(192, 168, 4, 1);
    WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));

    Serial.printf("SSID: %s\n", networkName.c_str());
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());
    Serial.println("WiFi AP started");

    IPAddress IP = WiFi.softAPIP();

    Oled &oled = Oled::getInstance(); // Get the singleton instance
    oled.clearDisplay();
#ifdef OLED_TALL
    char sVersion[15];
    sprintf(sVersion, "%d.%d", sys.ver_major, sys.ver_minor);
    oled.writeLine("Setup Required v" + String(sVersion), 1);
    oled.writeLine("Connect to network:", 3);
    oled.writeLine(networkName, 4);
    oled.writeLine("Then: " + IP.toString(), 5);
#else
    oled.writeLine("Connect to network:", 0);
    oled.writeLine(networkName, 1);
    oled.writeLine("Then: " + IP.toString(), 2);
#endif
    apWebServer = new AsyncWebServer(80);
    // Setup the home page -------------------------------------------
    apWebServer->serveStatic("/", LittleFS, "/");
    apWebServer->serveStatic("/favicon.ico", LittleFS, "/favicon.ico");
    apWebServer->serveStatic("/wifisetup.css", LittleFS, "/wifisetup.css");
    apWebServer->serveStatic("/wifi-save.html", LittleFS, "/wifi-save.html");

    apWebServer->on("/", HTTP_GET, [](AsyncWebServerRequest *request)
                    { request->send(LittleFS, "/wifisetup.html", "text/html", false, apProcessor); });

    apWebServer->on("/", HTTP_POST, [](AsyncWebServerRequest *request)
                    { gotoSTAMode(request); });

    apWebServer->begin();
    Serial.printf("AP server started\n");
}
void Web::startSTAWebServer()
{
    staWebServer = new AsyncWebServer(80);

    // Serve static files
    staWebServer->serveStatic("/", LittleFS, "/");
    staWebServer->serveStatic("/favicon.ico", LittleFS, "/favicon.ico");
    staWebServer->serveStatic("/style.css", LittleFS, "/style.css");
    staWebServer->serveStatic("/clip.html", LittleFS, "/clip.html");
#ifdef CLOCKS
    // staWebServer->on("/", HTTP_GET, [](AsyncWebServerRequest *request)
    //                  { request->send(LittleFS, "/indexC.html", "text/html", false, staProcessor); });
    staWebServer->on("/", HTTP_GET, [](AsyncWebServerRequest *request)
                     {
                        AsyncWebServerResponse *response = request->beginResponse(LittleFS, "/indexC.html", "text/html", false, staProcessor);
                        response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
                        response->addHeader("Pragma", "no-cache");
                        response->addHeader("Expires", "-1");
                        request->send(response); });
#else
    // staWebServer->on("/", HTTP_GET, [](AsyncWebServerRequest *request)
    //                  { request->send(LittleFS, "/indexL.html", "text/html", false, staProcessor); });
    staWebServer->on("/", HTTP_GET, [](AsyncWebServerRequest *request)
                     {
                        AsyncWebServerResponse *response = request->beginResponse(LittleFS, "/indexL.html", "text/html", false, staProcessor);
                        response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
                        response->addHeader("Pragma", "no-cache");
                        response->addHeader("Expires", "-1");
                        request->send(response); });
#endif
    staWebServer->on("/description.xml", HTTP_GET, [this](AsyncWebServerRequest *request)
                     { getDescription(request); });

    staWebServer->on("/api/userid/lights", HTTP_GET, [this](AsyncWebServerRequest *request)
                     { getState(request); });

    staWebServer->on("/api/userid/lights/*", HTTP_GET, [this](AsyncWebServerRequest *request)
                     { getState(request); });

    // webServer.on("/debug/clip.html", HTTP_GET, [this](AsyncWebServerRequest *request)
    //              { clip(request); });

    // staWebServer->on("/api", HTTP_POST, [this](AsyncWebServerRequest *request)
    //                  { postDeviceType(request); });

    staWebServer->on("/api", HTTP_POST, [](AsyncWebServerRequest *request) {}, NULL, [this](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total)
                     { postDeviceType(request, data, len, index, total); });

    staWebServer->on("*", HTTP_PUT, [](AsyncWebServerRequest *request) {}, NULL, [this](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total)
                     { putState(request, data, len, index, total); });

    staWebServer->begin();
}
void Web::initWebSocket()
{
    ws.onEvent(onEvent);
    staWebServer->addHandler(&ws);
}
bool Web::setupWiFi(String ssid, String pw)
{
    MainSys &sys = MainSys::getInstance();
    Web &web = Web::getInstance();
    Oled &oled = Oled::getInstance();

    // Serial.printf("SSID: %s, PW: %s\n", ssid.c_str(), pw.c_str());

    if ((ssid == "") || pw == "")
    {
        return false;
    }

    for (int i = 1; i < 4; i++) // Three attempts to connect to WiFi
    {
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);
        WiFi.setAutoReconnect(true);
        WiFi.persistent(true);

        WiFi.begin(ssid.c_str(), pw.c_str());
        Serial.printf("WiFi Connecting...\n", String(i));
#ifdef OLED_TALL
        oled.writeLine("WiFi Connecting..." + String(i), 2);
#else
        oled.writeLine("WiFi Connecting..." + String(i), 1);
#endif
        unsigned long currentTick = millis();
        unsigned long previousTick = currentTick;
        while (WiFi.status() != WL_CONNECTED)
        {
            delay(500);
            currentTick = millis();
            if (currentTick - previousTick >= wifiTimeout)
                break;
        }
        if (WiFi.status() == WL_CONNECTED)
            break;
    }

    if (WiFi.status() != WL_CONNECTED) // Failure
    {
        Serial.println("WiFi failed to connect");

        Oled &oled = Oled::getInstance();
        oled.clearDisplay();
#ifdef OLED_TALL
        oled.writeLine("Connect failed:", 1);
        oled.writeLine("SSID: " + ssid, 3);
        oled.writeLine("PW: " + pw, 4);
#else
        oled.writeLine("Connect failed:", 0);
        oled.writeLine("SSID: " + ssid, 1);
        oled.writeLine("PW: " + pw, 2);
#endif
        return false;
    }

    web.ipLocalAddress = WiFi.localIP().toString();
    Serial.println(WiFi.localIP());
    // Setup Multicast DNS https://en.wikipedia.org/wiki/Multicast_DNS
    // You can open http://nuclearreactor.local in Chrome on a desktop
    Serial.printf("Setup MDNS for http://%s.local\n", sys.networkName.c_str());
    if (!MDNS.begin(sys.networkName.c_str()))
    {
        Serial.println("Error setting up MDNS responder!");
    }

    return true;
}

void Web::checkWiFi()
{
    MainSys &sys = MainSys::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();

    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("Wi-Fi lost! Reconnecting...");
        fileManager.writeLog(LogCodes::WIFILOST, "Reconnecting...");

        WiFi.disconnect();
        delay(1000);
        setupWiFi(sys.ssid, sys.pass);
    }
}

void Web::gotoSTAMode(AsyncWebServerRequest *request)
{
    // Serial.println("POST request received");
    int params = request->params();
    FileMgr &fileManager = FileMgr::getInstance();
    // Leds &leds = Leds::getInstance();
    MainSys &sys = MainSys::getInstance();

    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (p->isPost())
        {
            Serial.printf("POST[%s]: %s\n", p->name().c_str(), p->value().c_str());

            // HTTP POST discoveryname value
            if (p->name() == "discoveryname")
            {
                sys.discoveryName = p->value().c_str();
                Serial.print("Discovery name set to: ");
                Serial.println(sys.discoveryName);
                // Write file to save value
                fileManager.fwrite(sys.discoveryNamePath, sys.discoveryName.c_str());
            }

            // HTTP POST networkname value
            if (p->name() == "networkname")
            {
                sys.networkName = p->value().c_str();
                Serial.print("Netowrk (DNS) name set to: ");
                Serial.println(sys.networkName);
                // Write file to save value
                fileManager.fwrite(sys.networkNamePath, sys.networkName.c_str());
            }

            // HTTP POST ssid value
            if (p->name() == "ssid")
            {
                sys.ssid = p->value().c_str();
                Serial.print("SSID set to: ");
                Serial.println(sys.ssid);
                // Write file to save value
                fileManager.fwrite(sys.ssidPath, sys.ssid.c_str());
            }

            // HTTP POST pw value
            if (p->name() == "password")
            {
                sys.pass = p->value().c_str();
                Serial.print("Password set to: ");
                Serial.println(sys.pass);
                // Write file to save value
                fileManager.fwrite(sys.passPath, sys.pass.c_str());
            }

            // HTTP POST dns value
            if (p->name() == "ledl")
            {
                LEDsLeft.putLEDCount((p->value().toInt() > MAX_LEDS) ? MAX_LEDS : p->value().toInt());
                Serial.print("LED Count Left set to: ");
                Serial.println(LEDsLeft.getLEDCount());
            }

            // HTTP POST dns value
            if (p->name() == "ledr")
            {
                LEDsRight.putLEDCount((p->value().toInt() > MAX_LEDS) ? MAX_LEDS : p->value().toInt());
                Serial.print("LED Count Right set to: ");
                Serial.println(LEDsRight.getLEDCount());
            }
        }

        // leds.saveLedCount();
        fileManager.archiveConfig();
    }

    request->send(LittleFS, "/wifi-save.html", "text/html", false, apProcessor);
    delay(3000);
    ESP.restart();
}
String Web::staProcessor(const String &var)
{
    // Replaces the text between %match% in spiffs index.html on upload with actual variables

#ifdef CLOCKS
    ClockMgr &clock = ClockMgr::getInstance();
#endif
    TimeMgr &time = TimeMgr::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();
    MainSys &sys = MainSys::getInstance();

    String sRet;

    if (var == "LEDS_MAX")
    {
        sRet = String(MAX_LEDS);
    }
    if (var == "LED_COUNT_LEFT")
    {
        sRet = String(LEDsLeft.getLEDCount());
    }
    if (var == "LED_COUNT_RIGHT")
    {
        sRet = String(LEDsRight.getLEDCount());
    }
    if (var == "DISCOVERYNAME")
    {
        sRet = sys.discoveryName;
    }
    if (var == "ROLLING_SPEED")
    {
        sRet = String(abs(LEDsLeft._effects->rollingSpeed - 25));
    }
    if (var == "TWINKLE_DENSITY")
    {
        sRet = String(LEDsLeft._effects->twinkleDensity);
    }
    if (var == "TWINKLE_SPEED")
    {
        sRet = String(abs(LEDsLeft._effects->twinkleSpeed - 100));
    }
    if (var == "COMET_LENGTH")
    {
        sRet = String(LEDsLeft._effects->cometLength);
    }
    if (var == "COMET_TAIL")
    {
        sRet = String(abs(LEDsLeft._effects->cometTail - 200));
    }
    if (var == "COMET_COLOR")
    {
        sRet = String(LEDsLeft._effects->cometColor);
    }
    if (var == "COMET_SPEED")
    {
        sRet = String(abs(LEDsLeft._effects->cometSpeed - 50));
    }
    if (var == "COLORSELECT")
    {
        for (int i = 0; i < 23; i++)
        {
            sRet += "<option ";
            if (LEDsLeft.colorValues[i][1] == LEDsLeft.getColor())
                sRet += "selected ";
            sRet += "value='" + LEDsLeft.colorValues[i][1] + "'>" + LEDsLeft.colorValues[i][1] + "</option>";
        }
    }
    if (var == "BRIGHTNESS")
    {
        int val = (LEDsLeft.getBrightness() / 254.0) * 100.0;
        // Serial.printf("Sending brightness to web:[%d]", val);
        sRet = String(val);
    }
#ifdef CLOCKS
    if (var == "LOCALTIME")
    {
        sRet = time.getTime("%r").c_str();
    }
    if (var == "STEPS_HOUR")
    {
        sRet = String(clock.stepsHour);
    }
    if (var == "SENSOR_HIT")
    {
        sRet = sys.toLog[sys.SENSOR_HIT] ? "checked" : "";
    }
    if (var == "CLOCK_SYNC")
    {
        sRet = sys.toLog[sys.CLOCK_SYNC] ? "checked" : "";
    }
    if (var == "SYNC_TIME")
    {
        sRet = sys.toLog[sys.SYNC_TIME] ? "checked" : "";
    }
#endif
    if (var == "LED_CHANGE")
    {
        sRet = sys.toLog[sys.LED_CHANGE] ? "checked" : "";
    }
    if (var == "SMART_HOME")
    {
        sRet = sys.toLog[sys.SMART_HOME] ? "checked" : "";
    }
    if (var == "TWINKLE_SPEED_MAX")
    {
        sRet = LEDsLeft._effects->twinkleMaxSpeed;
    }

    // if (var == "SYSTEMINFO")
    //     sRet = fileManager.formatSysInfo();

    // if (var == "LOGS")
    //     sRet = fileManager.formatLogs();

    // Serial.printf("staProcessor. var:[%s], sRet:[%s]\n", var.c_str(), sRet.c_str());
    return sRet;
}
String Web::apProcessor(const String &var)
{
    // Replaces the text between %match% in spiffs index.html on upload with actual variables
    MainSys &sys = MainSys::getInstance();
    // Leds &leds = Leds::getInstance();

    String sRet;

    if (var == "DISCOVERYNAME")
    {
        sRet = sys.discoveryName;
    }
    if (var == "NETWORKNAME")
    {
        sRet = sys.networkName;
    }
    if (var == "PWD")
    {
        sRet = sys.pass;
    }
    if (var == "SSID")
    {
        sRet = sys.ssid;
    }
    if (var == "LEDL")
    {
        sRet = String(LEDsLeft.getLEDCount());
    }
    if (var == "LEDR")
    {
        sRet = String(LEDsLeft.getLEDCount());
    }
    if (var == "SETUP_TYPE")
    {
#ifdef CLOCKS
        sRet = "Clock";
#else
        sRet = "Light Strip";
#endif
    }
    if (var == "VISIBILITY")
    {
#ifdef CLOCKS
        sRet = "style = \"display:none\">";
#else
        sRet = "";
#endif
    }
    if (var == "REQUIRED")
    {
#ifdef CLOCKS
        sRet = "";
#else
        sRet = "required";
#endif
    }

    return sRet;
}
void Web::onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len)
{
    DEBUG_MSG_WEB("WebSocket event: %d\n", type);
    switch (type)
    {
    case WS_EVT_CONNECT:
        DEBUG_MSG_WEB("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
        break;
    case WS_EVT_DISCONNECT:
        DEBUG_MSG_WEB("WebSocket client #%u disconnected\n", client->id());
        break;
    case WS_EVT_DATA:
        handleWebSocketMessage(arg, data, len);
        break;
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
        break;
    }
}
void Web::setState(unsigned char id, bool state, unsigned char bri, short ct, unsigned int hue, unsigned char sat, char mode)
{
    HueBridge &hueBridge = HueBridge::getInstance();

    if (id < hueBridge.hueLights.size())
    {
        hueBridge.hueLights[id].state = state;
        hueBridge.hueLights[id].bri = bri = bri;
        hueBridge.hueLights[id].ct = ct;
        hueBridge.hueLights[id].hue = hue;
        hueBridge.hueLights[id].sat = sat;
        hueBridge.hueLights[id].mode = mode;

        // Serial.printf("In setState. _setCallback is %s\n", hueBridge._setCallback ? "True" : "False");
        if (hueBridge._setCallback)
        {
            hueBridge._setCallback(id, hueBridge.hueLights[id].state, hueBridge.hueLights[id].bri,
                                   hueBridge.hueLights[id].ct, hueBridge.hueLights[id].hue,
                                   hueBridge.hueLights[id].sat, hueBridge.hueLights[id].mode);
        }
    }
}
void Web::getDescription(AsyncWebServerRequest *request)
{
    DEBUG_MSG_HUE("\nHandling bridgeGetDescription (GET %s) request from %s\n", request->url().c_str(), request->client()->remoteIP().toString().c_str());
    // Serial.printf("GET - %s from:[%s] \n", request->url().c_str(), request->url().c_str(), request->client()->remoteIP().toString().c_str());

    IPAddress ip = WiFi.localIP();
    String mac = WiFi.macAddress();
    mac.replace(":", "");
    mac.toLowerCase();

    char response[strlen_P(HUE_DESCRIPTION_TEMPLATE) + 64];
    snprintf_P(
        response, sizeof(response),
        HUE_DESCRIPTION_TEMPLATE,
        ip[0], ip[1], ip[2], ip[3], // URLBase
        ip[0], ip[1], ip[2], ip[3], // friendlyName
        mac.c_str(),                // serialNumber
        mac.c_str()                 // UDN
    );

    request->send(200, "text/xml", response);

    DEBUG_MSG_HUE("Send to Alexa:\n%s\n", response);
}
void Web::postDeviceType(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total)
{
    HueBridge &hueBridge = HueBridge::getInstance();

    DEBUG_MSG_HUE("\nHandling bridgePostDeviceType (POST %s) request from %s\n", request->url().c_str(), request->client()->remoteIP().toString().c_str());

    String body = ""; // Store body content
    // Append received data to the string
    for (size_t i = 0; i < len; i++)
    {
        body += (char)data[i];
    }
    // DEBUG_MSG_HUE("   body: %s\n", body.c_str());
    // Serial.printf("POST - %s from:[%s] body:[%s]\n", request->url().c_str(), request->url().c_str(), request->client()->remoteIP().toString().c_str(), body);

    if (body.length() > 0)
    {
        DEBUG_MSG_HUE("POST body: [%s]\n", body.c_str());

        char buffer[strlen_P(HUE_USER_JSON_TEMPLATE) + 10];
        snprintf_P(
            buffer, sizeof(buffer),
            HUE_USER_JSON_TEMPLATE,
            "userid");
        request->send(200, "application/json", buffer);
        DEBUG_MSG_HUE("Returing: %s\n", buffer);
    }
    else
    {
        request->send(400, "application/json", "{\"status\":\"error\", \"message\":\"No body provided\"}");
        DEBUG_MSG_HUE("No body provided\n");
    }
}
// void Web::postDeviceType(AsyncWebServerRequest *request)
// {
//     DEBUG_MSG_HUE("\nHandling bridgePostDeviceType (POST %s) request from %s\n", request->url().c_str(), request->client()->remoteIP().toString().c_str());
//     // if (request->hasParam("body", true))
//     // {
//     //     AsyncWebParameter *p = request->getParam("body", true);
//     //     String body = p->value();
//     //     DEBUG_MSG_HUE("POST body: [%s]\n", body.c_str());

//     char buffer[strlen_P(HUE_USER_JSON_TEMPLATE) + 10];
//     snprintf_P(
//         buffer, sizeof(buffer),
//         HUE_USER_JSON_TEMPLATE,
//         "userid");
//     request->send(200, "application/json", buffer);
//     DEBUG_MSG_HUE("   Returing: %s\n", buffer);
//     // }
//     // else
//     // {
//     //     request->send(400, "application/json", "{\"status\":\"error\", \"message\":\"No body provided\"}");
//     //     DEBUG_MSG_HUE("No body provided\n");
//     // }
// }
void Web::getState(AsyncWebServerRequest *request)
{
    HueBridge &hueBridge = HueBridge::getInstance();
    DEBUG_MSG_HUE("\nHandling bridgeGetState (GET %s) request from %s\n", request->url().c_str(), request->client()->remoteIP().toString().c_str());
    // Serial.printf("GET - %s from:[%s]\n", request->url().c_str(), request->client()->remoteIP().toString().c_str());

    String url = request->url().c_str(); // Get the full URL
    // Extract the dynamic part of the URL (e.g., the value inside {})
    int startIndex = url.lastIndexOf('/') + 1;
    int lightId = url.substring(startIndex).toInt();
    // DEBUG_MSG_HUE("   lightId: %d, url: %s, #lights: %d\n", lightId, url.c_str(), hueBridge.hueLights.size());
    // DEBUG_MSG_HUE("   hueBridge.hueLights[0].name: %s\n", hueBridge.hueLights[0].name);
    // DEBUG_MSG_HUE("   deviceJson(0): %s\n", deviceJson(0));

    // Process the lightId
    String response;
    if (lightId == 0) // Client is requesting all devices
    {
        response += "{";
        for (unsigned char i = 0; i < hueBridge.hueLights.size(); i++)
        {
            if (i > 0)
            {
                response += ",";
            }
            response += "\"" + String(i + 1) + "\":" + hueBridge.deviceJson(i);
        }
        response += "}";
    }
    else // Client is requesting a single device
    {
        response = hueBridge.deviceJson((lightId - 1));
    }

    // response = "{\"lightId\":\"" + String(lightId) + "\", \"state\":\"on\"}";
    DEBUG_MSG_HUE("   Response: %s\n", response.c_str());
    request->send(200, "application/json", response);
}
void Web::putState(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total)
{
    HueBridge &hueBridge = HueBridge::getInstance();

    // Serial.printf("\nHandling bridgePutState (PUT %s) request from %s\n", request->url().c_str(), request->client()->remoteIP().toString().c_str());
    DEBUG_MSG_HUE("\nHandling bridgePutState (PUT %s) request from %s\n", request->url().c_str(), request->client()->remoteIP().toString().c_str());

    String url = request->url().c_str(); // Get the full URL
    // Extract the dynamic part of the URL (e.g., the value inside {})
    int startIndex = url.indexOf("/lights/") + 8; // Start after "/lights/"
    int endIndex = url.indexOf("/state", startIndex);
    int lightId = url.substring(startIndex, endIndex).toInt();
    Serial.printf("   lightId: %d, url: %s\n", lightId, url.c_str());

    String body = ""; // Store body content
    // Append received data to the string
    for (size_t i = 0; i < len; i++)
    {
        body += (char)data[i];
    }
    Serial.printf("   body: %s\n", body.c_str());
    // Serial.printf("PUT - %s from:[%s] body:[%s]\n", request->url().c_str(), request->client()->remoteIP().toString().c_str(), body.c_str());

    if (body.length() > 0)
    {
        if (body.length() == 0) // Error, no body
        {
            char response[strlen_P(HUE_ERROR_TEMPLATE) + request->url().length() + 40];
            snprintf_P(
                response, sizeof(response),
                HUE_ERROR_TEMPLATE,
                5,
                request->url().c_str(),
                "invalid/missing parameters in body");
            request->send(400, "application/json", response);
        }
        else if (lightId == 0 || lightId > hueBridge.hueLights.size()) // Error, id outside range
        {
            char response[strlen_P(HUE_ERROR_TEMPLATE) + request->url().length() + 30];
            snprintf_P(
                response, sizeof(response),
                HUE_ERROR_TEMPLATE,
                3,
                request->url().c_str(),
                "resource not available");
            request->send(400, "application/json", response);
        }
        else
        {
            --lightId;
            SimpleJson json;
            json.parse(body);

            // Capture values from Hue bridge PUT command. Copy previous values if no values sent this time.
            // These values are passed to Leds::setHueLights function (setState below).
            unsigned char bri = json.hasProperty("bri") ? json["bri"].getInt() : hueBridge.hueLights[lightId].bri;
            short ct = json.hasProperty("ct") ? json["ct"].getInt() : hueBridge.hueLights[lightId].ct;
            unsigned int hue = json.hasProperty("hue") ? json["hue"].getInt() : hueBridge.hueLights[lightId].hue;
            unsigned char sat = json.hasProperty("sat") ? json["sat"].getInt() : hueBridge.hueLights[lightId].sat;

            // xy beats ct beats hue, sat
            char mode = json.hasProperty("xy") ? 'x' : json.hasProperty("ct")                             ? 'c'
                                                   : (json.hasProperty("hue") && json.hasProperty("sat")) ? 'h'
                                                                                                          : hueBridge.hueLights[lightId].mode;
            setState(lightId, json["on"].getBool(), bri, ct, hue, sat, mode); // Process the Alexa command to our lights.

            // Determine and send validation back to Alexa.
            char buffer[50];
            String rep = "[";
            snprintf(buffer, sizeof(buffer), "{\"success\":{\"/lights/%d/state/on\":%s}}", lightId + 1, hueBridge.hueLights[lightId].state ? "true" : "false");
            rep += buffer;
            if (json.hasProperty("bri"))
            {
                snprintf(buffer, sizeof(buffer), ",{\"success\":{\"/lights/%d/state/bri\":%d}}", lightId + 1, hueBridge.hueLights[lightId].bri);
                rep += buffer;
            }
            if (json.hasProperty("hue"))
            {
                snprintf(buffer, sizeof(buffer), ",{\"success\":{\"/lights/%d/state/hue\":%d}}", lightId + 1, hueBridge.hueLights[lightId].hue);
                rep += buffer;
            }
            if (json.hasProperty("sat"))
            {
                snprintf(buffer, sizeof(buffer), ",{\"success\":{\"/lights/%d/state/sat\":%d}}", lightId + 1, hueBridge.hueLights[lightId].sat);
                rep += buffer;
            }
            if (json.hasProperty("ct"))
            {
                snprintf(buffer, sizeof(buffer), ",{\"success\":{\"/lights/%d/state/ct\":%d}}", lightId + 1, hueBridge.hueLights[lightId].ct);
                rep += buffer;
            }
            rep += "]";
            // Serial.println(rep.c_str());
            request->send(200, "application/json", rep.c_str());
        }
    }
}
void Web::handleWebSocketMessage(void *arg, uint8_t *data, size_t len)
{
    MainSys &sys = MainSys::getInstance();
    // Leds &leds = Leds::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();
    Oled &oled = Oled::getInstance();
    Web &web = Web::getInstance();
    TimeMgr &time = TimeMgr::getInstance();
    // Effects &effects = Effects::getInstance();
#ifdef CLOCKS
    ClockMgr &clock = ClockMgr::getInstance();
#endif

    AwsFrameInfo *info = (AwsFrameInfo *)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT)
    {
        // DynamicJsonDocument doc(1024);
        JsonDocument receivedDoc;
        JsonDocument sendDoc;
        DeserializationError error = deserializeJson(receivedDoc, data);

        if (error)
        {
            Serial.print(F("deserializeJson() failed: "));
            Serial.println(error.f_str());
            return;
        }

        // Handle different actions
        const char *action = receivedDoc["action"];

        // Serial.printf("websocket action: %s\n", action);

#ifdef CLOCKS
        if (strcmp(action, "refresh_time") == 0)
        {
            String sTime = time.getTime("%r");
            sendDoc["type"] = "show_time";
            sendDoc["local_time"] = sTime;
            String output;
            serializeJson(sendDoc, output);
            // Serial.println(output);
            web.ws.textAll(output);
        }
        else if (strcmp(action, "step_cw") == 0) // Mcrostep clockwise
        {
            if (!clock.isMovingMotor)
                clock.rotate(20);
        }
        if (strcmp(action, "step_ccw") == 0) // Microstep counter clockwise
        {
            if (!clock.isMovingMotor)
                clock.rotate(-20);
        }
        if (strcmp(action, "set_clock") == 0) // Update the clock time
        {
            String tim = receivedDoc["clock_time"].as<String>();
            if (tim != "") // ignore blank time value
            {
                clock.clockTime = tim;
                // Serial.printf("Websocket Setting time... time:[%s]\n", clock.clockTime);
                if (!clock.isMovingMotor) // ignore if currently moving the clock motor
                {
                    clock.setClock();
                }
            }
        }
        if (strcmp(action, "sensor_avg") == 0)
        {
            if (!clock.isMovingMotor)
                clock.getAverageSensor();
        }
        if (strcmp(action, "hour_steps") == 0)
        {
        }
        if (strcmp(action, "sensor_config") == 0)
        {
            if (!clock.isMovingMotor)
                clock.configSensor();
        }
        if (strcmp(action, "sensor_backward") == 0)
        {
            clock.configSensorStep(-10);
        }
        if (strcmp(action, "sensor_forward") == 0)
        {
            clock.configSensorStep(10);
        }
        if (strcmp(action, "sensor_config_finish") == 0)
        {
            // Serial.println("Recieved from web: sensor_config_finish");
            if (!clock.isMovingMotor)
                clock.configSensorFinish();
        }
#endif
        if (strcmp(action, "save_settings") == 0)
        {
            JsonObject config = receivedDoc["config"];

            fileManager.saveSettings(config);

            action = "get_settings";
        }
        if (strcmp(action, "get_settings") == 0)
        {
            sendDoc["type"] = "config_update";
            JsonObject config = sendDoc["config"].to<JsonObject>();
            config["ledLeftCount"] = String(LEDsLeft.getLEDCount());
            config["ledRightCount"] = String(LEDsRight.getLEDCount());
#ifdef CLOCKS
            config["motorSteps"] = String(clock.stepsHour);
            config["motorDir"] = (clock.stepperPorts == clock.stepperPortsNormal) ? "Normal" : "Reverse";
#endif
            config["timezone"] = time.timeZonePOSIX;
            String output;
            serializeJson(sendDoc, output);
            web.ws.textAll(output);
        }
        if (strcmp(action, "get_lighting") == 0)
        {
            // if (receivedDoc["branch"].as<String>() == "L")
            //     LEDsLeft.updateWebLighting();
            // else
            //     LEDsRight.updateWebLighting();
            web.updateWebLighting();
        }
#ifdef CLOCKS
        if (strcmp(action, "set_lighting") == 0)
        {
            const char *branch = receivedDoc["branch"];
            bool useLeft = (strcmp(branch, "L") == 0);
            Leds *led = useLeft ? &LEDsLeft : &LEDsRight;

            String color = receivedDoc["color"].as<String>();
            int brightness = receivedDoc["brightness"].as<String>().toInt();
            // Serial.printf("set_lighting - color:[%s], brightness:[%d], branch:[%s]\n", color, brightness, branch);

            led->putColor(color);
            led->putBrightness(254 * brightness / 100);
            led->updateLights();

            fileManager.archiveConfig();
        }
#else
        if (strcmp(action, "set_lighting") == 0)
        {
            String color = receivedDoc["color"].as<String>();
            int brightness = receivedDoc["brightness"].as<String>().toInt();
            // Serial.printf("set_lighting - color:[%s], brightness:[%d]\n", color, brightness);

            LEDsLeft.putColor(color);
            LEDsLeft.putBrightness(254 * brightness / 100);
            LEDsLeft.updateLights();
            LEDsRight.putColor(color);
            LEDsRight.putBrightness(254 * brightness / 100);
            LEDsRight.updateLights();

            fileManager.archiveConfig();
        }
#endif
        if (strcmp(action, "updateLogging") == 0)
        {
#ifdef CLOCKS
            sys.toLog[sys.SENSOR_HIT] = receivedDoc["sensorHit"].as<boolean>();
            sys.toLog[sys.SYNC_TIME] = receivedDoc["syncTime"].as<boolean>();
            sys.toLog[sys.CLOCK_SYNC] = receivedDoc["clockSync"].as<boolean>();
#endif
            sys.toLog[sys.LED_CHANGE] = receivedDoc["ledChange"].as<boolean>();
            sys.toLog[sys.SMART_HOME] = receivedDoc["smartHome"].as<boolean>();

            fileManager.archiveConfig();
        }
        if (strcmp(action, "set_effect") == 0)
#ifdef CLOCKS
        {
            char vals[64] = "";

            const char *effect = receivedDoc["effect"];
            const char *branch = receivedDoc["branch"];

            bool useLeft = (strcmp(branch, "L") == 0);
            Serial.printf(", useleft = [%s]", useLeft ? "True" : "False");
            Leds *led = useLeft ? &LEDsLeft : &LEDsRight;

            // ADD NULL CHECKS
            if (led == nullptr)
            {
                Serial.println("ERROR: led is null!");
                return;
            }
            if (led->_effects == nullptr)
            {
                Serial.println("ERROR: led->_effects is null!");
                return;
            }

            // Serial.println("After checks...");
            if (strcmp(effect, "twinkle") == 0)
            {
                led->_effects->twinkleDensity = receivedDoc["density"].as<String>().toInt();
                led->_effects->twinkleSpeed = abs(receivedDoc["speed"].as<String>().toInt() - led->_effects->twinkleMaxSpeed);
                sprintf(vals, "twinkle: density-[%d], speed-[%d]", led->_effects->twinkleDensity, led->_effects->twinkleSpeed);
            }
            if (strcmp(effect, "comet") == 0)
            {
                led->_effects->cometLength = receivedDoc["length"].as<String>().toInt();
                led->_effects->cometTail = abs(receivedDoc["tail"].as<String>().toInt() - 200);
                led->_effects->cometColor = receivedDoc["color"].as<String>().toInt();
                led->_effects->cometSpeed = abs(receivedDoc["speed"].as<String>().toInt() - 50);
                sprintf(vals, "Comet: len-[%d], tail-[%d], color-[%d], speed-[%d]", led->_effects->cometLength, led->_effects->cometTail, led->_effects->cometColor, led->_effects->cometSpeed);
            }
            if (strcmp(effect, "rolling") == 0)
            {
                led->_effects->rollingSpeed = abs(receivedDoc["speed"].as<String>().toInt() - 20);
                sprintf(vals, "Rolling: speed-[%d]", led->_effects->rollingSpeed);
            }
            Serial.printf(", vals: [%s]\n", vals);
            fileManager.archiveConfig();
        }
#else // LIGHTS
        {
            char vals[64] = "";

            const char *effect = receivedDoc["effect"];

            // Serial.println("After checks...");
            if (strcmp(effect, "twinkle") == 0)
            {
                LEDsLeft._effects->twinkleDensity = receivedDoc["density"].as<String>().toInt();
                LEDsLeft._effects->twinkleSpeed = abs(receivedDoc["speed"].as<String>().toInt() - LEDsLeft._effects->twinkleMaxSpeed);
                LEDsRight._effects->twinkleDensity = receivedDoc["density"].as<String>().toInt();
                LEDsRight._effects->twinkleSpeed = abs(receivedDoc["speed"].as<String>().toInt() - LEDsRight._effects->twinkleMaxSpeed);
                sprintf(vals, "twinkle: density-[%d], speed-[%d]", LEDsLeft._effects->twinkleDensity, LEDsLeft._effects->twinkleSpeed);
            }
            if (strcmp(effect, "comet") == 0)
            {
                LEDsLeft._effects->cometLength = receivedDoc["length"].as<String>().toInt();
                LEDsLeft._effects->cometTail = abs(receivedDoc["tail"].as<String>().toInt() - 200);
                LEDsLeft._effects->cometColor = receivedDoc["color"].as<String>().toInt();
                LEDsLeft._effects->cometSpeed = abs(receivedDoc["speed"].as<String>().toInt() - 50);
                LEDsRight._effects->cometLength = receivedDoc["length"].as<String>().toInt();
                LEDsRight._effects->cometTail = abs(receivedDoc["tail"].as<String>().toInt() - 200);
                LEDsRight._effects->cometColor = receivedDoc["color"].as<String>().toInt();
                LEDsRight._effects->cometSpeed = abs(receivedDoc["speed"].as<String>().toInt() - 50);
                sprintf(vals, "Comet: len-[%d], tail-[%d], color-[%d], speed-[%d]", LEDsLeft._effects->cometLength, LEDsLeft._effects->cometTail, LEDsLeft._effects->cometColor, LEDsLeft._effects->cometSpeed);
            }
            if (strcmp(effect, "rolling") == 0)
            {
                LEDsLeft._effects->rollingSpeed = abs(receivedDoc["speed"].as<String>().toInt() - 20);
                LEDsRight._effects->rollingSpeed = abs(receivedDoc["speed"].as<String>().toInt() - 20);
                sprintf(vals, "Rolling: speed-[%d]", LEDsLeft._effects->rollingSpeed);
            }
            Serial.printf(", vals: [%s]\n", vals);
            fileManager.archiveConfig();
        }
#endif
        if (strcmp(action, "refresh_logs") == 0)
        {
            sendDoc["type"] = "refresh_logs";
            sendDoc["logs"] = fileManager.formatLogs();
        }
        if (strcmp(action, "delete_logs") == 0)
        {
            LittleFS.remove(fileManager.logFilePath);

            sendDoc["type"] = "refresh_logs";
            sendDoc["logs"] = "No Logs";
        }
        if (strcmp(action, "refresh_info") == 0)
        {
            String sysInfo = fileManager.formatSysInfo();
            sendDoc["type"] = "show_info";
            sendDoc["info"] = sysInfo;
        }
        if (strcmp(action, "set_roll_multi") == 0)
        {
            // effects->rollMultiplier = receivedDoc["roll_multi"].as<String>().toInt();
        }
        if (strcmp(action, "clear_wifi") == 0)
        {
            fileManager.writeLog(LogCodes::WIFI_DEL, "rebooting...");

            sys.pass = "";
            sys.ssid = "";
            sys.discoveryName = "";
            sys.networkName = "";
            time.timeZoneIANA = "";
            time.timeZonePOSIX = "";
#ifdef CLOCKS
            clock.sensorBaseline = 0;
#endif
            fileManager.archiveConfig();
            fileManager.remove(fileManager.clockTimePath);

            delay(3000);
            ESP.restart();
        }
        if (strcmp(action, "reboot") == 0)
        {

            // clock.testHour();
            fileManager.writeLog(LogCodes::REBOOT, "rebooting...");
            delay(1000);
            ESP.restart();
        }
#ifdef CLOCKS
        if (strcmp(action, "changeSensorHitMinute") == 0)
        {
            clock.sensorHitTime = receivedDoc["setTo"].as<String>().toInt();
        }
#endif
        if (sendDoc.size() > 0)
        {
            String output;
            serializeJson(sendDoc, output);
            web.ws.textAll(output);
        }
    }
}

void Web::updateWebLighting()
{
    Web &web = Web::getInstance();

    int briL = ceil((LEDsLeft.getBrightness() / 254.0) * 100.0);
    int briR = ceil((LEDsRight.getBrightness() / 254.0) * 100.0);

    JsonDocument doc;
    doc["type"] = "lighting";
    doc["colorL"] = LEDsLeft.getColor();
    doc["colorR"] = LEDsRight.getColor();
    doc["brightL"] = String(briL);
    doc["brightR"] = String(briR);
    doc["rollingSpeedL"] = LEDsLeft._effects->rollingSpeed;
    doc["rollingSpeedR"] = LEDsRight._effects->rollingSpeed;
    doc["twinkleSpeedL"] = LEDsLeft._effects->twinkleMaxSpeed - LEDsLeft._effects->twinkleSpeed;
    doc["twinkleSpeedR"] = LEDsRight._effects->twinkleMaxSpeed - LEDsRight._effects->twinkleSpeed;
    doc["twinkleDensityL"] = LEDsLeft._effects->twinkleDensity;
    doc["twinkleDensityR"] = LEDsRight._effects->twinkleDensity;

    doc["cometLengthL"] = LEDsLeft._effects->cometLength;
    doc["cometLengthR"] = LEDsRight._effects->cometLength;
    doc["cometTailLengthL"] = LEDsLeft._effects->cometTail;
    doc["cometTailLengthR"] = LEDsRight._effects->cometTail;
    doc["cometColorShiftL"] = LEDsLeft._effects->cometColor;
    doc["cometColorShiftR"] = LEDsRight._effects->cometColor;
    doc["cometSpeedL"] = LEDsLeft._effects->cometSpeed;
    doc["cometSpeedR"] = LEDsRight._effects->cometSpeed;

    String output;
    serializeJson(doc, output);
    // Serial.println("Sending lighting info to web page...");
    // Serial.printf(" Left:  color:[%s], brightness:[%d]\n", LEDsLeft.getColor(), briL);
    // Serial.printf(" Right: color:[%s], brightness:[%d]\n", LEDsRight.getColor(), briR);
    web.ws.textAll(output);
}
