#include "main.h"

FileMgr::FileMgr() {}

void FileMgr::begin()
{
    if (!LittleFS.begin(true))
    {
        Serial.println("An error has occurred while mounting LittleFS");
    }
    logs.logPath = logFilePath;
    Serial.println("LittleFS mounted successfully");
}

bool FileMgr::fexists(const char *path)
{
    return LittleFS.exists(path);
}
void FileMgr::remove(const char *path)
{
    if (LittleFS.exists(path))
        LittleFS.remove(path);
}
String FileMgr::fread(const char *path)
{
    fs::File file = LittleFS.open(path);
    if (!file || file.isDirectory())
    {
        Serial.printf("Error reading file: %s\n", path);
        return "";
    }

    String fileContent;
    while (file.available())
    {
        String sTmp = file.readString();
        fileContent += sTmp;
    }

    return fileContent;
}
String FileMgr::fread(const char *path, String defValue)
{
    // Read File from LittleFS write defValue if empty
    String fileContent;

    fileContent = fread(path);
    if (fileContent == "")
    {
        fwrite(path, defValue.c_str());
        Serial.printf("Reading file: [%s]...but is empty. Writing default [%s]\n", path, defValue);
        return defValue;
    }

    return fileContent;
}
void FileMgr::fwrite(const char *path, const char *message)
{
    fs::File file = LittleFS.open(path, FILE_WRITE);
    if (!file)
    {
        Serial.printf("Error writing file: %s\n", path);
        return;
    }
    file.print(message);
    file.close();
}
void FileMgr::listDir(const char *sDir)
{
    fs::File root = LittleFS.open(sDir);
    fs::File file = root.openNextFile();
    while (file)
    {
        Serial.printf("FILE: %s - size: %d\n", file.name(), file.size());
        file = root.openNextFile();
    }
}
void FileMgr::writeLog(LogCodes code, String sContent)
{
    FileMgr &fileManager = FileMgr::getInstance();
    TimeMgr &time = TimeMgr::getInstance();
    Web &web = Web::getInstance();

    // String sDate = time.getTime("%D %T");
    // String sLogEntry = sDate + "|" + logs.logCodeNames[code] + "|" + sContent;

    logs.addLogEntry(time.getTimeStamp(), code, sContent);

    // String sLogs = fread(fileManager.logFilePath);
    // String sNewLogs = sLogEntry + "~" + sLogs;
    // fwrite(fileManager.logFilePath, sNewLogs.c_str());
    JsonDocument doc;
    doc["type"] = "refresh_logs";
    doc["logfiles"] = fileManager.formatLogs();
    String output;
    serializeJson(doc, output);
    web.ws.textAll(output);
    // web.ws.textAll("localTime##" + time.getTime("%r"));
}
String FileMgr::format12hr(String sTime)
{
    if (sTime == "00:00")
        return "12:00 AM";
    int hr = sTime.substring(0, 2).toInt();
    String min = sTime.substring(2);
    String meridiem = " AM";
    if (hr > 11)
        meridiem = " PM";
    hr = hr % 12;
    if (hr == 0)
        hr = 12;
    return String(hr) + min + meridiem;
}
// JsonDocument FileMgr::getLogs()
// {
//     FileMgr &fileManager = FileMgr::getInstance();
//     String logs = fileManager.fread(fileManager.logFilePath);
//     return logs;
// }
String FileMgr::formatLogs()
{
    return logs.formatLogs();
    // String logs = getLogs();
    // // Serial.printf("logs: [%s]\n", logs.c_str());

    // String sRet = "";
    // sRet += "<table id='logsTable'><tr><th>Date</th><th>Code</th><th>Value</th></tr>";
    // String sLine = "";

    // int lineIdx = logs.indexOf("~");
    // sLine = logs.substring(0, lineIdx);
    // do
    // {
    //     int valIdx = sLine.indexOf("|");
    //     String sVal1 = sLine.substring(0, valIdx);

    //     sLine = sLine.substring(valIdx + 1);
    //     valIdx = sLine.indexOf("|");
    //     String sVal2 = sLine.substring(0, valIdx);

    //     sLine = sLine.substring(valIdx + 1);
    //     valIdx = sLine.indexOf("|");
    //     String sVal3 = sLine.substring(0, valIdx);

    //     sRet += "<tr><td>" + sVal1 + "</td><td>" + sVal2 + "</td><td>" + sVal3 + "</td></tr>";

    //     logs = logs.substring(lineIdx + 1);
    //     lineIdx = logs.indexOf("~");
    //     sLine = logs.substring(0, lineIdx);
    // } while (sLine != "");

    // sRet += "</table>";

    // return sRet;
}
// int FileMgr::countLogs()
// {
//     String logString = FileMgr::getLogs();
//     const char *logs = logString.c_str();
//     if (logs == nullptr)
//         return 0;

