#ifndef OLED_H
#define OLED_H

#include "main.h"

// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
#ifdef ESP32S3MCU
#define OLED_SDA 8
#define OLED_SCL 9
#else
#define OLED_SDA 5
#define OLED_SCL 4
#endif

#define OLED_RESET -1 // Reset pin # (or -1 if sharing Arduino reset pin)

#define SCREEN_WIDTH 128 // OLED display width, in pixels

#ifdef OLED_TALL
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define SCREEN_LINES 7
#endif
#ifdef OLED_SHORT
#define SCREEN_HEIGHT 32
#define SCREEN_LINES 4
#endif
#define SCREEN_COLUMNS 21
#define SSD1306_NO_SPLASH
#define DISPLAY_TIMEOUT_MINUTES 5

class Oled
{
private:
    Oled() : display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET) {};
    Oled(const Oled &) = delete;
    Oled &operator=(const Oled &) = delete;

    Adafruit_SSD1306 display;
    char buffer[128][24];
    int displayStart = 0;
    int displayLines = SCREEN_LINES;
    int currentLine = 0;

    // void updateDisplay();

public:
    static Oled &getInstance()
    {
        static Oled instance;
        return instance;
    }
    void begin();
    void checkDisplay(); // determine if the display should be blanked.
    void writeAt(int line, int col, String txt);
    void clearDisplay();
    void update();
    // void displayStatus();
    void writeLine(String txt, int line);
    void writeCentered(String txt, int line);
    void writeInverted(String txt, int line);
    // void invert();
    void invertLine(int line);
    void resetDisplayTimer();
    void blankDisplay();
    bool isDisplayOn = false;
    int timeoutMinutes = DISPLAY_TIMEOUT_MINUTES;
    unsigned long lastActivity = 0;
};

#endif // OLED_H
