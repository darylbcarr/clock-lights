#include "TimeMgr.h"
#include "SimpleJson.h"

#include <HTTPClient.h>

bool timeSynced = false;
// Callback function to be called when time sync completes
void timeSyncCallback(struct timeval *tv)
{
    Serial.println("success!\n.");
    timeSynced = true;
}

void TimeMgr::begin()
{
    FileMgr &fileManager = FileMgr::getInstance();

    String tz = findTimeZone();

    timeZonePOSIX = (tz == "") ? DEFAULT_TIMEZONE_POSIX : tz;
    ntpPool = (ntpPool == "") ? DEFAULT_NTPPOOL : ntpPool;

    fileManager.archiveConfig();

    // Serial.printf("timeZone:[%s], ntpPool:[%s]\n", timeZonePOSIX.c_str(), ntpPool.c_str());

    // Setup the NTP time sync callback
    sntp_set_time_sync_notification_cb(timeSyncCallback);

    syncWithNTP(ntpPool, timeZonePOSIX, 3);
}

String TimeMgr::findTimeZone()
{
    String IANAtimeZone = "";
    SimpleJson json;
    String payload;
    int httpCode = -1;

    HTTPClient http;

    // Get our public IP
    http.begin("https://httpbin.org/ip");
    httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK)
    {
        payload = http.getString();
        json.parse(payload);
        if (json.hasProperty("origin"))
            publicIP = json["origin"].getString();
    }
    else
    {
        Serial.printf("Error getting public IP address. httpCode=[%d]\n", httpCode);
        return "";
    }

    // Usese ipinfo.io service to get the IANA time zone name
    // Get your own free token at ipinfo.io.
    String url = "https://ipinfo.io/" + publicIP + "?token=" + ipapi_key;

    http.begin(url);
    httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK)
    {
        payload = http.getString();
        json.parse(payload);
        if (json.hasProperty("timezone"))
        {
            IANAtimeZone = json["timezone"].getString();
        }
    }

    if (IANAtimeZone == "")
    {
        Serial.printf("Error finding time zone - getting IANA zone name.\n");
        return "";
    }

    // Use the IANA time zone name to get timezone information from timezonedb.
    // Get your own free API key from timezonedb.com.
    url = "https://api.timezonedb.com/v2.1/get-time-zone?key=" + timezonedb_key + "&format=json&by=zone&zone=" + IANAtimeZone;
    http.begin(url);
    httpCode = http.GET();
    String standardAbbrev = "";
    String dstAbbrev = "";
    int utcOffsetStandard = 0;
    int dstOffset = 0;
    time_t dstStart = 0;
    time_t dstEnd = 0;

    if (httpCode == HTTP_CODE_OK)
    {
        payload = http.getString();
        json.parse(payload);
        if (json.hasProperty("nextAbbreviation"))
            standardAbbrev = json["nextAbbreviation"].getString();
        if (json.hasProperty("abbreviation"))
            dstAbbrev = json["abbreviation"].getString();
        if (json.hasProperty("gmtOffset"))
            utcOffsetStandard = json["gmtOffset"].getInt();
        if (json.hasProperty("dst"))
            dstOffset = json["dst"].getString().toInt() * 3600;
        if (json.hasProperty("zoneStart"))
            dstStart = static_cast<time_t>(json["zoneStart"].getInt());
        if (json.hasProperty("zoneEnd"))
            dstEnd = static_cast<time_t>(json["zoneEnd"].getInt());
    }
    String tz = generatePosixTzString(standardAbbrev, dstAbbrev, utcOffsetStandard, dstOffset, dstStart, dstEnd, 2, 2);

    return tz;
}

bool TimeMgr::syncWithNTP(String ntpPool, String timezone, uint8_t maxRetries)
{
    MainSys &sys = MainSys::getInstance();
    FileMgr &fileMgr = FileMgr::getInstance();

    configTzTime(timezone.c_str(), ntpPool.c_str()); // Set TZ & NTP at once
    sntp_restart();

    // Wait for time to be set
    Serial.print("Waiting for NTP time synchronization...");
    while (!timeSynced)
    {
        delay(500);
        Serial.print(".");
    }

    struct tm timeInfo;
    for (int i = 0; i < maxRetries; i++)
    {
        if (getLocalTime(&timeInfo, 5000))
        {
            if (sys.toLog[sys.SYNC_TIME])
                FileMgr::getInstance().writeLog(LogCodes::SYNCTIME, getTime("%c"));
            return true; // Success
        }
        Serial.printf("NTP sync failed (attempt %d/%d)\n", i + 1, maxRetries);
        delay(1000); // Wait before retry
    }

    Serial.println("NTP sync failed after retries");
    FileMgr::getInstance().writeLog(LogCodes::TIMEERR, "NTP sync failed, reboot.");

    return false; // Failed after retries
}

