#include "HueBridge.h"
#include "UPnP.h"

std::vector<device_t> hueLights;
TSetStateCallback _setCallback = NULL;

HueBridge::HueBridge() : upnp(new UPnP()) {}
HueBridge::~HueBridge()
{
    delete upnp; // Clean up in destructor
}

void HueBridge::start()
{
    upnp->init();
}

unsigned char HueBridge::addDevice(const char *device_name)
{
    device_t device;
    unsigned int device_id = hueLights.size();

    // init properties
    device.name = strdup(device_name);
    device.state = false;
    device.bri = 254;
    device.hue = 0;
    device.sat = 0;
    device.ct = 153;   // must be 153 - 500
    device.mode = 'x'; // possible values 'hs', 'xy', 'ct'

    // create the uniqueid
    String mac = WiFi.macAddress();

    // snprintf(device.uniqueid, 27, "%s:%s-%02X", mac.c_str(), "00:00", device_id);
    snprintf(device.uniqueid, 27, "%s:%s%02X-0b", mac.c_str(), "00:", device_id);

    // Attach
    hueLights.push_back(device);
    DEBUG_MSG_HUE("Device '%s' added as #%d\n", device_name, device_id);
    return device_id;
}

void HueBridge::setHueLights(unsigned char id, bool state, unsigned char bri, short ct, unsigned int hue, unsigned char sat, char mode)
{
    Oled &oled = Oled::getInstance();
    HueBridge &hueBridge = HueBridge::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();
    MainSys &sys = MainSys::getInstance();

    // Serial.printf("In Leds::setHueLights...");
    // Serial.printf(" id is [%d]\n", id);
    // Serial.printf("   bri:   [%i]\n", (int)bri);
    // Serial.printf("   state: [%s]\n", state ? "true" : "false");
    // Serial.printf("   ct:    [%d]\n", ct);
    // Serial.printf("   hue:   [%d]\n", hue);
    // Serial.printf("   sat:   [%i]\n", (int)sat);
    // Serial.printf("   mode:  [%c]\n", mode);
    // Serial.printf("   ctToHex(ct): [%u]\n", ctToHex(ct));
    // Serial.printf("   hueSaturationToColor(hue, sat): [%d]\n", hueSaturationToColor(hue, sat));

    // Clock has Ring and Base lights. Base is id==1;
    //   Ring is left, Base is Right
    Leds *led = (id == 0) ? &LEDsLeft : &LEDsRight;
    long colorValue = (mode == 'c') ? led->ctToHex(ct) : led->hueSaturationToColor(hue, sat);
    // Serial.printf("   ColorValue is [%d]\n", colorValue);
    String col = led->valueToColor(colorValue);
    if ((hue != 0) || (sat != 0))
        col = led->valueToColor(colorValue);
    int brightness = state ? (int)bri : 0;
    String sMode = "";
    // Serial.printf("   Color is [%s]\n", col);
    // Serial.printf("   Brightness is [%d]\n", brightness);
    //     leds.putColor(leds.valueToColor(colorValue));

#ifdef CLOCKS
    led->putColor(col);
    led->putBrightness(brightness);
    led->updateLights();
    sMode = (id==0)?"Ring ":"Base ";
#else
    LEDsLeft.putColor(col);
    LEDsLeft.putBrightness(brightness);
    LEDsLeft.updateLights();
    LEDsRight.putColor(col);
    LEDsRight.putBrightness(brightness);
    LEDsRight.updateLights();
#endif

    fileManager.archiveConfig();

    if (sys.toLog[sys.SMART_HOME])
    {
        String sMsg = sMode + "Color: " + col + ", Bright: " + String(brightness);
        fileManager.writeLog(LogCodes::SMARTHOME, sMsg);
    }

    // leds.putBrightness(state ? (int)bri : 0);
    // leds.saveColorBri();
    // Serial.printf("  Color is:[%s]\n", leds.getColor());

    // Serial.println("   about to Leds::updateLights...");
}

// void HueBridge::saveLights()
// {
//     HueBridge &hueBridge = HueBridge::getInstance();
//     FileMgr &fileManager = FileMgr::getInstance();

//     JsonDocument doc;
//     for (int i = 0; i < hueBridge.hueLights.size(); i++)
//     {
//         JsonObject light = doc[String(i)].to<JsonObject>();
//         light["name"] = hueBridge.hueLights[i].name;
//         light["state"] = hueBridge.hueLights[i].state;
//         light["bri"] = hueBridge.hueLights[i].bri;
//         light["ct"] = hueBridge.hueLights[i].ct;
//         light["hue"] = hueBridge.hueLights[i].hue;
//         light["sat"] = hueBridge.hueLights[i].sat;
//         light["mode"] = (unsigned int) hueBridge.hueLights[i].mode;
//     }

//     String output;
//     serializeJson(doc, output);
//     fileManager.fwrite(fileManager.hueLightsPath, output.c_str());
//     Serial.printf("Saving hueLights: [%s]\n", output.c_str());
// }
// void HueBridge::loadLights()
// {
//     HueBridge &hueBridge = HueBridge::getInstance();
//     FileMgr &fileManager = FileMgr::getInstance();

//     // Get the hueLight data from file storage.
//     String hueLights = fileManager.fread(fileManager.hueLightsPath);
//     Serial.printf("Loading hueLights [%s]\n", hueLights.c_str());
//     JsonDocument lights;
//     DeserializationError error = deserializeJson(lights, hueLights);

//     if (error)
//     {
//         Serial.print(F("deserializeJson() failed: "));
//         Serial.println(error.f_str());
//         return;
//     }

//     // Put light data into hueLights array
//     for (int i = 0; i < hueBridge.hueLights.size(); i++)
//     {
//         JsonObject light = lights[i].to<JsonObject>();
//         // hueBridge.hueLights[i].name = light["name"].as<char *>();
//         // hueBridge.hueLights[i].state = light["state"];
//         // hueBridge.hueLights[i].bri = light["bri"];
//         // hueBridge.hueLights[i].ct = light["ct"];
//         // hueBridge.hueLights[i].hue = light["hue"];
//         // hueBridge.hueLights[i].sat = light["sat"];
//         // hueBridge.hueLights[i].mode = light["mode"];
//     }
// }

String HueBridge::deviceJson(unsigned char id)
{
    if (id >= hueLights.size())
        return "{}";

    device_t device = hueLights[id];
    char buffer[strlen_P(HUE_DEVICE_JSON_TEMPLATE) + 76];
    snprintf_P(
        buffer, sizeof(buffer),
        HUE_DEVICE_JSON_TEMPLATE,
        device.name,
        device.uniqueid,
        id,
        65 + id,
        device.state ? "true" : "false",
        device.bri,
        device.hue,
        device.sat,
        device.ct,
        device.mode == 'h' ? "hs" : device.mode == 'c' ? "ct"
                                                       : "xy");
    return String(buffer);
}

void HueBridge::handle()
{
    upnp->handle();
}