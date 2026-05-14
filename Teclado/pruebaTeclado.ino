#include <Keyboard.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h> 
#include <SPI.h>

// ==========================================
// 1. CONFIGURACIÓN DEL TECLADO
// ==========================================
const int NUM_ROWS = 6;
const int NUM_COLS = 7;

const int colPins[NUM_COLS] = {6, 7, 8, 9, 10, 11, 12};
const int rowPins[NUM_ROWS] = {13, 14, 15, 26, 27, 0}; 

#define FN_KEY 255

uint8_t keymaps[2][NUM_ROWS][NUM_COLS] = {{
  {KEY_ESC, '1', '2', '3', '4', '5', '6' },  
  {KEY_TAB, 'q', 'w', 'e', 'r', 't', 0},  
  {KEY_CAPS_LOCK, 'a', 's', 'd', 'f', 'g', KEY_DELETE },  
  {KEY_LEFT_SHIFT, 'z', 'x', 'c', 'v', 'b', KEY_LEFT_GUI},  
  {KEY_LEFT_CTRL , '<' , KEY_LEFT_ALT , FN_KEY , ',', '.',  KEY_BACKSPACE },  // ,FN 
  { 0 ,  0 ,  0 ,  0 ,  0 ,  0 , ' '}   
},
//CAPA FN
{
    {'`', KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5,  0 }, // Reemplazamos los números por los F1-F5
    { 0 ,  0 , KEY_UP_ARROW,  0 ,  0 ,  0 ,  0 },       // Flecha arriba en la W
    { 0 , KEY_LEFT_ARROW, KEY_DOWN_ARROW, KEY_RIGHT_ARROW,  0 ,  0 ,  0 }, // Flechas en ASD
    { 0 ,  0 ,  0 ,  0 ,  0 ,  0 ,  0 },  
    { 0 ,  0 ,  0 ,  0 ,  0 ,  0 ,  0 },  
    { 0 ,  0 ,  0 ,  0 ,  0 ,  0 ,  0 }  // Mantenemos el lugar del FN vacío en esta capa
  }
};

bool lastState[NUM_ROWS][NUM_COLS];
uint8_t activeKeyCodes[NUM_ROWS][NUM_COLS];

// Variable para guardar la tecla que se mostrará en pantalla
int currentLayer = 0;
char currentKeyToDisplay = 0;
unsigned long lastKeyPressTime = 0; // Para saber cuándo volver al modo reposo

// ==========================================
// 2. CONFIGURACIÓN DE LA PANTALLA
// ==========================================
#define TFT_CS   1  
#define TFT_DC   4  
#define TFT_RST  5  

#define COLOR_BLACK   0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_BLUE    0x001F 
#define COLOR_CYAN    0x07FF 
#define COLOR_RED     0xF800
#define COLOR_DARKGREY 0x39E7

