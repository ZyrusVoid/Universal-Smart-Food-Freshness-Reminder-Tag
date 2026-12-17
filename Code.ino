/*
  Smart Food Storage Reminder (SFR-HCI-2026)
  --------------------------------------------------

  Arduino Nano

  DS3231 RTC:
    SDA -> A4
    SCL -> A5

  OLED SSD1306 128x64:
    SDA -> D2
    SCL -> D3

  Buttons:
    +   -> D4
    -   -> D5
    SET -> D6

  Red LED    -> D8
  Buzzer     -> D9
  Yellow LED -> D10

  OLED uses U8g2 Software I2C + PAGE BUFFER
  This saves Arduino Nano RAM.

  Demo Mode:
    1 minute = 1 day
*/


#include <Wire.h>
#include <U8g2lib.h>
#include <RTClib.h>
#include <EEPROM.h>


// =====================================================
// PIN ASSIGNMENT
// =====================================================

#define BTN_PLUS   4
#define BTN_MINUS  5
#define BTN_SET    6

#define LED_RED    8
#define BUZZER     9
#define LED_YELLOW 10


// =====================================================
// OLED SETUP
// =====================================================
// OLED:
// SDA -> D2
// SCL -> D3
//
// PAGE BUFFER is used to reduce RAM usage.
// =====================================================

U8G2_SSD1306_128X64_NONAME_1_SW_I2C display(
  U8G2_R0,
  3,              // SCL = D3
  2,              // SDA = D2
  U8X8_PIN_NONE
);


// =====================================================
// RTC SETUP
// =====================================================
// RTC:
// SDA -> A4
// SCL -> A5
// =====================================================

RTC_DS3231 rtc;


// =====================================================
// EEPROM ADDRESSES
// =====================================================

#define EEPROM_MAGIC_ADDR     0
#define EEPROM_STORAGE_ADDR   1
#define EEPROM_WARNING_ADDR   2
#define EEPROM_STARTDATE_ADDR 3

#define EEPROM_MAGIC_VALUE    0xAB


// =====================================================
// SYSTEM STATES
// =====================================================

enum SystemState {

  STATE_SET_STORAGE,
  STATE_SET_WARNING,
  STATE_RUNNING,
  STATE_WARNING,
  STATE_EXPIRED

};


SystemState currentState = STATE_SET_STORAGE;


// =====================================================
// SETTINGS
// =====================================================

uint8_t storageDays = 0;
uint8_t warningDays = 0;

uint32_t startTimeUnix = 0;


// =====================================================
// BUTTON VARIABLES
// =====================================================

bool lastPlusState = HIGH;
bool lastMinusState = HIGH;
bool lastSetState = HIGH;

const unsigned long debounceDelay = 50;

unsigned long setPressStart = 0;

bool setLongPressHandled = false;

const unsigned long LONG_PRESS_DURATION = 3000;


// =====================================================
// OLED SLEEP
// =====================================================

unsigned long lastActivityTime = 0;

const unsigned long SLEEP_TIMEOUT = 60000;

bool displayAsleep = false;


// =====================================================
// BUZZER
// =====================================================

unsigned long lastBeepTime = 0;


// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(9600);


  // ===================================================
  // BUTTONS
  // ===================================================

  pinMode(BTN_PLUS, INPUT_PULLUP);
  pinMode(BTN_MINUS, INPUT_PULLUP);
  pinMode(BTN_SET, INPUT_PULLUP);


  // ===================================================
  // OUTPUTS
  // ===================================================

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(BUZZER, OUTPUT);


  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(BUZZER, LOW);


  // ===================================================
  // RTC
  // ===================================================

  // Hardware I2C
  // A4 = SDA
  // A5 = SCL

  Wire.begin();


  if (!rtc.begin()) {

    Serial.println("RTC not found!");

    while (1) {
      delay(10);
    }

  }


  // If RTC lost power

  if (rtc.lostPower()) {

    rtc.adjust(
      DateTime(
        F(__DATE__),
        F(__TIME__)
      )
    );

  }


  // ===================================================
  // OLED
  // ===================================================

  // Software I2C
  // D2 = SDA
  // D3 = SCL

  display.begin();


  // ===================================================
  // WELCOME SCREEN (+ loading animation)
  // ===================================================

  showWelcome();


  // ===================================================
  // LOAD EEPROM
  // ===================================================

  loadSettingsFromEEPROM();


  lastActivityTime = millis();

}


