#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Keypad.h>
#include <ESP32Servo.h>

// === PROTOTIPOS DE FUNCIONES ===
void actualizarPantalla();
void procesarTeclado(char t);

LiquidCrystal_I2C lcd(0x27, 16, 2); 

const int ONE_WIRE_BUS = 25; 
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

const int SERVO_PIN = 26;
Servo myServo;
const int THETA_MIN = 20; 
const int THETA_MAX = 180; 

// Pines de Actuadores 
const int RELAY_PELTIER = 27; // IN2 - Celda Peltier 
const int RELAY_VENT1 = 14;   // IN3 - Ventilador Disipador de la Peltier 
const int RELAY_VENT2 = 12;   // IN4 - Ventilador Interno 1 
const int RELAY_VENT3 = 13;   // IN5 - Ventilador Interno 2 

const int LED_ROJO = 16;  // GPIO 16 
const int LED_AZUL = 17;  // GPIO 17 

const byte FILAS = 4; 
const byte COLUMNAS = 4; 

char keys[FILAS][COLUMNAS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte pinesFilas[FILAS] = {23, 19, 18, 5};    // Tus filas originales
byte pinesCols[COLUMNAS] = {4, 33, 15, 32};  // Tus columnas originales

Keypad teclado = Keypad(makeKeymap(keys), pinesFilas, pinesCols, FILAS, COLUMNAS);

float tempActual = 0.0;
float T_ref = 35.0;        
float Kp = 50.0;          
float output = 0.0;        

// Variables para el ingreso de datos por teclado
bool modoConfig = false;
char tipoConfig = ' ';     
String bufferTeclado = "";

unsigned long tiempoAnterior = 0;
const long intervaloMedicion = 500; 

void setup() {
  Serial.begin(115200);

  // Inicializar Pantalla LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Iniciando Horno");
  delay(1500);
  lcd.clear();

  // Inicializar Sensor DS18B20
  sensors.begin();

  // Inicializar Servomotor 
  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2400);
  myServo.write(THETA_MIN);

  pinMode(RELAY_PELTIER, OUTPUT);
  pinMode(RELAY_VENT1, OUTPUT);
  pinMode(RELAY_VENT2, OUTPUT);
  pinMode(RELAY_VENT3, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(LED_AZUL, OUTPUT);

  digitalWrite(RELAY_PELTIER, LOW); 
  digitalWrite(RELAY_VENT1, LOW);   
  digitalWrite(RELAY_VENT2, LOW);   
  digitalWrite(RELAY_VENT3, LOW);   
  
  digitalWrite(LED_ROJO, LOW);
  digitalWrite(LED_AZUL, HIGH); 
  
  actualizarPantalla();
}

void loop() {
  // ==========================================
  // BLOQUE 1: LECTURA DEL TECLADO 
  // ==========================================
  char tecla = teclado.getKey();
  if (tecla) {
    procesarTeclado(tecla);
  }

  digitalWrite(RELAY_PELTIER, LOW);
  digitalWrite(RELAY_VENT1, LOW);
  digitalWrite(RELAY_VENT2, LOW); 
  digitalWrite(RELAY_VENT3, LOW); 

  unsigned long tiempoActual = millis();
  
  if (tiempoActual - tiempoAnterior >= intervaloMedicion) {
    tiempoAnterior = tiempoActual; 

    sensors.requestTemperatures(); 
    float lectura = sensors.getTempCByIndex(0);

    if (lectura != DEVICE_DISCONNECTED_C) {
      tempActual = lectura;
    }

    if (!modoConfig) {
   
      float error = T_ref - tempActual;

      output = Kp * error;

      if (output > 100.0) output = 100.0;
      if (output < 0.0) output = 0.0;

      int servoAngle = map((int)output, 0, 100, THETA_MIN, THETA_MAX);
      servoAngle = constrain(servoAngle, THETA_MIN, THETA_MAX);
      myServo.write(servoAngle);

      if (output > 2.0) {
        digitalWrite(LED_ROJO, HIGH);
      } else {
        digitalWrite(LED_ROJO, LOW);
      }
    }

    if (!modoConfig) {
      actualizarPantalla();
    }
  }
}

// ==========================================
// FUNCIÓN PARA GESTIONAR LAS TECLAS
// ==========================================
void procesarTeclado(char t) {
  if (t == 'A') {
    modoConfig = true;
    tipoConfig = 'A';
    bufferTeclado = "";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Set T_ref (SP):");
    lcd.setCursor(0, 1);
    lcd.print("_");
    return;
  }

  if (t == 'B') {
    modoConfig = true;
    tipoConfig = 'B';
    bufferTeclado = "";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Set Kp (Ganancia):");
    lcd.setCursor(0, 1);
    lcd.print("_");
    return;
  }

  if (modoConfig) {
    if ((t >= '0' && t <= '9') || t == '*') {
      if (bufferTeclado.length() < 5) {
        bufferTeclado += t;
        lcd.setCursor(0, 1);
        lcd.print(bufferTeclado + "   ");
      }
    } 
    else if (t == '#') { 
      float valorIngresado = bufferTeclado.toFloat();
      
      if (tipoConfig == 'A') { 
        if (valorIngresado >= 0 && valorIngresado <= 80) {
          T_ref = valorIngresado;
          lcd.clear();
          lcd.print("T_ref Actualiz!");
          delay(1000);
        } else {
          lcd.clear();
          lcd.print("Error: Invalido");
          delay(1200);
        }
      } 
      else if (tipoConfig == 'B') { 
        if (valorIngresado >= 0) {
          Kp = valorIngresado;
          lcd.clear();
          lcd.print("Kp Actualizado!");
          delay(1000);
        } else {
          lcd.clear();
          lcd.print("Error: Invalido");
          delay(1200);
        }
      }
      modoConfig = false;
      actualizarPantalla();
    } 
    else if (t == '*') {
      modoConfig = false;
      actualizarPantalla();
    }
  }
}

// ==========================================
// FUNCIÓN AUXILIAR: ACTUALIZAR PANTALLA LCD
// ==========================================
void actualizarPantalla() {
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(tempActual, 1);
  lcd.print("C SP:");
  lcd.print(T_ref, 1);

  lcd.setCursor(0, 1);
  lcd.print("P:");
  lcd.print((int)output);
  lcd.print("%  Kp:");
  lcd.print((int)Kp);
  lcd.print("   ");
}