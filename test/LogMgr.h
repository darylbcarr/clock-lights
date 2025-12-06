
#ifndef LOGMGR_H
#define LOGMGR_H

// #include "LogCodes.h"
// #include "LogMgr.h"
#include "main.h"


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
    String logCodeNames[19] = {"STARTUP",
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
                               "SMARTHOME",
                               "NONE"};

    const char *logPath;

    void addLogEntry(time_t, LogCodes, String);
    void loadLogData(LogData&);
    void saveLogData(LogData&);
    String timeStampToString(time_t);
    String formatLogs();

};

#endif // LOGMGR_H