// =====================================================
// LOOP
// =====================================================

void loop() {


  // ===================================================
  // READ BUTTONS
  // ===================================================

  bool activity = readButtons();


  if (activity) {

    lastActivityTime = millis();


    if (displayAsleep) {

      displayAsleep = false;

    }

  }


  // ===================================================
  // OLED SLEEP
  // ===================================================

  if (

    !displayAsleep &&

    (millis() - lastActivityTime > SLEEP_TIMEOUT) &&

    currentState != STATE_SET_STORAGE &&

    currentState != STATE_SET_WARNING

  ) {


    displayAsleep = true;


    display.firstPage();

    do {

      // Clear screen

    } while (display.nextPage());

  }


  // ===================================================
  // SYSTEM STATES
  // ===================================================

  switch (currentState) {


    case STATE_SET_STORAGE:

      screenSetStorage();

      break;


    case STATE_SET_WARNING:

      screenSetWarning();

      break;


    case STATE_RUNNING:

    case STATE_WARNING:

    case STATE_EXPIRED:

      updateCountdownLogic();


      if (!displayAsleep) {

        screenRunningState();

      }

      break;

  }


  delay(50);

}


// =====================================================
// BUTTON READING
// =====================================================

bool readButtons() {


  bool activity = false;


  bool plusReading =
    digitalRead(BTN_PLUS);


  bool minusReading =
    digitalRead(BTN_MINUS);


  bool setReading =
    digitalRead(BTN_SET);


  // ===================================================
  // PLUS BUTTON
  // ===================================================

  if (

    plusReading == LOW &&

    lastPlusState == HIGH

  ) {


    delay(debounceDelay);


    if (digitalRead(BTN_PLUS) == LOW) {

      handlePlusPress();

      activity = true;

    }

  }


  lastPlusState = plusReading;


  // ===================================================
  // MINUS BUTTON
  // ===================================================

  if (

    minusReading == LOW &&

    lastMinusState == HIGH

  ) {


    delay(debounceDelay);


    if (digitalRead(BTN_MINUS) == LOW) {

      handleMinusPress();

      activity = true;

    }

  }


  lastMinusState = minusReading;


  // ===================================================
  // SET BUTTON
  // ===================================================

  if (setReading == LOW) {


    if (lastSetState == HIGH) {

      // Button just pressed

      setPressStart = millis();

      setLongPressHandled = false;

    }


    else {

      // Button still held

      if (

        !setLongPressHandled &&

        (millis() - setPressStart >=
         LONG_PRESS_DURATION)

      ) {


        handleSetLongPress();

        setLongPressHandled = true;

        activity = true;

      }

    }


    activity = true;

  }


  else {


    if (

      lastSetState == LOW &&

      !setLongPressHandled

    ) {

      // Short press

      handleSetShortPress();

      activity = true;

    }

  }


  lastSetState = setReading;


  return activity;

}


// =====================================================
// PLUS BUTTON
// =====================================================

void handlePlusPress() {


  if (currentState == STATE_SET_STORAGE) {


    storageDays++;


    if (storageDays > 99) {

      storageDays = 99;

    }

  }


  else if (currentState == STATE_SET_WARNING) {


    warningDays++;


    if (warningDays > storageDays) {

      warningDays = storageDays;

    }

  }

}


// =====================================================
// MINUS BUTTON
// =====================================================

void handleMinusPress() {


  if (currentState == STATE_SET_STORAGE) {


    if (storageDays > 1) {

      storageDays--;

    }

  }


  else if (currentState == STATE_SET_WARNING) {


    if (warningDays > 0) {

      warningDays--;

    }

  }

}


// =====================================================
// SET SHORT PRESS
// =====================================================

void handleSetShortPress() {


  // ===================================================
  // STORAGE DAYS
  // ===================================================

  if (currentState == STATE_SET_STORAGE) {


    // Storage days must be at least 1

    if (storageDays >= 1) {

      currentState =
        STATE_SET_WARNING;

    }


    else {

      beep();   // Optional: indicate invalid input

    }

  }


  // ===================================================
  // WARNING DAYS
  // ===================================================

  else if (currentState == STATE_SET_WARNING) {


    // Warning days must be at least 1

    if (warningDays >= 1) {


      startTimer();


      currentState =
        STATE_RUNNING;

    }


    else {

      beep();   // Optional: indicate invalid input

    }

  }

}


