#ifndef FILEMGR_H
#define FILEMGR_H

#include "main.h"

#define MAX_ENTRIES 300

enum LogCodes
{
    STARTUP,
    FAILWIFI,
    SENSORAVG,
    SENSORHIT,
    CLOCKSYNC,
    CLOCKSET,
    CLOCKFIX,
    TIMEERR,
    SYNCTIME,
    LEDCOUNTL,
    LEDCOUNTR,
    STEPSHOUR,
    MOTORDIR,
    WIFI_DEL,
    REBOOT,
    LOGTRUNC,
    LEDCHANGE,
    WIFILOST,
    SMARTHOME
};
struct LogEntry
{
    time_t timestamp;
    LogCodes code;
    String val1;
};

class LogMgr
{
private:
    struct LogData
    {
        std::vector<LogEntry> entries;
    };

public:
    String logCodeNames[20] = {"STARTUP",
                               "FAILWIFI",
                               "SENSORAVG",
                               "SENSORHIT",
                               "CLOCKSYNC",
                               "CLOCKSET",
                               "CLOCKFIX",
                               "TIMEERR",
                               "SYNCTIME",
                               "LEDCOUNTL",
                               "LEDCOUNTR",
                               "STEPSHOUR",
                               "MOTORDIR",
                               "WIFI_DEL",
                               "REBOOT",
                               "LOGTRUNC",
                               "LEDCHANGE",
                               "WIFILOST",
                               "SMARTHOME",
                               "NONE"};

    const char *logPath;

    // void addLogEntry(time_t, LogCodes, String);
    // void loadLogData(LogData &);
    // void saveLogData(LogData &);
    // String timeStampToString(time_t);
    // String formatLogs();

    void addLogEntry(time_t timestamp, LogCodes code, String val1)
    {
        LogData data;

        loadLogData(data);

        LogEntry newEntry = {timestamp, code, val1};
        data.entries.push_back(newEntry);

        while (data.entries.size() > MAX_ENTRIES)
        {
            data.entries.erase(data.entries.begin());
        }

        saveLogData(data);

        // Verify what was saved
        LogData verifyData;
        loadLogData(verifyData);
    }

    void loadLogData(LogData &data)
    {
        data.entries.clear();

        if (!LittleFS.exists(logPath))
        {
            Serial.println("No log file exists");
            return;
        }

        File file = LittleFS.open(logPath, "r");
        if (!file)
        {
            Serial.println("Failed to open log file");
            return;
        }

        String fileContent = file.readString();
        file.close();

        // Parse JSON
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, fileContent);

        if (error)
        {
            Serial.printf("JSON error: %s\n", error.c_str());
            return;
        }

        JsonArray entries = doc.as<JsonArray>();

        for (JsonObject entry : entries)
        {
            LogEntry e;
            e.timestamp = entry["ts"];
            e.code = entry["code"];
            e.val1 = entry["value"].as<String>();
            data.entries.push_back(e);
        }
    }
    void saveLogData(LogData &data)
    {
        File file = LittleFS.open(logPath, "w");
        if (!file)
            return;

        JsonDocument doc;
        JsonArray entries = doc.to<JsonArray>();

        for (const auto &entry : data.entries)
        {
            JsonObject obj = entries.add<JsonObject>();

            obj["ts"] = entry.timestamp;
            obj["code"] = entry.code;
            obj["value"] = entry.val1;
        }

        String jsonString;
        serializeJson(doc, jsonString);
        file.print(jsonString);
        // serializeJson(doc, file);
        file.close();
    }
    String timeStampToString(time_t stamp)
    {
        struct tm *dt;
        dt = localtime(&stamp);
        char text[64];
        size_t txtSize = strftime(text, sizeof(text), "%b %d %Y %H:%M:%S", dt);
        return String(text);
    }
    String formatLogs()
    {
        LogData data;
        loadLogData(data);

        String sRet = "";
        sRet += "<table id='logsTable'><tr><th>Date</th><th>Code</th><th>Value</th></tr>";
        String sLine = "";

        for (auto it = data.entries.rbegin(); it != data.entries.rend(); ++it)
        // for (const auto &entry : data.entries)
        {
            const auto &entry = *it;

            sRet += "<tr><td>" + timeStampToString(entry.timestamp) + "</td><td>" + logCodeNames[entry.code] + "</td><td>" + entry.val1 + "</td></tr>";
        }

        sRet += "</table>";

        return sRet;
    }
};

class FileMgr
{
private:
    FileMgr();
    FileMgr(const FileMgr &) = delete;
    FileMgr &operator=(const FileMgr &) = delete;

public:
    static FileMgr &getInstance()
    {
        static FileMgr instance;
        return instance;
    }

    void begin();
    bool fexists(const char *path);
    void remove(const char *path);
    String fread(const char *path);
    String fread(const char *path, String defValue);
    void fwrite(const char *path, const char *message);
    void listDir(const char *sDir);
    void writeLog(LogCodes, String);
    void saveSettings(JsonObject vals);
    // JsonDocument getLogs();
    String formatLogs();
    // int countLogs();
    void truncateLogs(char *, int);
    String getSysInfo();
    String formatSysInfo();
    String format12hr(String sTime);
    // void saveLedConfiguration(Leds, Leds);
    void archiveConfig();
    void recoverConfig();

    const char *logFilePath = "/logfile.txt";
    const char *configurationPath = "/config";
    const char *clockTimePath = "/clocktm.txt";

    LogMgr logs;

#pragma endregion
};

#endif // FILEMGR_H