void TimeMgr::setTimezone(String timezone)
{
    TimeMgr &time = TimeMgr::getInstance();

    setenv("TZ", time.timeZonePOSIX.c_str(), 1); //  Now adjust the TZ.  Clock settings are adjusted to show the new local time
    tzset();
}
time_t TimeMgr::getTimeStamp()
{
    struct tm timeinfo;
    getLocalTime(&timeinfo);
    return (uint32_t)mktime(&timeinfo);
}
String TimeMgr::timeStampToString(time_t stamp)
{
    struct tm *dt;
    dt = localtime(&stamp);
    char text[64];
    size_t txtSize = strftime(text,sizeof(text), "%c", dt);
    return String(text);
}
String TimeMgr::getTime(const char *format)
{
    // Get the the current time in the requested 'format'
    struct tm timeinfo;
    char text[64];
    const char *f = format;
    if (!f)
    {
        f = "%c"; // default to standard date time in locale format
    }
    getLocalTime(&timeinfo);
    size_t txtSize = strftime(text, sizeof(text), f, &timeinfo);
    if (txtSize == 0)
    {
        return "";
    }
    return String(text);
}
int TimeMgr::getSecond()
{
    return getTime("%S").toInt();
}
int TimeMgr::getMinute()
{
    return getTime("%M").toInt();
}
int TimeMgr::getHour()
{
    return getTime("%H").toInt();
}
int TimeMgr::getYear()
{
    return getTime("%Y").toInt();
}
String TimeMgr::formatTime(int hr, int min)
{
    char clockTime[20];
    sprintf(clockTime, "%02d:%02d", hr, min);
    return clockTime;
}

/**
 * @brief Generates POSIX TZ string with edge-case handling
 * @param standardAbbrev Standard time abbreviation (e.g., "CST")
 * @param dstAbbrev DST abbreviation (e.g., "CDT")
 * @param utcOffsetStandard Standard UTC offset in seconds (e.g., -21600 for CST/UTC-6)
 * @param dstOffset DST offset from standard in seconds (e.g., 3600 for +1 hour)
 * @param dstStart Unix timestamp when DST starts
 * @param dstEnd Unix timestamp when DST ends
 * @param dstStartHour Hour of day when DST starts (0-23)
 * @param dstEndHour Hour of day when DST ends (0-23)
 * @return String POSIX TZ string, or empty string on error
 */
String TimeMgr::generatePosixTzString(
    const String &standardAbbrev,
    const String &dstAbbrev,
    long utcOffsetStandard,
    long dstOffset,
    time_t dstStart,
    time_t dstEnd,
    int dstStartHour,
    int dstEndHour)
{
    // 1. Input validation
    if (standardAbbrev.length() < 3 || dstAbbrev.length() < 3)
    {
        return "";
    }
    if (abs(dstOffset) > 86400)
    { // More than 24 hours offset
        return "";
    }

    // 2. Calculate standard offset (hours west of UTC)
    int stdOffsetHr = abs(utcOffsetStandard) / 3600;
    if (utcOffsetStandard > 0)
        stdOffsetHr *= -1;

    // 3. Handle DST offset (convert to POSIX convention)
    int dstOffsetHr = dstOffset / 3600;
    String tzString = standardAbbrev + String(stdOffsetHr + dstOffsetHr);

    // 4. Only add DST rules if DST is used
    if (dstOffset != 0 && dstAbbrev.length() >= 3)
    {
        struct tm tmStart, tmEnd;
        localtime_r(&dstStart, &tmStart);
        localtime_r(&dstEnd, &tmEnd);

        // Calculate week of month (1-5)
        auto getWeekOfMonth = [](const tm &tm)
        {
            return (tm.tm_mday - 1) / 7 + 1;
        };

        // Southern hemisphere check (DST in opposite half of year)
        bool isSouthernHemisphere = (tmStart.tm_mon > tmEnd.tm_mon);

        // Build DST rules
        tzString += dstAbbrev;
        tzString += ",M" + String(tmStart.tm_mon + 1) + "." +
                    String(getWeekOfMonth(tmStart)) + "." +
                    String(tmStart.tm_wday) + "/" + String(dstStartHour);

        tzString += ",M" + String(tmEnd.tm_mon + 1) + "." +
                    String(getWeekOfMonth(tmEnd)) + "." +
                    String(tmEnd.tm_wday) + "/" + String(dstEndHour);

        // Handle non-1-hour DST (e.g., 30-minute DST)
        if (dstOffset != 3600)
        {
            tzString += "," + String(dstOffsetHr);
        }
    }

    return tzString;
}