// =====================================================
// SET LONG PRESS
// =====================================================

void handleSetLongPress() {

  // Reset all settings, return to Set Storage Days screen

  resetSystem();

}

// =====================================================
// START TIMER
// =====================================================

void startTimer() {


  DateTime now =
    rtc.now();


  startTimeUnix =
    now.unixtime();


  saveSettingsToEEPROM();


  // Reset hourly buzzer tracking

  lastBeepTime = 0;

}


// =====================================================
// RESET SYSTEM
// =====================================================

void resetSystem() {


  storageDays = 0;

  warningDays = 0;

  startTimeUnix = 0;


  digitalWrite(
    LED_RED,
    LOW
  );


  digitalWrite(
    LED_YELLOW,
    LOW
  );


  digitalWrite(
    BUZZER,
    LOW
  );


  currentState =
    STATE_SET_STORAGE;


  clearEEPROM();

}


// =====================================================
// LOAD SETTINGS FROM EEPROM
// =====================================================

void loadSettingsFromEEPROM() {


  uint8_t magic =
    EEPROM.read(
      EEPROM_MAGIC_ADDR
    );


  if (magic == EEPROM_MAGIC_VALUE) {


    storageDays =
      EEPROM.read(
        EEPROM_STORAGE_ADDR
      );


    warningDays =
      EEPROM.read(
        EEPROM_WARNING_ADDR
      );


    uint32_t savedTime = 0;


    for (int i = 0; i < 4; i++) {


      savedTime |=

        ((uint32_t)
          EEPROM.read(
            EEPROM_STARTDATE_ADDR + i
          )
        )
        << (8 * i);

    }


    startTimeUnix =
      savedTime;


    if (startTimeUnix > 0) {

      currentState =
        STATE_RUNNING;

    }


    else {

      currentState =
        STATE_SET_STORAGE;

    }

  }


  else {

    currentState =
      STATE_SET_STORAGE;

  }

}


// =====================================================
// SAVE SETTINGS TO EEPROM
// =====================================================

void saveSettingsToEEPROM() {


  EEPROM.update(
    EEPROM_MAGIC_ADDR,
    EEPROM_MAGIC_VALUE
  );


  EEPROM.update(
    EEPROM_STORAGE_ADDR,
    storageDays
  );


  EEPROM.update(
    EEPROM_WARNING_ADDR,
    warningDays
  );


  for (int i = 0; i < 4; i++) {


    EEPROM.update(

      EEPROM_STARTDATE_ADDR + i,

      (startTimeUnix >> (8 * i)) & 0xFF

    );

  }

}


// =====================================================
// CLEAR EEPROM
// =====================================================

void clearEEPROM() {


  EEPROM.update(
    EEPROM_MAGIC_ADDR,
    0x00
  );

}


// =====================================================
// GET REMAINING DAYS
// =====================================================

int16_t getRemainingDays() {


  DateTime now =
    rtc.now();


  uint32_t elapsedSeconds =

    now.unixtime() -
    startTimeUnix;


  // ===================================================
  // DEMO MODE
  //
  // 1 MINUTE = 1 DAY
  // ===================================================

  uint32_t elapsedDays =

    elapsedSeconds / 60UL;


  int16_t remaining =

    (int16_t)storageDays -
    (int16_t)elapsedDays;


  if (remaining < 0) {

    remaining = 0;

  }


  return remaining;

}


// =====================================================
// COUNTDOWN LOGIC
// =====================================================

unsigned long lastYellowBlinkTime = 0;
bool yellowLedState = false;
const unsigned long YELLOW_BLINK_INTERVAL = 200; // 500ms on/off


