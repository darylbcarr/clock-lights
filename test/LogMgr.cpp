#include "LogMgr.h"

void LogMgr::addLogEntry(time_t timestamp, LogCodes code, String val1)
{
    LogData data;

    Serial.printf("\n\nIn addLogEntry...\n");
    loadLogData(data);
    Serial.printf("Before add: %d entries\n", data.entries.size());

    LogEntry newEntry = {timestamp, code, val1};
    data.entries.push_back(newEntry);

    Serial.printf("After add: %d entries\n", data.entries.size());

    while (data.entries.size() > MAX_ENTRIES)
    {
        data.entries.erase(data.entries.begin());
    }

    Serial.printf("After truncate: %d entries\n", data.entries.size());
    saveLogData(data);

    // Verify what was saved
    LogData verifyData;
    loadLogData(verifyData);
    Serial.printf("Verified: %d entries in file\n", verifyData.entries.size());
}

void LogMgr::loadLogData(LogData &data)
{
    data.entries.clear();

    Serial.printf("\n\n   In LoadLogData...\n");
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

    Serial.printf("   Raw file content (%d bytes):%s\n", fileContent.length(), fileContent.c_str());

    // Parse JSON
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, fileContent);

    if (error)
    {
        Serial.printf("JSON error: %s\n", error.c_str());
        return;
    }

    JsonArray entries = doc.as<JsonArray>();
    Serial.printf("   Parsed %d entries\n", entries.size());

    for (JsonObject entry : entries)
    {
        LogEntry e;
        e.timestamp = entry["ts"];
        e.code = entry["code"];
        e.val1 = entry["value"].as<String>();
        data.entries.push_back(e);

        Serial.printf("   Record: %ld, %s, %s\n", e.timestamp, logCodeNames[e.code], e.val1.c_str());
    }
}
void LogMgr::saveLogData(LogData &data)
{
    File file = LittleFS.open(logPath, "w");
    if (!file)
        return;

    JsonDocument doc;
    JsonArray entries = doc.to<JsonArray>();

    Serial.printf("\n\n      In savelogData... path:[%s], data records count:%d\n", logPath, data.entries.size());
    for (const auto &entry : data.entries)
    {
        JsonObject obj = entries.add<JsonObject>();

        obj["ts"] = entry.timestamp;
        obj["code"] = entry.code;
        obj["value"] = entry.val1;
        Serial.printf("      record:%ld, %s, %s\n", entry.timestamp, logCodeNames[entry.code], entry.val1.c_str());
    }

    String jsonString;
    serializeJson(doc, jsonString);
    Serial.printf("      saving file: %s\n", jsonString.c_str());
    file.print(jsonString);
    // serializeJson(doc, file);
    file.close();
}
String LogMgr::timeStampToString(time_t stamp)
{
    struct tm *dt;
    dt = localtime(&stamp);
    char text[64];
    size_t txtSize = strftime(text, sizeof(text), "%c", dt);
    return String(text);
}
String LogMgr::formatLogs()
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

    Serial.printf("Logs:\n%s\n", sRet.c_str());

    return sRet;
}
