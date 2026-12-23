/*
  ESP32 + LCD I2C 16x2 + 3 botones -> control de Spotify en la PC

  Conexiones:
    LCD SDA -> GPIO 21
    LCD SCL -> GPIO 22
    LCD VCC -> 5V (VIN)   LCD GND -> GND
    Boton PLAY/PAUSA -> GPIO 18 y GND
    Boton SIGUIENTE  -> GPIO 19 y GND
    Boton ANTERIOR   -> GPIO 23 y GND

  Protocolo serial (115200 baudios, lineas terminadas en \n):
    ESP32 -> PC : PLAY | NEXT | PREV
    PC -> ESP32 : titulo|artista

  Libreria necesaria: "LiquidCrystal I2C" (Frank de Brabander)
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Si la pantalla no muestra nada, prueba con 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);

struct Button {
  uint8_t pin;
  const char* cmd;
  bool lastReading;
  bool stableState;
  unsigned long lastChange;
};

Button buttons[] = {
  {18, "PLAY", HIGH, HIGH, 0},
  {19, "NEXT", HIGH, HIGH, 0},
  {23, "PREV", HIGH, HIGH, 0},
};
const int NUM_BUTTONS = sizeof(buttons) / sizeof(buttons[0]);
const unsigned long DEBOUNCE_MS = 40;

String lines[2] = {"Esperando PC...", ""};
int offsets[2] = {0, 0};
unsigned long lastScroll = 0;
const unsigned long SCROLL_MS = 350;

String rxBuffer = "";

// Dibuja una linea de 16 caracteres; si es mas larga, la desplaza.
void drawLine(int row) {
  String text = lines[row];
  String out;
  if (text.length() <= 16) {
    out = text;
    while (out.length() < 16) out += ' ';
  } else {
    String padded = text + "    ";
    int len = padded.length();
    for (int i = 0; i < 16; i++) {
      out += padded[(offsets[row] + i) % len];
    }
  }
  lcd.setCursor(0, row);
  lcd.print(out);
}

void setLines(const String& title, const String& artist) {
  if (title == lines[0] && artist == lines[1]) return;  // sin cambios
  lines[0] = title;
  lines[1] = artist;
  offsets[0] = offsets[1] = 0;
  drawLine(0);
  drawLine(1);
}

void handleSerialLine(String line) {
  line.trim();
  if (line.length() == 0) return;
  int sep = line.indexOf('|');
  if (sep < 0) {
    setLines(line, "");
  } else {
    setLines(line.substring(0, sep), line.substring(sep + 1));
  }
}

void readSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      handleSerialLine(rxBuffer);
      rxBuffer = "";
    } else if (c != '\r') {
      if (rxBuffer.length() < 120) rxBuffer += c;
    }
  }
}

void readButtons() {
  unsigned long now = millis();
  for (int i = 0; i < NUM_BUTTONS; i++) {
    Button& b = buttons[i];
    bool reading = digitalRead(b.pin);
    if (reading != b.lastReading) {
      b.lastChange = now;
      b.lastReading = reading;
    }
    if ((now - b.lastChange) > DEBOUNCE_MS && reading != b.stableState) {
      b.stableState = reading;
      if (b.stableState == LOW) {  // boton presionado (pull-up)
        Serial.println(b.cmd);
      }
    }
  }
}

void scrollText() {
  unsigned long now = millis();
  if (now - lastScroll < SCROLL_MS) return;
  lastScroll = now;
  for (int row = 0; row < 2; row++) {
    if (lines[row].length() > 16) {
      offsets[row] = (offsets[row] + 1) % (lines[row].length() + 4);
      drawLine(row);
    }
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttons[i].pin, INPUT_PULLUP);
  }
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  drawLine(0);
  drawLine(1);
}

void loop() {
  readButtons();
  readSerial();
  scrollText();
}
