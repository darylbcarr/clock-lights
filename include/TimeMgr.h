#ifndef TIMEMGR_H
#define TIMEMGR_H

#include "main.h"
#include "esp_sntp.h"

// These are the defaults to use if we cannot determine timezone
#define DEFAULT_TIMEZONE_IANA "America/Chicago"
#define DEFAULT_TIMEZONE_POSIX "CST6CDT,M3.2.0,M11.1.0"
#define DEFAULT_NTPPOOL "us.pool.ntp.org"

// These are used in the process to determine timezone from the Internet IP address
// You can get free key/token from the sites
#define IPAPI_KEY "9ad385b17fbd6f"    // https://ipinfo.io/
#define TIMEZONEDB_KEY "XTLRQKQFIWQ5" // https://timezonedb.com/

class TimeMgr
{
private:
    TimeMgr() {};
    TimeMgr(const TimeMgr &) = delete;
    TimeMgr &operator=(const TimeMgr &) = delete;

    String ipapi_key = IPAPI_KEY;
    String timezonedb_key = TIMEZONEDB_KEY;
    String publicIP = "";

    // void getDateTime(String ntpPool, String timezone);
    void setTimezone(String timezone);
    String findTimeZone();
    String generatePosixTzString(
        const String &standardAbbrev,
        const String &dstAbbrev,
        long utcOffsetStandard,
        long dstOffset,
        time_t dstStart,
        time_t dstEnd,
        int dstStartHour,
        int dstEndHour);

public:
    static TimeMgr &getInstance()
    {
        static TimeMgr instance; // Static instance created once
        return instance;
    };

    void begin();

    void setupDateTime() { syncWithNTP(ntpPool, timeZonePOSIX, 3); }
    bool syncWithNTP(String ntpPool, String timezone, uint8_t maxRetries = 3);

    String getPublicIP() { return publicIP; }
    String getTimeZoneIANA() { return timeZoneIANA; }
    String getTimeZonePOSIX() { return timeZonePOSIX; }
    String getNtpPool() { return ntpPool; }
    void setTimeZonePOSIX(String val) { timeZonePOSIX = val; }
    void setNtpPool(String val) { ntpPool = val; }

    time_t getTimeStamp();
    String timeStampToString(time_t stamp);
    String getTime(const char *format);
    int getSecond();
    int getMinute();
    int getHour();
    int getYear();
    String formatTime(int hr, int min);

    String timeZoneIANA = DEFAULT_TIMEZONE_IANA;   // IANA timezone
    String timeZonePOSIX = DEFAULT_TIMEZONE_POSIX; // POSIX timezone
    String ntpPool = DEFAULT_NTPPOOL;              // NTP pool

    // const char *timeZonePath = "/timezone.txt";
    // const char *ntpPoolPath = "/ntppool.txt";
};
#endif // TIMEMGR_H