void updateCountdownLogic() {

  int16_t remaining = getRemainingDays();

  if (remaining == 0) {

    currentState = STATE_EXPIRED;

    // Blink yellow LED instead of solid on/off
    if (millis() - lastYellowBlinkTime >= YELLOW_BLINK_INTERVAL) {
      lastYellowBlinkTime = millis();
      yellowLedState = !yellowLedState;
      digitalWrite(LED_YELLOW, yellowLedState ? HIGH : LOW);
      digitalWrite(LED_RED, yellowLedState ? HIGH : LOW);

    }


    handleHourlyBuzzer();

  }


  // ===================================================
  // WARNING
  // ===================================================

  else if (remaining <= warningDays) {


    currentState =
      STATE_WARNING;


    digitalWrite(
      LED_YELLOW,
      HIGH
    );


    digitalWrite(
      LED_RED,
      LOW
    );


    digitalWrite(
      BUZZER,
      LOW
    );

  }


  // ===================================================
  // RUNNING
  // ===================================================

  else {


    currentState =
      STATE_RUNNING;


    digitalWrite(
      LED_YELLOW,
      LOW
    );


    digitalWrite(
      LED_RED,
      LOW
    );


    digitalWrite(
      BUZZER,
      LOW
    );

  }

}


// =====================================================
// HOURLY BUZZER
// =====================================================

void handleHourlyBuzzer() {


  // Demo:
  // 30 seconds = 1 hour


  if (

    millis() -
    lastBeepTime >= 30000UL

  ) {


    lastBeepTime =
      millis();


    beep();

  }

}


// =====================================================
// BEEP
// =====================================================

void beep() {


  for (int i = 0; i < 3; i++) {


    digitalWrite(
      BUZZER,
      HIGH
    );


    delay(250);


    digitalWrite(
      BUZZER,
      LOW
    );


    delay(150);

  }

}


// =====================================================
// WELCOME SCREEN + LOADING ANIMATION
// =====================================================
// Fonts/sizes/layout mirror the reference sketch's
// setTextSize(1) / setTextSize(2) screens, mapped to
// the closest U8g2 equivalents already used in this
// project (6x10 ~ size1, ncenB14 ~ size2, logisoso32 ~ size4).
// =====================================================

void showWelcome() {


  // ===================================================
  // SCREEN 1
  // ===================================================

  display.firstPage();

  do {


    display.setFont(
      u8g2_font_fub14_tr
    );


    display.drawStr(
      12,
      30,
      "WELCOME"
    );


    display.setFont(
      u8g2_font_helvB08_tr
    );


    display.drawStr(
      46,
      50,
      "TO THE"
    );


  } while (
    display.nextPage()
  );


  delay(1000);


  // ===================================================
  // SCREEN 2
  // ===================================================

  display.firstPage();

  do {


    display.setFont(
      u8g2_font_fub14_tr
    );


    display.drawStr(
      31,
      20,
      "SMART"
    );


    display.drawStr(
      38,
      42,
      "FOOD"
    );


    display.setFont(
            u8g2_font_helvB08_tr
    );


    display.drawStr(
      20,
      60,
      "Storage Reminder"
    );


  } while (
    display.nextPage()
  );


  delay(1000);


  // ===================================================
  // SCREEN 3: LOADING ANIMATION
  // ===================================================
  // U8g2 uses a page buffer, so the whole frame (label +
  // outline + current fill amount) has to be redrawn on
  // every firstPage/nextPage cycle to animate the bar.
  // ===================================================

  const int barX = 14;
  const int barY = 34;
  const int barW = 100;
  const int barH = 12;
  const int barFillMax = barW - 4; // inner fill width, matches 2px inset

  for (int i = 0; i <= barFillMax; i += 20) {


    display.firstPage();

    do {


      display.setFont(
              u8g2_font_helvB08_tr
      );


      display.drawStr(
        38,
        18,
        "Initializing..."
      );


      display.drawFrame(
        barX,
        barY,
        barW,
        barH
      );


      display.drawBox(
        barX + 2,
        barY + 2,
        i,
        barH - 4
      );


    } while (
      display.nextPage()
    );


    delay(35);

  }


  display.firstPage();

  do {


    display.setFont(
            u8g2_font_helvB08_tr
    );


    display.drawStr(
      38,
      18,
      "Initializing..."
    );


    display.drawFrame(
      barX,
      barY,
      barW,
      barH
    );


    display.drawBox(
      barX + 2,
      barY + 2,
      barFillMax,
      barH - 4
    );

 display.setFont(
            u8g2_font_profont11_tr
    );
    display.drawStr(
      50,
      58,
      "READY!"
    );


  } while (
    display.nextPage()
  );


  delay(1000);


  // Clear before entering the main menu

  display.firstPage();

  do {

    // Clear screen

  } while (display.nextPage());

}


