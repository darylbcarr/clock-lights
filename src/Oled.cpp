#include "main.h"
#include "Oled.h"

void Oled::begin()
{
    Oled &oled = Oled::getInstance();

    // Wire.setPins(8,9);
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    { // Address 0x3C for 128x64
        Serial.println(F("SSD1306 allocation failed"));
        // for (;;)
        //     ; // Don't proceed, loop forever
    }
    // else
    //     Serial.println("OLED begin...");

    display.display();      // Show initial display buffer contents
    delay(2000);            // Pause for 2 seconds
    display.clearDisplay(); // Clear the buffer

    display.setTextSize(1);             // Normal 1:1 pixel scale
    display.setTextColor(WHITE, BLACK); // Draw white text
    display.cp437(true);                // Use full 256 char 'Code Page 437' font

#ifdef OLED_TALL
    // writeLineDisplay(0, 0, "Testing OLED disp1");
    // writeLineDisplay(1, 0, "Starting up...");
    oled.writeLine("Starting up...", 1);
    // writeLineDisplay(2, 0, "Testing OLED disp3");
    // writeLineDisplay(3, 0, "Testing OLED disp1");
    // writeLineDisplay(4, 0, "Testing OLED disp2");
    // writeLineDisplay(5, 0, "Testing OLED disp3");
#else
    oled.writeLine("Starting up...", 0);
    // writeLineDisplay(0, 0, "Testing OLED disp1");
    // writeLineDisplay(1, 0, "Testing OLED disp2");
    // writeLineDisplay(2, 0, "Testing OLED disp3");
#endif
    isDisplayOn = true;
}

void Oled::clearDisplay()
{
    // Serial.println("Starting clearDisplay...");
    display.clearDisplay();
    display.setCursor(0, 0);
    // Serial.println("Finished clearDisplay...");
}

void Oled::update()
{
    display.display();
}

void Oled::blankDisplay()
{
    display.clearDisplay();
    display.display();
    isDisplayOn = false;
}

void Oled::checkDisplay()
{
    // Check if the timeout period has elapsed for the oled display
    if (millis() - lastActivity >= timeoutMinutes * 60 * 1000)
    {
        if (isDisplayOn)
            blankDisplay();
    }
}
void Oled::writeAt(int line, int col, String txt)
{
    int x = col * 5;
    int y = line * 9; // font with set width
    display.setCursor(x, y);
    if (txt.length() > 21)
        txt = txt.substring(0, 21);
    display.print(txt);
    for (int i = 0; i < (21 - txt.length()); i++)
        display.print(" ");

    display.display();
}

void Oled::resetDisplayTimer()
{
    lastActivity = millis();
    isDisplayOn = true;
}

void Oled::writeLine(String txt, int line)
{
    writeAt(line, 0, txt);
}
void Oled::writeCentered(String txt, int line)
{
    int center = (21 - txt.length()) / 2;
    char buffer[24];
    sprintf(buffer, "%*s%s%*s", center, " ", txt.c_str(), center, " ");
    writeLine(buffer, line);
}
void Oled::writeInverted(String txt, int line)
{
    display.fillRect(0, line * 9 - 1, 128, 9, WHITE);
    display.setTextColor(BLACK);
    writeLine(txt, line);
    display.setTextColor(WHITE);
}
void Oled::invertLine(int line)
{
    display.fillRect(0, line * 10, 128, 8, WHITE);
    display.setTextColor(BLACK);
    display.setCursor(0, line * 10);
    display.display();
    display.setTextColor(WHITE);
}