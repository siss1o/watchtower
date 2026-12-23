// =============================================================================
// ILI9341 TFT Touchscreen LED Control (ESP32)
// Displays an ON/OFF touch switch on a 320x240 ILI9341 screen to control the
// built-in LED on GPIO 2.
// =============================================================================

// Library that handles both the ILI9341 display and resistive touch over SPI
#include "TFT9341Touch.h"

// -----------------------------------------------------------------------------
// Pin Configuration
// -----------------------------------------------------------------------------
// Create the display/touch controller object using the kit's SPI wiring:
//   CS    = 5  -> Display chip select (active-LOW)
//   DC    = 4  -> Display Data/Command select
//   T_CS  = 15 -> Touch controller chip select (active-LOW)
//   T_IRQ = 35 -> Touch interrupt signal (alerts ESP32 when screen is pressed)
tft9341touch lcd(5, 4, 15, 35);

// Built-in LED pin on the ESP32 development board
const int ledPin = 2;

// -----------------------------------------------------------------------------
// Color Palette (16-bit RGB565 format: 5 bits red, 6 bits green, 5 bits blue)
// -----------------------------------------------------------------------------
#define BLACK  0x0000
#define WHITE  0xFFFF
#define RED    0xF800
#define GREEN  0x07E0
#define CYAN   0x07FF
#define DARKBG 0x18E3  // Dark gray used for the top header bar

// -----------------------------------------------------------------------------
// Switch Layout Geometry (coordinates and sizes for a 320x240 landscape screen)
// -----------------------------------------------------------------------------
// Outer cyan border framing both buttons
#define FRAME_X 50
#define FRAME_Y 95
#define FRAME_W 220
#define FRAME_H 95

// Individual button dimensions and top-left positions inside the frame
#define BTN_W 104
#define BTN_H 87
#define ON_X  54   // Left button (ON)
#define ON_Y  99
#define OFF_X 162  // Right button (OFF)
#define OFF_Y 99

// -----------------------------------------------------------------------------
// Program State
// -----------------------------------------------------------------------------
// Tracks whether the LED is currently ON (true) or OFF (false)
bool ledOn = false;

// -----------------------------------------------------------------------------
// UI Drawing Functions
// -----------------------------------------------------------------------------

// Clears and redraws the status text line and circular indicator above the switch
void drawStatus() {
  // Erase previous status text and indicator before redrawing
  lcd.fillRect(0, 50, 320, 38, BLACK);

  // Pick green/"ON" when active, or red/"OFF" when inactive
  uint16_t color = ledOn ? GREEN : RED;
  const char* label = ledOn ? "STATUS: ON" : "STATUS: OFF";

  // Draw status text (font size 2) and matching indicator circle with white rim
  lcd.print(76, 60, label, 2, color, BLACK);
  lcd.fillRoundRect(224, 58, 20, 20, 10, color);
  lcd.drawCircle(234, 68, 11, WHITE);
}

// Redraws the ON and OFF buttons to highlight the current state, then updates status
void drawSwitch() {
  // Left button: green when LED is ON, white when OFF
  uint16_t onBg = ledOn ? GREEN : WHITE;
  lcd.fillRoundRect(ON_X, ON_Y, BTN_W, BTN_H, 6, onBg);
  lcd.print(94, 134, "ON", 2, BLACK, onBg);

  // Right button: red with white text when LED is OFF, white with black text when ON
  uint16_t offBg = ledOn ? WHITE : RED;
  uint16_t offFg = ledOn ? BLACK : WHITE;
  lcd.fillRoundRect(OFF_X, OFF_Y, BTN_W, BTN_H, 6, offBg);
  lcd.print(196, 134, "OFF", 2, offFg, offBg);

  // Keep the status line in sync with the buttons
  drawStatus();
}

// Draws the static screen elements once at startup (background, header, frame)
void drawInterface() {
  // Clear the entire screen to black
  lcd.fillScreen(BLACK);

  // Top header bar with cyan divider line and centered title
  lcd.fillRect(0, 0, 320, 44, DARKBG);
  lcd.drawLine(0, 44, 320, 44, CYAN);
  lcd.print(94, 14, "LED CONTROL", 2, CYAN, DARKBG);

  // Outer rounded frame around the ON/OFF buttons
  lcd.fillRoundRect(FRAME_X, FRAME_Y, FRAME_W, FRAME_H, 8, CYAN);

  // Draw the initial button and status states
  drawSwitch();
}

// -----------------------------------------------------------------------------
// Touch Input Handling
// -----------------------------------------------------------------------------

// Checks for screen presses, updates the LED and UI on button taps, and prints
// touch coordinates for taps outside the switch area (useful for calibration)
void handleTouch() {
  // Exit immediately if no touch is currently detected
  if (!lcd.touched()) return;

  // Short delay to filter out mechanical bounce / electrical noise on contact
  delay(20);

  // Read and convert the current touch position into screen coordinates (x, y)
  lcd.readTouch();
  int x = lcd.xTouch;
  int y = lcd.yTouch;

  // Check whether the tap landed inside the switch region (with small padding)
  if (y >= 88 && y <= 198) {
    // Left half (ON button): turn the LED on only if it is currently off
    if (x >= 45 && x <= 159 && !ledOn) {
      ledOn = true;
      digitalWrite(ledPin, HIGH);
      drawSwitch();
    // Right half (OFF button): turn the LED off only if it is currently on
    } else if (x >= 160 && x <= 275 && ledOn) {
      ledOn = false;
      digitalWrite(ledPin, LOW);
      drawSwitch();
    }
  } else {
    // Tap outside the switch: display raw screen coordinates at bottom-left
    char posBuf[24];
    snprintf(posBuf, sizeof(posBuf), "X:%3d Y:%3d", x, y);
    lcd.fillRect(4, 214, 100, 18, BLACK);
    lcd.print(6, 218, posBuf, 1, WHITE, BLACK);
  }

  // Wait until the user lifts their finger (max 1 s) so one press triggers once
  unsigned long releaseWait = millis();
  while (lcd.touched() && (millis() - releaseWait < 1000)) {
    delay(10); // Keeps SPI polling light and yields time to the ESP32 watchdog
  }
}

// -----------------------------------------------------------------------------
// Arduino Lifecycle Functions
// -----------------------------------------------------------------------------

// Runs once when the ESP32 powers on or resets
void setup() {
  // Configure the onboard LED pin as an output and ensure it starts OFF
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  // Initialize the TFT display, apply the screen's touch calibration values,
  // and render the initial user interface
  lcd.begin();
  lcd.setTouch(3780, 372, 489, 3811);
  drawInterface();
}

// Runs repeatedly to poll for touch events
void loop() {
  handleTouch();
}
