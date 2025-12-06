#ifndef MAIN_H
#define MAIN_H

#pragma region Includes
#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <AsyncWebSocket.h>
#include <AsyncTCP.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include <Adafruit_SSD1306.h>
// #include "SPIFFS.h"
#include "LittleFS.h"
#include <vector>
#include <FastLED.h>
#include <OneButton.h>

#include "ClockMgr.h"
#include "Effects.h"
#include "FileMgr.h"
#include "UPnP.h"
#include "HueBridge.h"
#include "Leds.h"
#include "Oled.h"
#include "Menu.h"
#include "SimpleJson.h"
#include "templates.h"
#include "TimeMgr.h"
#include "Web.h"
#pragma endregion

extern Leds LEDsLeft;
extern Leds LEDsRight;

class MainSys
{
private:
  MainSys() {};
  MainSys(const MainSys &) = delete;
  MainSys &operator=(const MainSys &) = delete;

public:
  static MainSys &getInstance()
  {
    static MainSys instance; // Static instance created once
    return instance;
  }

  int ver_major = 6;
  int ver_minor = 25;

  // File paths for permanent EEPROM values
  const char *ssidPath = "/ssid.txt";
  const char *passPath = "/pass.txt";
  const char *discoveryNamePath = "/dscyname.txt";
  const char *networkNamePath = "/netwname.txt";

  String defPass = "";
  String defSsid = "";
  String defDiscoveryName = "";
  String defNetworkName = "";

  String discoveryName = defDiscoveryName;
  String networkName = defNetworkName;
  String ssid = defSsid;
  String pass = defPass;
  int ledcountr;
  int ledcountl;
  bool isSTAMode = false; // True if in WiFi station mode
  int apTimeoutMin = 5;   // Timeout for AP mode in minutes
  int maxLogs = 200;

  // void checkTruncateLogs()
  // {
  //   FileMgr &fileManager = FileMgr::getInstance();

  //   int iCount = fileManager.countLogs();
  //   if (iCount > maxLogs)
  //   {
  //     String logsString = fileManager.getLogs();
  //     char buffer[logsString.length() + 1];
  //     strcpy(buffer, logsString.c_str());
  //     fileManager.truncateLogs(buffer, maxLogs);
  //     // String truncatedString = buffer;
  //     fileManager.fwrite(fileManager.logFilePath, buffer);

  //     char msg[50];
  //     sprintf(msg, "Truncating logs... %d->%d lines", iCount, maxLogs);
  //     fileManager.writeLog(LogCodes::LOGTRUNC, msg);
  //   }
  // }

  String token(String val, String sep, int pos)
  {
    int start = 0;
    int end = -1;
    int currentPos = 0;

    while (currentPos <= pos)
    {
      start = end + 1;
      end = val.indexOf(sep, start);

      // If no more separators, take the rest of the string
      if (end == -1)
      {
        end = val.length();
      }

      if (currentPos == pos)
      {
        return val.substring(start, end);
      }
      currentPos++;
    }

    // If pos is out of range, return empty string
    return "";
  }
  enum LogTrace
  {
    SENSOR_HIT,
    CLOCK_SYNC,
    SYNC_TIME,
    LED_CHANGE,
    SMART_HOME
  };
  String logTraceNames[5] = {
    "SENSOR_HIT",
    "CLOCK_SYNC",
    "SYNC_TIME",
    "LED_CHANGE",
    "SMART_HOME"
  };
  bool toLog[5];
};

#endif // MAIN_H