// =====================================================
// STORAGE DAYS SCREEN
// =====================================================

void screenSetStorage() {


  char buf[4];


  if (storageDays < 10) {

    sprintf(
      buf,
      "0%d",
      storageDays
    );

  }


  else {

    sprintf(
      buf,
      "%d",
      storageDays
    );

  }


  display.firstPage();

  do {


    // ---------------- TITLE ----------------

    display.setFont(
      u8g2_font_6x10_tr
    );

display.setFont(u8g2_font_helvB08_tr); 
    display.drawStr(
      32,
      10,
      "Storage Days"
    );


    // ---------------- NUMBER ----------------

    display.setFont(
      u8g2_font_fub30_tn
    );


    display.drawStr(
      43,
      48,
      buf
    );


    // ---------------- BOTTOM ----------------

    display.setFont(
      u8g2_font_6x10_tr
    );

display.setFont(u8g2_font_helvB08_tr); 
    display.drawStr(
      0,
      63,
      "+/- adjust           SET next"
    );


  } while (
    display.nextPage()
  );

}


// =====================================================
// WARNING DAYS SCREEN
// =====================================================

void screenSetWarning() {


  char buf[4];


  if (warningDays < 10) {

    sprintf(
      buf,
      "0%d",
      warningDays
    );

  }


  else {

    sprintf(
      buf,
      "%d",
      warningDays
    );

  }


  display.firstPage();

  do {


    // ---------------- TITLE ----------------

    display.setFont(
      u8g2_font_6x10_tr
    );

display.setFont(u8g2_font_helvB08_tr); 
    display.drawStr(
      30,
      10,
      "Warning Days"
    );


    // ---------------- NUMBER ----------------

    display.setFont(
      u8g2_font_fub30_tn
    );


    display.drawStr(
      43,
      48,
      buf
    );


    // ---------------- BOTTOM ----------------

    display.setFont(
      u8g2_font_helvB08_tr
    );


    display.drawStr(
      0,
      63,
      "+/- adjust           SET next"
    );


  } while (
    display.nextPage()
  );

}


// =====================================================
// RUNNING STATE SCREEN
// =====================================================

void screenRunningState() {


  int16_t remaining =
    getRemainingDays();


  char buf[5];


  sprintf(
    buf,
    "%d",
    remaining
  );


  // ===================================================
  // EXPIRED
  // ===================================================

  if (currentState == STATE_EXPIRED) {


    display.firstPage();

    do {


      display.setFont(
        u8g2_font_fub14_tr
      );


      display.drawStr(
        38,
        22,
        "FOOD"
      );


      display.drawStr(
        24,
        44,
        "EXPIRED"
      );


      display.setFont(
        u8g2_font_helvB08_tr
      );


      display.drawStr(
        32,
        62,
        "Remove Food"
      );


    } while (
      display.nextPage()
    );

  }


  // ===================================================
  // WARNING
  // ===================================================

  else if (currentState == STATE_WARNING) {


    display.firstPage();

    do {


      display.setFont(
        u8g2_font_helvB08_tr
      );


      display.drawStr(
        40,
        10,
        "WARNING"
      );


      display.setFont(
        u8g2_font_fub30_tn
      );


      display.drawStr(
        53,
        48,
        buf
      );


      display.setFont(
        u8g2_font_helvB08_tr
      );


      display.drawStr(
        42,
        63,
        "Days Left"
      );


    } while (
      display.nextPage()
    );

  }


  // ===================================================
  // NORMAL RUNNING
  // ===================================================

  else {


    display.firstPage();

    do {


      display.setFont(
        u8g2_font_helvB08_tr
      );


      display.drawStr(
        35,
        10,
        "REMAINING"
      );


      display.setFont(
      u8g2_font_fub30_tn
    );


      display.drawStr(
        53,
        48,
        buf
      );


      display.setFont(
        u8g2_font_helvB08_tr
      );


      display.drawStr(
        52,
        63,
        "Days"
      );


    } while (
      display.nextPage()
    );

  }

}