Adafruit_GC9A01A tft = Adafruit_GC9A01A(TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 canvas(240, 240); 

unsigned long lastFrameTime = 0;
const int frameDelay = 33; // ~30 FPS

void setup() {
  // Inicializar teclado
  for (int c = 0; c < NUM_COLS; c++) {
    pinMode(colPins[c], OUTPUT);
    digitalWrite(colPins[c], LOW);
  }
  for (int r = 0; r < NUM_ROWS; r++) {
    pinMode(rowPins[r], INPUT_PULLDOWN);
  }
  for (int r = 0; r < NUM_ROWS; r++) {
    for (int c = 0; c < NUM_COLS; c++) {
      lastState[r][c] = false;
    }
  }
  Keyboard.begin();

  // Inicializar pantalla
  tft.begin(40000000); 
  canvas.fillScreen(COLOR_BLACK);
}

void loop() {
  // ==========================================
  // TAREA 1: ESCANEAR MATRIZ Y CAPTURAR TECLA
  // ==========================================
  for (int c = 0; c < NUM_COLS; c++) {
    digitalWrite(colPins[c], HIGH);
    delayMicroseconds(30); 

    for (int r = 0; r < NUM_ROWS; r++) {
      bool isPressed = (digitalRead(rowPins[r]) == HIGH);
      
      // Obtenemos la tecla de la capa BASE para revisar si es la tecla FN
      uint8_t baseKey = keymaps[0][r][c]; 

      // 1. LÓGICA DE LA TECLA FN
      if (baseKey == FN_KEY) {
        if (isPressed && !lastState[r][c]) {
          currentLayer = 1; // Cambiamos a Capa 1
          lastState[r][c] = true;
          
          currentKeyToDisplay = FN_KEY; // Mostrar en pantalla
          lastKeyPressTime = millis();
        } 
        else if (!isPressed && lastState[r][c]) {
          currentLayer = 0; // Volvemos a Capa 0
          lastState[r][c] = false;
        }
        continue; // Terminamos con este pin y pasamos al siguiente
      }

      // 2. LÓGICA PARA EL RESTO DE LAS TECLAS
      // Solo leemos de la matriz si la tecla presionada existe (!= 0)
      if (isPressed && !lastState[r][c]) {
        uint8_t keyToSend = keymaps[currentLayer][r][c]; // Leemos de la capa activa
        
        if (keyToSend != 0) {
          Keyboard.press(keyToSend);
          activeKeyCodes[r][c] = keyToSend; // GUARDAMOS en la memoria lo que mandamos
          
          currentKeyToDisplay = keyToSend;  // Para la pantalla
          lastKeyPressTime = millis();
        }
        lastState[r][c] = true;
      } 
      // Al SOLTAR la tecla
      else if (!isPressed && lastState[r][c]) {
        uint8_t keyToRelease = activeKeyCodes[r][c]; // Leemos de la MEMORIA
        
        if (keyToRelease != 0) {
          Keyboard.release(keyToRelease);
          activeKeyCodes[r][c] = 0; // Limpiamos la memoria
        }
        lastState[r][c] = false;
      }
    }
    digitalWrite(colPins[c], LOW);
  }

  // ==========================================
  // TAREA 2: RENDERIZAR PANTALLA
  // ==========================================
 unsigned long currentMillis = millis();
  
  if (currentMillis - lastFrameTime >= frameDelay) {
    lastFrameTime = currentMillis;
    canvas.fillScreen(COLOR_BLACK);

    if (currentMillis - lastKeyPressTime < 1000 && currentKeyToDisplay != 0) {
      
      canvas.fillCircle(120, 120, 110, currentLayer == 1 ? COLOR_BLUE : COLOR_CYAN); // Cambia el borde si estás en la Capa Fn
      canvas.fillCircle(120, 120, 95, COLOR_BLACK); 
      canvas.setTextColor(COLOR_WHITE);
      
      if ((currentKeyToDisplay >= 'a' && currentKeyToDisplay <= 'z') || 
          (currentKeyToDisplay >= '0' && currentKeyToDisplay <= '9')) {
        canvas.setTextSize(12); 
        canvas.setCursor(85, 75); 
        canvas.print((char)toupper(currentKeyToDisplay));
      } 
      else {
        canvas.setTextSize(5); 
        switch (currentKeyToDisplay) {
          case FN_KEY: canvas.setCursor(90, 100); canvas.print("FN"); break;
          case ' ': canvas.setCursor(65, 100); canvas.print("[_]"); break;
          case KEY_ESC: canvas.setCursor(70, 100); canvas.print("ESC"); break;
          case KEY_TAB: canvas.setCursor(70, 100); canvas.print("TAB"); break;
          case KEY_LEFT_SHIFT: canvas.setCursor(50, 100); canvas.print("SHIFT"); break;
          case KEY_LEFT_CTRL: canvas.setCursor(60, 100); canvas.print("CTRL"); break;
          case KEY_LEFT_ALT: canvas.setCursor(75, 100); canvas.print("ALT"); break;
          case KEY_LEFT_GUI: canvas.setCursor(80, 100); canvas.print("WIN"); break;
          case KEY_RETURN: canvas.setCursor(50, 100); canvas.print("ENTER"); break;
          case KEY_UP_ARROW: canvas.setCursor(90, 100); canvas.print("UP"); break;
          case KEY_DOWN_ARROW: canvas.setCursor(60, 100); canvas.print("DOWN"); break;
          case KEY_LEFT_ARROW: canvas.setCursor(60, 100); canvas.print("LEFT"); break;
          case KEY_RIGHT_ARROW: canvas.setCursor(50, 100); canvas.print("RIGHT"); break;
          case KEY_F1: canvas.setCursor(90, 100); canvas.print("F1"); break;
          case KEY_F2: canvas.setCursor(90, 100); canvas.print("F2"); break;
          case KEY_F3: canvas.setCursor(90, 100); canvas.print("F3"); break;
          case KEY_F4: canvas.setCursor(90, 100); canvas.print("F4"); break;
          case KEY_F5: canvas.setCursor(90, 100); canvas.print("F5"); break;
          case '`': canvas.setCursor(100, 100); canvas.print("`"); break;
          case KEY_DELETE: canvas.setCursor(70, 100); canvas.print("DEL"); break;
          default: canvas.setCursor(85, 100); canvas.print("?"); break;
        }
      }
    } 
    else {
      canvas.drawCircle(120, 120, 115, COLOR_WHITE);
      canvas.drawCircle(120, 120, 114, COLOR_WHITE);
      canvas.setTextColor(COLOR_WHITE);
      canvas.setTextSize(3);
      canvas.setCursor(55, 110);
      canvas.print("F. LLACH");
    }

    tft.drawRGBBitmap(0, 0, canvas.getBuffer(), 240, 240);
  }
}