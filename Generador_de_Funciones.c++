#include <AD9833.h>      // Library for AD9833 Module
#include <Wire.h>         // Wire Library for OLED
#include <Adafruit_GFX.h> // Support Library for OLED
#include <Adafruit_SSD1306.h> // OLED library
#include <math.h>         // Math Library

#define SCREEN_WIDTH 128   // OLED display Width, in pixels
#define SCREEN_HEIGHT 64   // OLED display height, in pixels

// Botones e Interfaz
#define BTN_FREQ_CYCLE A2             // Un único botón en A2 para ciclar las unidades (Hz -> kHz -> MHz)
#define ENABLE_DISABLE_OUTPUT_PIN A7  // Pushbutton To Enable / Disable the Output
#define FNC_PIN 4                     // Fsync Required by the AD9833 Module
#define CLK_PIN 8                     // Clock Pin of the Encoder
#define DATA_PIN 7                    // Data Pin of the Encoder
#define BTN_PIN 9                     // Internal Push Button on the Encoder

int counter = 1;           // Counter value increases or decreases when rotary encoder is turned
int clockPin;              // Placeholder for pin status used by the rotary encoder
int clockPinState;         // Placeholder for pin status used by the rotary encoder
unsigned long time = 0;    // Used for debouncing
unsigned long moduleFrequency; // used to set output frequency
long debounce = 220;       // Debounce delay

bool btn_state;            // used to enable/disable output of the AD9833 Module

// Control de frecuencias unificado
int freq_mode = 0;         // 0 = Hz, 1 = kHz, 2 = MHz
bool set_frequency_hz = 1; 
bool set_frequency_khz = 0;
bool set_frequency_mhz = 0;

String waveSelect = "SIN"; // Startup waveform of the module
int encoder_btn_count = 0; // used to check encoder button press

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
AD9833 gen(FNC_PIN);

void setup() {
  Serial.begin(9600);
  gen.Begin(); // This MUST be the first command after declaring the AD9833 object
  
  pinMode(CLK_PIN, INPUT);
  pinMode(DATA_PIN, INPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  clockPinState = digitalRead(CLK_PIN);
  
  pinMode(BTN_FREQ_CYCLE, INPUT); // Configurado como entrada analógica/digital según tu hardware original
  pinMode(ENABLE_DISABLE_OUTPUT_PIN, INPUT);
  
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // Address 0x3C for 128x64
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  
  display.clearDisplay();      // Clear the Screen
  display.setTextSize(2);      // Set text Size
  display.setTextColor(WHITE); // set LCD Colour
  display.setCursor(30, 0);    // Set Cursor Position
  display.println("AD9833");   // Print this Text
  display.setCursor(17, 20);   // Set Cursor Position
  display.println("Function"); // Print this Text
  display.setCursor(13, 40);   // Set Cursor Position
  display.println("Generator"); // Print this Text
  display.display();           // Update the Display
  delay(2000);                 // Delay of 2 SEC
  update_display();            // Call update_display Function
}

void loop() {
  clockPin = digitalRead(CLK_PIN);
  if (clockPin != clockPinState && clockPin == 1) {
    if (digitalRead(DATA_PIN) != clockPin) {
      counter--;
    } else {
      counter++; // Encoder is rotating CW so increment
    }
    if (counter < 1) counter = 1;
    Serial.println(counter);
    update_display();
  }
  clockPinState = clockPin; // Remember last CLK_PIN state

  // Botón del Encoder: Cambia forma de onda (SIN -> SQR -> TRI)
  if (digitalRead(BTN_PIN) == LOW && millis() - time > debounce) {
    encoder_btn_count++; 
    if (encoder_btn_count > 2) {
      encoder_btn_count = 0;
    }
    
    if (encoder_btn_count == 0) waveSelect = "SIN";
    if (encoder_btn_count == 1) waveSelect = "SQR";
    if (encoder_btn_count == 2) waveSelect = "TRI";
    
    update_display(); 
    time = millis(); 
  }

  // Botón único en A2 para ciclar unidades de frecuencia (Hz -> kHz -> MHz)
  if (analogRead(BTN_FREQ_CYCLE) < 30 && millis() - time > debounce) {
    freq_mode++;
    if (freq_mode > 2) {
      freq_mode = 0; // Reinicia a Hz
    }

    // Actualizar banderas según el modo actual
    if (freq_mode == 0) {       // Modo Hz
      set_frequency_hz = 1;
      set_frequency_khz = 0;
      set_frequency_mhz = 0;
    } 
    else if (freq_mode == 1) {  // Modo kHz
      set_frequency_hz = 0;
      set_frequency_khz = 1;
      set_frequency_mhz = 0;
    } 
    else if (freq_mode == 2) {  // Modo MHz
      set_frequency_hz = 0;
      set_frequency_khz = 0;
      set_frequency_mhz = 1;
    }

    update_display();
    time = millis();
  }

  // Botón de ON/OFF Salida
  if (analogRead(ENABLE_DISABLE_OUTPUT_PIN) < 30 && millis() - time > debounce) {
    btn_state = !btn_state;       // Invert the button state
    gen.EnableOutput(btn_state);  // Enable / Disable output
    update_display();
    time = millis();
  }
}

void update_display() {
  display.clearDisplay(); 
  display.setTextSize(1); 
  display.setCursor(10, 0); 
  display.println("Function Generator"); 
  display.setTextSize(2);
  display.setCursor(0, 20);

  // Calcular la frecuencia real según las banderas actuales
  if (set_frequency_hz == 1) {
    moduleFrequency = counter; 
  }
  else if (set_frequency_khz == 1) {
    moduleFrequency = (unsigned long)counter * 1000;
  }
  else if (set_frequency_mhz == 1) {
    moduleFrequency = (unsigned long)counter * 1000000;
    if (moduleFrequency > 12000000) {
      moduleFrequency = 12000000; // Límite del AD9833 a 12Mhz en este sketch
      counter = 12;
    }
  }

  // Enviar señal al AD9833
  if (waveSelect == "SIN") {
    display.println("SIN");
    gen.ApplySignal(SINE_WAVE, REG0, moduleFrequency);
  }
  else if (waveSelect == "SQR") {
    display.println("SQR");
    gen.ApplySignal(SQUARE_WAVE, REG0, moduleFrequency);
  }
  else if (waveSelect == "TRI") {
    display.println("TRI");
    gen.ApplySignal(TRIANGLE_WAVE, REG0, moduleFrequency); 
  }
  
  Serial.println(moduleFrequency);

  // Mostrar el valor del contador en pantalla
  display.setCursor(45, 20);
  display.println(counter); 

  // Mostrar la unidad correspondiente
  display.setCursor(90, 20);
  if (set_frequency_hz == 1)    display.println("Hz");
  if (set_frequency_khz == 1)   display.println("Khz");
  if (set_frequency_mhz == 1)   display.println("Mhz");

  // Mostrar estado de la salida
  display.setTextSize(1);
  display.setCursor(65, 45);
  if (btn_state) { 
    display.print("Output ON"); 
  } else {
    display.print("Output OFF"); 
  }
  display.display();
  display.setTextSize(2); // Restaurar tamaño por defecto
}