//     int iCount = 0;
//     const char *ptr = logs;

//     while (*ptr != '\0')
//     {
//         if (*ptr == '~')
//         {
//             iCount++;
//         }
//         ptr++;
//     }

//     // Add 1 if the string doesn't end with '~' but has content
//     if (ptr > logs && *(ptr - 1) != '~')
//     {
//         iCount++;
//     }

//     return iCount;
// }
void FileMgr::truncateLogs(char *logs, int maxLines)
{
    if (logs == nullptr || maxLines <= 0)
    {
        if (logs)
            logs[0] = '\0';
        return;
    }

    char *current = logs;
    int lineCount = 0;
    char *truncateAt = logs;

    while (*current != '\0')
    {
        if (*current == '~')
        {
            lineCount++;
            if (lineCount == maxLines)
            {
                truncateAt = current + 1;
            }
            else if (lineCount > maxLines)
            {
                break;
            }
        }
        current++;
    }

    // Truncate the string
    if (lineCount >= maxLines)
    {
        *truncateAt = '\0';
    }
}
String FileMgr::getSysInfo()
{
#ifdef CLOCKS
    ClockMgr &clock = ClockMgr::getInstance();
#endif
    TimeMgr &time = TimeMgr::getInstance();
    MainSys &sys = MainSys::getInstance();
    // Leds &leds = Leds::getInstance();
    Web &web = Web::getInstance();
    char sClockTime[10] = "";
    sprintf(sClockTime, "%02d:%02d", time.getHour(), time.getMinute());

    char sVersion[15];
    sprintf(sVersion, "%02d.%02d", sys.ver_major, sys.ver_minor);
    int bri_L = ceil((LEDsLeft.getBrightness() / 254.0) * 100.0);
    int bri_R = ceil((LEDsRight.getBrightness() / 254.0) * 100.0);
    String sLighting_L = "Color: " + LEDsLeft.getColor() + ", Bri: " + String(bri_L) + "%";
    String sLighting_R = "Color: " + LEDsRight.getColor() + ", Bri: " + String(bri_R) + "%";

    String sRet = "";
    sRet += "Version|" + String(sVersion) + "~";
#ifdef CLOCKS
    // sRet += "sensorOn|" + String(clock.sensorOn ? "True" : "False") + "~";
    // sRet += "sensorRead|" + String(clock.readSensor()) + "~";
    sRet += "Clock time|" + String(sClockTime) + "~";
#endif

    sRet += "Local time|" + time.getTime("%r") + "~";
    sRet += "WiFi ssid|" + sys.ssid + "~";
    sRet += "Local IP|" + web.getLocalIPAddress() + "~";
    sRet += "Internet IP|" + time.getPublicIP() + "~";
    sRet += "IANA Timezone|" + time.getTimeZoneIANA() + "~";
    sRet += "POSIX Timezone|" + time.getTimeZonePOSIX() + "~";
    sRet += "Discovery Name|" + sys.discoveryName + "~";
    sRet += "Network Name|" + sys.networkName + ".local" + "~";
    sRet += "Lighting Left|" + sLighting_L + "~";
    sRet += "Lighting Right|" + sLighting_R + "~";
    sRet += "LED Count|Left:" + String(LEDsLeft.getLEDCount()) + " Right:" + String(LEDsRight.getLEDCount()) + "~";
    sRet += "Light strip pins|Left:[" + String(LED_PIN_L) + "] Right:[" + String(LED_PIN_R) + "]~";
    sRet += "Display pins|SDA:[" + String(OLED_SDA) + "] SCL:[" + String(OLED_SCL) + "]~";
    sRet += "Button pins|A:[" + String(BUTTON1) + "] B:[" + String(BUTTON2) + "]~";
#ifdef CLOCKS
    sRet += "Stepper motor pins|" + clock.formatMotorPins() + "~";
    sRet += "Motor steps/hour|" + String(clock.stepsHour) + "~";
    sRet += "Motor steps/minute|" + String(clock.stepsMinute) + "~";
    sRet += "Steps added/5 minutes|" + String(clock.addStepsFive) + "~";
    sRet += "Steps added/hour|" + String(clock.addStepsHour) + "~";
    sRet += "Sensor baseline|" + String(clock.sensorBaseline) + "~";
    sRet += "Sensor hit minute|" + String(clock.sensorHitTime) + "~";
    sRet += "Sensor config steps|" + String(clock.sensorFinishSteps) + "~";
    sRet += "Current rotate mode|" + String(clock.modeNames[clock.rotateState]) + "~";
    // sRet += "Config cycle count" + String(clock.stepTestCycles) + "~";
#endif
    sRet += "Chip model|" + String(ESP.getChipModel()) + "~";
    sRet += "Chip revision|" + String(ESP.getChipRevision()) + "~";
    sRet += "Chip cores|" + String(ESP.getChipCores()) + "~";
    sRet += "CPU frequency|" + String(ESP.getCpuFreqMHz()) + " Mhz~";
    sRet += "Heap size|" + String(ESP.getHeapSize()) + "~";
    sRet += "Heap free|" + String(ESP.getFreeHeap()) + "~";
    sRet += "Min free heap|" + String(ESP.getMinFreeHeap()) + "~";
    sRet += "Max alloc heap|" + String(ESP.getMaxAllocHeap()) + "~";
    sRet += "SDK version|" + String(ESP.getSdkVersion()) + "~";
    sRet += "Flash chip size|" + String(ESP.getFlashChipSize()) + "~";
    sRet += "Sketch size|" + String(ESP.getSketchSize()) + "~";
    sRet += "Sketch free|" + String(ESP.getFreeSketchSpace()) + "~";
    return sRet;
}
String FileMgr::formatSysInfo()
{
    String sSysInfo = getSysInfo();
    String sRet = "";
    sRet += "<table id='sysInfoTable'><tr><th>Description</th><th>Value</th></tr>";
    int idx = 0;
    while (idx < sSysInfo.length())
    {
        int rowIdx = sSysInfo.indexOf("~", idx);
        if (rowIdx == -1)
            rowIdx = sSysInfo.length();
        String row = sSysInfo.substring(idx, rowIdx);
        idx = rowIdx + 1;

        int sepIdx = row.indexOf("|");
        if (sepIdx != -1)
        {
            String desc = row.substring(0, sepIdx);
            String value = row.substring(sepIdx + 1);
            sRet += "<tr><td>" + desc + "</td><td>" + value + "</td></tr>";
        }
    }
    sRet += "</table>";
    return sRet;
}
void FileMgr::saveSettings(JsonObject config)
{
    // Leds &leds = Leds::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();
    Web &web = Web::getInstance();
    MainSys &sys = MainSys::getInstance();

    // Serial.println("In saveSettings...");
    // Serial.println(config);

    int iLCount = config["ledLeftCount"].as<String>().toInt();
    int iRCount = config["ledRightCount"].as<String>().toInt();
    bool bNewCounts = false;
    if (iLCount != LEDsLeft.getLEDCount())
    {
        writeLog(LogCodes::LEDCOUNTL, String(LEDsLeft.getLEDCount()) + " -> " + String(iLCount));
        LEDsLeft.putLEDCount(iLCount);
        bNewCounts = true;
    }
    if (iRCount != LEDsRight.getLEDCount())
    {
        if (iRCount != LEDsRight.getLEDCount())
            writeLog(LogCodes::LEDCOUNTR, String(LEDsRight.getLEDCount()) + " -> " + String(iRCount));
        if (iRCount != LEDsRight.getLEDCount())
            LEDsRight.putLEDCount(iRCount);
        bNewCounts = true;
    }
    if (bNewCounts)
    {
        LEDsLeft.updateLights();
        LEDsRight.updateLights();
        // leds.saveLedCount();
        // leds.resizeLights(leds.getLeftCount(), leds.getRightCount());
    }

#ifdef CLOCKS
    int iSteps = config["motorSteps"].as<String>().toInt();
    String sNewPins = config["motorDir"].as<String>();
    String sCurPins = (clock.stepperPorts == clock.stepperPortsNormal) ? "Normal" : "Reverse";
    if (iSteps != clock.stepsHour)
    {
        bNewCounts = true;
        writeLog(LogCodes::STEPSHOUR, String(clock.stepsHour) + " -> " + String(iSteps));
        clock.stepsHour = iSteps;
    }
    if (sNewPins != sCurPins)
    {
        bNewCounts = true;
        writeLog(LogCodes::MOTORDIR, sCurPins + " -> " + sNewPins);
        // fileManager.fwrite(fileManager.motorPinsPath, sNewPins.c_str());
        clock.stepperPorts = (sNewPins == "Normal") ? clock.stepperPortsNormal : clock.stepperPortsReverse;
    }
#endif

    // Handle Time Zone here...

    if (bNewCounts)
    {
        // Serial.println("About to fileManager.archiveConfig...");
        fileManager.archiveConfig();

        // Update the web logs listing
        JsonDocument sendDoc;
        sendDoc["type"] = "refresh_logs";
        sendDoc["logs"] = fileManager.formatLogs();
        String output;
        serializeJson(sendDoc, output);
        web.ws.textAll(output);

        // update the system information page
        String sysInfo = fileManager.formatSysInfo();
        sendDoc["type"] = "show_info";
        sendDoc["info"] = sysInfo;
        serializeJson(sendDoc, output);
        web.ws.textAll(output);
    }
}
void FileMgr::recoverConfig()
{
    // Serial.printf("Method called: %s\n", __FUNCTION__);

    MainSys &sys = MainSys::getInstance();
    Menu &menu = Menu::getInstance(BUTTON1, BUTTON2);
    Web &web = Web::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();
    HueBridge &hueBridge = HueBridge::getInstance();
    Oled &oled = Oled::getInstance(); // Get the singleton instance
    TimeMgr &timeMgr = TimeMgr::getInstance();

    String cf = fileManager.fread(fileManager.configurationPath);
    // Serial.printf("Recover Config:\n[%s]\n", cf.c_str());

    JsonDocument config;
    deserializeJson(config, cf.c_str());

    // Main
    sys.ssid = config["main"]["system"]["ssid"].as<String>();
    sys.pass = config["main"]["system"]["pass"].as<String>();
    sys.discoveryName = config["main"]["system"]["discoveryName"].as<String>();
    sys.networkName = config["main"]["system"]["networkName"].as<String>();

    sys.toLog[sys.SENSOR_HIT] = config["main"]["logs"]["sensorhit"].as<bool>();
    sys.toLog[sys.SYNC_TIME] = config["main"]["logs"]["synctime"].as<bool>();
    sys.toLog[sys.CLOCK_SYNC] = config["main"]["logs"]["clocksync"].as<bool>();
    sys.toLog[sys.LED_CHANGE] = config["main"]["logs"]["ledchange"].as<bool>();
    sys.toLog[sys.SMART_HOME] = config["main"]["logs"]["smarthome"].as<bool>();
    // Serial.printf("  pass:[%s], ssid:[%s], network:[%s], discovery:[%s]\n", sys.pass, sys.ssid, sys.networkName, sys.discoveryName);

#ifdef CLOCKS
    ClockMgr &clock = ClockMgr::getInstance();
    clock.stepsHour = config["clock"]["stepsHour"].as<int>();
    clock.sensorFinishSteps = config["clock"]["sensorFinishSteps"].as<int>();
    clock.sensorBaseline = config["clock"]["avgSensorReading"].as<int>();
    clock.sensorHitTime = config["clock"]["sensorHitTime"].as<int>();
    clock.stepperPorts = (config["clock"]["motorDir"].as<String>() = "Normal") ? clock.stepperPortsNormal : clock.stepperPortsReverse;
#endif

    // Time
    timeMgr.timeZonePOSIX = config["time"]["timeZonePosix"].as<String>();
    timeMgr.timeZoneIANA = config["time"]["timeZoneIANA"].as<String>();
    timeMgr.ntpPool = config["time"]["ntpPool"].as<String>();

    // LEDs
    LEDsLeft.putLEDCount(config["leds"]["left"]["count"].as<int>());
    LEDsRight.putLEDCount(config["leds"]["right"]["count"].as<int>());
    LEDsLeft.putColor(config["leds"]["left"]["color"].as<String>());
    LEDsRight.putColor(config["leds"]["right"]["color"].as<String>());
    LEDsLeft.putBrightness(config["leds"]["left"]["brightness"].as<int>());
    LEDsRight.putBrightness(config["leds"]["right"]["brightness"].as<int>());
    // Serial.printf("  Left:  count:[%d], color:[%s], bright:[%d]\n", LEDsLeft.getLEDCount(), LEDsLeft.getColor(), LEDsLeft.getBrightness());
    // Serial.printf("  Right: count:[%d], color:[%s], bright:[%d]\n", LEDsRight.getLEDCount(), LEDsRight.getColor(), LEDsRight.getBrightness());

    // Effects
    LEDsLeft._effects->rollingSpeed = config["effects"]["left"]["rolling"]["speed"].as<int>();
    LEDsRight._effects->rollingSpeed = config["effects"]["right"]["rolling"]["speed"].as<int>();

    LEDsLeft._effects->twinkleDensity = config["effects"]["left"]["twinkle"]["density"].as<int>();
    LEDsRight._effects->twinkleDensity = config["effects"]["right"]["twinkle"]["density"].as<int>();
    LEDsLeft._effects->twinkleSpeed = config["effects"]["left"]["twinkle"]["speed"].as<int>();
    LEDsRight._effects->twinkleSpeed = config["effects"]["right"]["twinkle"]["speed"].as<int>();

    LEDsLeft._effects->cometLength = config["effects"]["left"]["comet"]["length"].as<int>();
    LEDsRight._effects->cometLength = config["effects"]["right"]["comet"]["length"].as<int>();
    LEDsLeft._effects->cometTail = config["effects"]["left"]["comet"]["tail"].as<int>();
    LEDsRight._effects->cometTail = config["effects"]["right"]["comet"]["tail"].as<int>();
    LEDsLeft._effects->cometColor = config["effects"]["left"]["comet"]["color"].as<int>();
    LEDsRight._effects->cometColor = config["effects"]["right"]["comet"]["color"].as<int>();
    LEDsLeft._effects->cometSpeed = config["effects"]["left"]["comet"]["speed"].as<int>();
    LEDsRight._effects->cometSpeed = config["effects"]["right"]["comet"]["speed"].as<int>();
}
void FileMgr::archiveConfig()
{
    FileMgr &file = FileMgr::getInstance();
    TimeMgr &timeMgr = TimeMgr::getInstance();
    MainSys &sys = MainSys::getInstance();

    JsonDocument doc;

    JsonObject main = doc["main"].to<JsonObject>();
    JsonObject system = main["system"].to<JsonObject>();
    JsonObject logs = main["logs"].to<JsonObject>();
    system["ssid"] = sys.ssid;
    system["pass"] = sys.pass;
    system["discoveryName"] = sys.discoveryName;
    system["networkName"] = sys.networkName;
    logs["sensorhit"] = sys.toLog[sys.SENSOR_HIT];
    logs["synctime"] = sys.toLog[sys.SYNC_TIME];
    logs["clocksync"] = sys.toLog[sys.CLOCK_SYNC];
    logs["ledchange"] = sys.toLog[sys.LED_CHANGE];
    logs["smarthome"] = sys.toLog[sys.SMART_HOME];

#ifdef CLOCKS
    // clock
    ClockMgr &clockMgr = ClockMgr::getInstance();
    JsonObject clock = doc["clock"].to<JsonObject>();
    clock["stepsHour"] = clockMgr.stepsHour;
    clock["sensorFinishSteps"] = clockMgr.sensorFinishSteps;
    clock["avgSensorReading"] = clockMgr.sensorBaseline;
    clock["sensorHitTime"] = clockMgr.sensorHitTime;
    clock["motorDir"] = (clockMgr.stepperPorts == clockMgr.stepperPortsNormal) ? "Normal" : "Reverse";
#endif

    // Time
    JsonObject time = doc["time"].to<JsonObject>();
    time["timeZoneIANA"] = timeMgr.timeZoneIANA;
    time["timeZonePOSIX"] = timeMgr.timeZonePOSIX;
    time["ntpPool"] = timeMgr.ntpPool;

    // LEDs
    JsonObject leds = doc["leds"].to<JsonObject>();
    JsonObject ledsLeft = leds["left"].to<JsonObject>();
    JsonObject ledsRight = leds["right"].to<JsonObject>();
    ledsLeft["count"] = LEDsLeft.getLEDCount();
    ledsLeft["brightness"] = LEDsLeft.getBrightness();
    ledsLeft["color"] = LEDsLeft.getColor();
    ledsRight["count"] = LEDsRight.getLEDCount();
    ledsRight["brightness"] = LEDsRight.getBrightness();
    ledsRight["color"] = LEDsRight.getColor();

    // Effects
    JsonObject effects = doc["effects"].to<JsonObject>();
    JsonObject effsL = effects["left"].to<JsonObject>();
    JsonObject effsR = effects["right"].to<JsonObject>();
    JsonObject rollingL = effsL["rolling"].to<JsonObject>();
    JsonObject twinkleL = effsL["twinkle"].to<JsonObject>();
    JsonObject cometL = effsR["comet"].to<JsonObject>();
    JsonObject rollingR = effsR["rolling"].to<JsonObject>();
    JsonObject twinkleR = effsR["twinkle"].to<JsonObject>();
    JsonObject cometR = effsR["comet"].to<JsonObject>();

    rollingL["speed"] = LEDsLeft._effects->rollingSpeed;
    rollingR["speed"] = LEDsLeft._effects->rollingSpeed;

    twinkleL["density"] = LEDsLeft._effects->twinkleDensity;
    twinkleL["speed"] = LEDsLeft._effects->twinkleSpeed;
    twinkleR["density"] = LEDsRight._effects->twinkleDensity;
    twinkleR["speed"] = LEDsRight._effects->twinkleSpeed;

    cometL["length"] = LEDsLeft._effects->cometLength;
    cometL["tail"] = LEDsLeft._effects->cometTail;
    cometL["color"] = LEDsLeft._effects->cometColor;
    cometL["speed"] = LEDsLeft._effects->cometSpeed;
    cometR["length"] = LEDsRight._effects->cometLength;
    cometR["tail"] = LEDsRight._effects->cometTail;
    cometR["color"] = LEDsRight._effects->cometColor;
    cometR["speed"] = LEDsRight._effects->cometSpeed;

    String output;
    serializeJson(doc, output);
    // Serial.printf("Archive Config:\n[%s]\n", output.c_str());
    file.fwrite(configurationPath, output.c_str());
}
