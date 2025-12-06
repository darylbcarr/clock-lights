#include "main.h"

/*  TODO
Change table colors for readability in dark mode

Remove scheduling from Lighting Tab in web - Smart device replaces
Remove Timezone configuration in web - now determined
Remove Steps/Hour tab (no cycles)
Remove Clear WiFi from Sys Info
Create (enhance) web page 'Configuration' to include:
  Change motor pin sequence
  Change Steps/hour
  Change Discovery name
  Change Network DNS name
  Change IANA timezone
  Change POSIX timezone
  Clear WiFi credentials
  Move LED counts from LEDs tab (remove tab)
Add #defines for debugging on all classes
*/

Leds LEDsLeft(LED_PIN_L, 'L', TIMER_GROUP_0, TIMER_0);
Leds LEDsRight(LED_PIN_R, 'R', TIMER_GROUP_0, TIMER_1);

void setup()
{
#pragma region Link to classes
  MainSys &sys = MainSys::getInstance();
  Menu &menu = Menu::getInstance(BUTTON1, BUTTON2);
  Web &web = Web::getInstance();
  FileMgr &fileManager = FileMgr::getInstance();
  HueBridge &hueBridge = HueBridge::getInstance();
  Oled &oled = Oled::getInstance(); // Get the singleton instance
  TimeMgr &timeMgr = TimeMgr::getInstance();
#ifdef CLOCKS
  ClockMgr &clock = ClockMgr::getInstance();
#endif
#pragma endregion

  Serial.begin(115200);
  delay(500);

#pragma region Setup LED hardware
  // Serial.println("Starting setup...");

  // Initialize hardware here, after Serial is ready
  if (!LEDsLeft.begin())
  {
    Serial.println("Failed to initialize ledStrip1!");
    while (1)
      ; // Halt on failure
  }

  if (!LEDsRight.begin())
  {
    Serial.println("Failed to initialize ledStrip2!");
    while (1)
      ; // Halt on failure
  }

  // Serial.println("All components initialized successfully");
#pragma endregion

#pragma region Get values from permanent storage
  fileManager.begin();
  fileManager.recoverConfig();

  LEDsLeft.updateLights();
  LEDsRight.updateLights();

#ifdef CLOCKS
  clock.clockTime = fileManager.fread(fileManager.clockTimePath, "0");
  Serial.printf("Startup, clockTime: [%s]\n", clock.clockTime);
#endif

  // SPIFFS.remove(fileManager.logFilePath);
  // fileManager.listDir("/");
  // String logs = fileManager.getLogs();
  // Serial.printf("%s\n", logs.c_str());
  // sys.checkTruncateLogs();

#pragma endregion

#pragma region Setup the OLED display, Menu
  oled.begin();
  menu.begin();
#pragma endregion

#pragma region Setup Web services
  Serial.printf("Starting WiFi setup...\n");
  if (web.setupWiFi(sys.ssid, sys.pass)) // if the WiFi is available - Setup web server and pages
  {
    timeMgr.begin();
    sys.isSTAMode = true; // Flag that we are in WiFi station mode

    web.startSTAWebServer();

    // Add hue discoverable names
    hueBridge.addDevice(sys.discoveryName.c_str());
#ifdef CLOCKS
    String devEffect = sys.discoveryName + " Base";
    hueBridge.addDevice(devEffect.c_str());
#endif
    hueBridge.onSetState([&](unsigned char id, bool state, unsigned char bri, short ct, unsigned int hue, unsigned char sat, char mode)
                         { hueBridge.setHueLights(id, state, bri, ct, hue, sat, mode); });
    hueBridge.start();
    web.initWebSocket();
  }
  else // Setup the AP mode to get WiFi credentials
  {
    fileManager.writeLog(LogCodes::FAILWIFI, "SSID:" + sys.ssid);
    web.startAPWebServer();

    // Set the timeout tics for the main AP loop. Minutes * seconds * 250ms delay (in main loop)
    sys.apTimeoutMin = sys.apTimeoutMin * 60 * 4; // default 5 minutes.
  };
#pragma endregion
#pragma region Finish setup if we have successfully connected to WiFi
  if (sys.isSTAMode) // Finish setup if we have successfully connected to WiFi
  {
#ifdef CLOCKS
    clock.begin();
#endif
    // Update the Status menu to include the ip address.
    menu.currentList->display();

    fileManager.writeLog(LogCodes::STARTUP, "&nbsp;");
  }
#pragma endregion
}

void loop()
{
  MainSys &sys = MainSys::getInstance();
  HueBridge &hueBridge = HueBridge::getInstance();
  Oled &oled = Oled::getInstance();
  Menu &menu = Menu::getInstance(BUTTON1, BUTTON2);
#ifdef CLOCKS
  ClockMgr &clock = ClockMgr::getInstance();
#endif

  if (sys.isSTAMode) // No loop processed unless we successfully connect to WiFi
  {
#ifdef CLOCKS
    clock.timeTick();
#endif
    hueBridge.handle();
    LEDsLeft._effects->checkEffects();
    LEDsRight._effects->checkEffects();
    oled.checkDisplay();
    menu.check();
  }
  else
  {
    // AP mode will timeout after sys.apTimeout 250 milliseconds (typically 5 minutes)
    delay(250);
    sys.apTimeoutMin--;
    if (sys.apTimeoutMin < 0)
    {
      ESP.restart();
    }
  }
}