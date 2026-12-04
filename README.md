# 🌡️ Controlador Proporcional de Temperatura con ESP32, Keypad 4×4, LCD I2C, DS18B20 y Servomotor

---

## 📋 Descripción

En esta práctica se desarrolla un sistema embebido de **control proporcional ($P$)** de temperatura en lazo cerrado basado en **ESP32**, diseñado para regular la temperatura de un horno o cámara térmica mediante la modulación angular de una compuerta o válvula accionada por un **servomotor** (`20°` a `180°`).

El sistema adquiere la temperatura interna mediante un sensor digital **DS18B20** (*OneWire* en `GPIO 25`), calcula en tiempo real la señal de error ($e = T_{\text{ref}} - T_{\text{actual}}$) y la acción de control proporcional ($P_{\text{out}} = K_p \cdot e$, saturada entre `0%` y `100%`), y posiciona el servomotor en el `GPIO 26`. Además, mantiene activa la etapa de enfriamiento y recirculación de aire mediante **4 módulos de relevadores** (celda Peltier y 3 ventiladores), permite ajustar tanto la temperatura de referencia (`T_ref`) como la ganancia proporcional (`Kp`) desde un **teclado matricial 4×4**, y despliega todas las variables en una **pantalla LCD 16×2 I2C**.

La práctica integra:
- 🌡️ Adquisición digital de temperatura mediante sensor **DS18B20** (*OneWire*).
- 📐 Algoritmo de **Control Proporcional ($P$)** con cálculo de error, ganancia ajustable ($K_p$) y saturación (`0%–100%`).
- ⚙️ Actuación continua mediante **Servomotor** (`PWM` a `50 Hz`, rango `20°`–`180°`).
- ⌨️ Interfaz de ingreso numérico mediante **Keypad matricial 4×4** (`Keypad.h`) para configurar `T_ref` (`A`) y `Kp` (`B`).
- 🔌 Control de potencia mediante **4 módulos de relevadores** (*Active-Low*) para celda Peltier y ventiladores de disipación/convección.
- 💡 Señalización visual mediante **LED Rojo** (demanda de potencia activa) y **LED Azul** (sistema de enfriamiento energizado).
- 📟 Visualización de telemetría (`T`, `SP`, `P%`, `Kp`) en **LCD 16×2 I2C**.
- ⏱️ Ejecución periódica no bloqueante cada `500 ms` mediante `millis()`.
- 🧪 Simulación mediante **Wokwi**.

---

## 🎯 Objetivo

Implementar un lazo de control proporcional de temperatura utilizando un **ESP32**, un sensor **DS18B20**, un **servomotor**, un **teclado matricial 4×4**, una pantalla **LCD 16×2 I2C** y un banco de relevadores, comprendiendo la diferencia entre el control todo/nada (*On-Off*) y el control proporcional continuo.

Al finalizar la práctica, el estudiante será capaz de:
1. Implementar la ecuación de control proporcional $u(t) = K_p \cdot (T_{\text{ref}} - T_{\text{actual}})$ con límites de saturación (`0%` a `100%`).
2. Traducir el porcentaje de salida del controlador hacia un ángulo de apertura en un **servomotor** (`THETA_MIN = 20°` a `THETA_MAX = 180°`).
3. Configurar un **teclado matricial 4×4** y una pantalla **LCD 16×2 I2C** para modificar en línea el *Setpoint* (`T_ref`) y la ganancia (`Kp`).
4. Adquirir temperatura digital mediante el bus **OneWire** (`DS18B20` en `GPIO 25`) cada `500 ms` sin bloquear el escaneo del teclado.
5. Coordinar relevadores (*Active-Low*) para la operación continua de la celda Peltier y los ventiladores de disipación y circulación interna.

---

## 🧰 Material requerido

### Hardware

| Componente | Especificación | Cantidad |
| :--- | :--- | :---: |
| **ESP32 DevKit** | Módulo ESP32-WROOM-32 (38 pines) | 1 |
| **Sensor de Temperatura** | DS18B20 digital (Protocolo OneWire) | 1 |
| **Resistencia Pull-Up** | 4.7 kΩ (4700 Ω) para línea de datos `DQ` del DS18B20 | 1 |
| **Servomotor** | Estándar / Micro servo SG90 / MG996R (`50 Hz`, `500–2400 µs`) | 1 |
| **Teclado Matricial** | Keypad de membrana 4×4 (`0–9`, `A–D`, `*`, `#`) | 1 |
| **Pantalla LCD 16×2** | Con módulo adaptador I2C (Dirección `0x27`) | 1 |
| **Módulos de Relevador** | 1 canal / banco de 4 canales (5 V, disparo *Active-Low*) | 4 |
| **Actuadores Térmicos / Aire** | 1 Celda Peltier (12 V) + 3 Ventiladores (1 disipador + 2 internos) | 4 |
| **LEDs Indicadores** | 1 LED Rojo (Salida $P > 2\%$) y 1 LED Azul (Enfriamiento activo) | 2 |
| **Resistencias Limitadoras** | 1 kΩ (1000 Ω) para protección de los LEDs | 2 |
| **Protoboard** | Tablero de pruebas | 2 |
| **Cables Dupont** | Macho-Macho / Macho-Hembra | Varios |

---

## 🔌 Diagrama de conexión

### 🌡️ Sensor DS18B20 y ⚙️ Servomotor

El sensor **DS18B20** se conecta al **GPIO 25** con una resistencia *pull-up* de **4.7 kΩ** hacia **3.3 V**, mientras que el **servomotor** recibe su señal PWM desde el **GPIO 26** (reemplazando al antiguo relé del foco calefactor):

| Componente | Pin | Conexión | Observación |
| :--- | :---: | :--- | :--- |
| **DS18B20** | `VCC` | **3.3 V** | Alimentación del sensor |
| **DS18B20** | `DQ` | **GPIO 25** | Bus OneWire con resistencia *pull-up* de **4.7 kΩ** a 3.3 V |
| **DS18B20** | `GND` | **GND** | Tierra común |
| **Servomotor** | `PWM` | **GPIO 26** | Señal PWM `50 Hz` (`20°` a `180°`) |
| **Servomotor** | `V+` | **5 V** | Alimentación positiva |
| **Servomotor** | `GND` | **GND** | Referencia de tierra |

### ⌨️ Teclado Matricial 4×4 (`Keypad`)

Se asignan 8 pines GPIO libres del ESP32 (utilizando el **GPIO 33** en la columna `C2` en lugar del GPIO 2):

| Pin Keypad | Tipo | Conexión ESP32 | Teclas asociadas |
| :--- | :---: | :---: | :--- |
| **R1** | Fila 1 | **GPIO 23** | `1`, `2`, `3`, `A` (Configurar `T_ref` / *Setpoint*) |
| **R2** | Fila 2 | **GPIO 19** | `4`, `5`, `6`, `B` (Configurar ganancia `Kp`) |
| **R3** | Fila 3 | **GPIO 18** | `7`, `8`, `9`, `C` |
| **R4** | Fila 4 | **GPIO 5** | `*` (Cancelar / punto), `0`, `#` (Confirmar), `D` |
| **C1** | Columna 1 | **GPIO 4** | `1`, `4`, `7`, `*` |
| **C2** | Columna 2 | **GPIO 33** | `2`, `5`, `8`, `0` |
| **C3** | Columna 3 | **GPIO 15** | `3`, `6`, `9`, `#` |
| **C4** | Columna 4 | **GPIO 32** | `A`, `B`, `C`, `D` |

### 📟 Pantalla LCD 16×2 I2C, 🔌 Relevadores y 💡 LEDs

| Componente / Módulo | Pin ESP32 | Función / Carga | Lógica |
| :--- | :---: | :--- | :--- |
| **LCD I2C (`SDA` / `SCL`)** | **GPIO 21 / 22** | Bus I2C (`VCC` a 5 V, `GND` a GND) | Dirección `0x27` |
| **Relé 2 (`RELAY_PELTIER`)** | **GPIO 27** | Celda Peltier | `LOW` = Encendido |
| **Relé 3 (`RELAY_VENT1`)** | **GPIO 14** | Ventilador Disipador de la Peltier | `LOW` = Encendido |
| **Relé 4 (`RELAY_VENT2`)** | **GPIO 12** | Ventilador Interno 1 | `LOW` = Encendido |
| **Relé 5 (`RELAY_VENT3`)** | **GPIO 13** | Ventilador Interno 2 | `LOW` = Encendido |
| **LED_ROJO** | **GPIO 16** | LED Rojo + R **1 kΩ** a GND | `HIGH` cuando `output > 2.0%` |
| **LED_AZUL** | **GPIO 17** | LED Azul + R **1 kΩ** a GND | `HIGH` (Enfriamiento activo) |

---

## 🔗 Conexión completa

```text
                                      ESP32
                             ┌─────────────────────┐
                             │                     │
  DS18B20 DQ ───[4.7kΩ]─────►┤ GPIO 25             │
                             │                     │
  Keypad R1..R4 ────────────►┤ GPIO 23, 19, 18, 5  │
  Keypad C1..C4 ────────────►┤ GPIO 4, 33, 15, 32  │
                             │                     │
  LED Rojo (P > 2%) ◄─[1kΩ]──┤ GPIO 16     GPIO 21 ├────────► LCD SDA
  LED Azul (Cool)   ◄─[1kΩ]──┤ GPIO 17     GPIO 22 ├────────► LCD SCL
                             │                     │
  Servomotor (PWM) ◄─────────┤ GPIO 26             │
  Relé Peltier ◄─────────────┤ GPIO 27             │
  Relé Vent Disipador ◄──────┤ GPIO 14             │
  Relé Vent Interno 1 ◄──────┤ GPIO 12             │
  Relé Vent Interno 2 ◄──────┤ GPIO 13             │
                             │                     │
  3.3V (Sensor) ◄────────────┤ 3V3             GND ├────────► Tierra Común
                             └─────────────────────┘
```

---

## 📚 Librerías

### PlatformIO (`platformio.ini`)

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    paulstoffregen/OneWire
    milesburton/DallasTemperature
    marcoschwartz/LiquidCrystal_I2C
    chris--a/Keypad
    madhephaestus/ESP32Servo
```

---

## 💻 Código

Archivo: `src/main.cpp`

```cpp
#include <Arduino.h>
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

byte pinesFilas[FILAS] = {23, 19, 18, 5};    // Filas del teclado
byte pinesCols[COLUMNAS] = {4, 33, 15, 32};  // Columnas del teclado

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
```

---

## 🖥️ Resultado esperado

### Pantalla LCD 16×2

**1. Operación en Régimen Proporcional:**
Muestra en la fila superior la temperatura actual (`T`) y el punto de consigna (`SP`), y en la fila inferior el porcentaje de salida del controlador (`P%`) junto con la ganancia proporcional (`Kp`):

```text
┌────────────────┐
│T:34.2C SP:35.0 │
│P:40%  Kp:50    │
└────────────────┘
```

**2. Configuración por Teclado Matricial:**
- Presionar **`A`**: Permite ingresar la temperatura de referencia `T_ref` (`0` a `80 °C`) y confirmar con **`#`**.
- Presionar **`B`**: Permite ingresar la ganancia proporcional `Kp` ($\ge 0$) y confirmar con **`#`**.

### Respuesta Proporcional del Servomotor ($K_p = 50$, $T_{\text{ref}} = 35.0\text{ }^\circ\text{C}$)

| Temperatura Actual ($T$) | Error ($e = T_{\text{ref}} - T$) | Salida Calculada ($P_{\text{out}}$) | Ángulo del Servomotor ($\theta$) | LED Rojo |
| :---: | :---: | :---: | :---: | :---: |
| $\le 33.0\text{ }^\circ\text{C}$ | $\ge +2.0\text{ }^\circ\text{C}$ | `100%` (Saturado) | `180°` (`THETA_MAX`) | **ON** |
| $34.0\text{ }^\circ\text{C}$ | $+1.0\text{ }^\circ\text{C}$ | `50%` | `100°` | **ON** |
| $34.5\text{ }^\circ\text{C}$ | $+0.5\text{ }^\circ\text{C}$ | `25%` | `60°` | **ON** |
| $\ge 35.0\text{ }^\circ\text{C}$ | $\le 0.0\text{ }^\circ\text{C}$ | `0%` (Saturado) | `20°` (`THETA_MIN`) | OFF |

---

## 🧪 Simulación en Wokwi

La práctica puede simularse utilizando los siguientes componentes en Wokwi:
- `board-esp32-devkit-c-v4`
- `wokwi-servo`
- `wokwi-membrane-keypad`
- `wokwi-ds18b20`
- `wokwi-lcd1602` (`pins: "i2c"`)
- `wokwi-relay-module` (x4)
- `wokwi-led` (x2: rojo y azul)
- `wokwi-resistor` (x3: 4700 Ω para DS18B20, 1000 Ω x2 para LEDs)
- `wokwi-breadboard` (x2)

### Estructura de archivos recomendada

```text
controlador-proporcional-temperatura-esp32/
│
├── include/
├── lib/
├── src/
│   └── main.cpp
├── diagram.json
├── platformio.ini
└── README.md
```

### Archivo `diagram.json` (Wokwi)

```json
{
  "version": 1,
  "author": "Uri Shaked",
  "editor": "wokwi",
  "parts": [
    {
      "type": "wokwi-breadboard",
      "id": "bb1",
      "top": -145.8,
      "left": -53.2,
      "rotate": 270,
      "attrs": {}
    },
    {
      "type": "wokwi-breadboard",
      "id": "bb2",
      "top": -145.8,
      "left": -254.8,
      "rotate": 270,
      "attrs": {}
    },
    { "type": "board-esp32-devkit-c-v4", "id": "esp", "top": 57.6, "left": 120.04, "attrs": {} },
    {
      "type": "wokwi-resistor",
      "id": "r1",
      "top": -24.85,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r2",
      "top": -44.05,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-lcd1602",
      "id": "lcd1",
      "top": -118.4,
      "left": 399.2,
      "attrs": { "pins": "i2c" }
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay2",
      "top": 447.8,
      "left": -83.6,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay3",
      "top": 447.8,
      "left": -150.8,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay4",
      "top": 447.8,
      "left": -218,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay5",
      "top": 447.8,
      "left": -285.2,
      "rotate": 90,
      "attrs": {}
    },
    { "type": "wokwi-gnd", "id": "gnd2", "top": 0, "left": -135, "attrs": {} },
    {
      "type": "wokwi-ds18b20",
      "id": "temp1",
      "top": 162.07,
      "left": 455.28,
      "attrs": { "temperature": "82.8" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r3",
      "top": 157.55,
      "left": 38.4,
      "attrs": { "value": "4700" }
    },
    {
      "type": "wokwi-led",
      "id": "led1",
      "top": -90,
      "left": -101.4,
      "attrs": { "color": "red", "flip": "" }
    },
    {
      "type": "wokwi-led",
      "id": "led2",
      "top": -42,
      "left": -91.8,
      "attrs": { "color": "blue", "flip": "" }
    },
    { "type": "wokwi-membrane-keypad", "id": "keypad1", "top": 36.4, "left": 495.2, "attrs": {} },
    { "type": "wokwi-servo", "id": "servo1", "top": 526, "left": 172.8, "attrs": {} }
  ],
  "connections": [
    [ "esp:TX", "$serialMonitor:RX", "", [] ],
    [ "esp:RX", "$serialMonitor:TX", "", [] ],
    [ "esp:5V", "bb2:tp.1", "red", [ "h-143.85" ] ],
    [ "relay2:VCC", "bb2:tp.4", "red", [ "v-105.6", "h-67.2", "v-96", "h9.6" ] ],
    [ "relay2:GND", "bb2:tn.5", "black", [ "v-96", "h-66.8", "v-115.2" ] ],
    [ "relay3:VCC", "bb2:tp.6", "red", [ "v-86.4", "h-19.2", "v-134.4" ] ],
    [ "relay3:GND", "bb2:tn.7", "black", [ "v-76.8", "h-18.8", "v-163.2" ] ],
    [ "relay4:VCC", "bb2:tp.8", "red", [ "v0" ] ],
    [ "relay4:GND", "bb2:tn.9", "black", [ "v-259.2", "h0.4" ] ],
    [ "relay5:VCC", "bb2:tp.10", "red", [ "v0" ] ],
    [ "relay5:GND", "bb2:tn.11", "black", [ "v-288", "h0.4" ] ],
    [ "relay2:IN", "bb2:9b.h", "blue", [ "v-86.4", "h134.6" ] ],
    [ "relay3:IN", "bb2:8b.g", "green", [ "v-67.2", "h192.2", "v-9.6" ] ],
    [ "relay4:IN", "bb2:7b.f", "gold", [ "v-57.6", "h230.6", "v-153.6" ] ],
    [ "relay5:IN", "bb2:5b.f", "orange", [ "v-48", "h307.4" ] ],
    [ "lcd1:GND", "bb2:tn.30", "black", [ "v0" ] ],
    [ "esp:GND.1", "bb2:tn.1", "black", [ "h-124.65", "v28.8" ] ],
    [ "led2:A", "bb2:30t.a", "green", [ "v0", "h28.4", "v-19.2" ] ],
    [ "led1:A", "bb2:32t.b", "green", [ "v9.6", "h28.4" ] ],
    [ "led1:C", "gnd2:GND", "green", [ "v0", "h-38.4" ] ],
    [ "led2:C", "gnd2:GND", "green", [ "v0" ] ],
    [ "lcd1:SDA", "bb1:14t.e", "green", [ "h-67.2", "v0.2" ] ],
    [ "lcd1:SCL", "bb1:17t.e", "green", [ "h-124.8", "v0.3" ] ],
    [ "esp:3V3", "bb1:bp.17", "red", [ "h-9.45", "v-29.6" ] ],
    [ "esp:GND.3", "bb1:bn.10", "black", [ "h0" ] ],
    [ "temp1:GND", "bb1:bn.2", "black", [ "v0" ] ],
    [ "temp1:VCC", "bb1:bp.1", "red", [ "v38.4", "h-124.8" ] ],
    [ "temp1:DQ", "bb2:11b.h", "orange", [ "v-163.2", "h-19.2" ] ],
    [ "r3:1", "bb1:bp.19", "red", [ "v0" ] ],
    [ "keypad1:R1", "bb1:18t.e", "green", [ "v9.6", "h-278.4", "v-288", "h76.8" ] ],
    [ "keypad1:R2", "bb1:12t.e", "green", [ "v19.2", "h-298", "v-240", "h-28.8" ] ],
    [ "keypad1:R3", "bb1:11t.e", "green", [ "v28.8", "h-317.1", "v-9.6" ] ],
    [ "keypad1:R4", "bb1:10t.e", "green", [ "v38.4", "h-336.2", "v-9.6" ] ],
    [ "keypad1:C1", "bb1:7t.e", "green", [ "v48", "h-355.3", "v-9.6" ] ],
    [ "keypad1:C2", "bb1:5t.e", "green", [ "v57.6", "h-374.4", "v-211.2" ] ],
    [ "keypad1:C3", "bb1:4t.e", "green", [ "v67.2", "h-0.15" ] ],
    [
      "keypad1:C4",
      "bb2:13b.f",
      "green",
      [ "v76.8", "h-451.5", "v-115.2", "h0", "v-307.2", "h-134.4", "v115.2" ]
    ],
    [ "bb2:30b.j", "bb1:8t.b", "green", [ "h0" ] ],
    [ "bb2:32b.j", "bb1:9t.c", "green", [ "h0" ] ],
    [ "lcd1:VCC", "bb2:tp.29", "red", [ "h0" ] ],
    [ "esp:0", "bb1:6t.a", "", [ "$bb" ] ],
    [ "esp:2", "bb1:5t.a", "", [ "$bb" ] ],
    [ "esp:4", "bb1:7t.a", "", [ "$bb" ] ],
    [ "esp:5", "bb1:10t.a", "", [ "$bb" ] ],
    [ "esp:15", "bb1:4t.a", "", [ "$bb" ] ],
    [ "esp:16", "bb1:8t.a", "", [ "$bb" ] ],
    [ "esp:17", "bb1:9t.a", "", [ "$bb" ] ],
    [ "esp:18", "bb1:11t.a", "", [ "$bb" ] ],
    [ "esp:19", "bb1:12t.a", "", [ "$bb" ] ],
    [ "esp:21", "bb1:14t.a", "", [ "$bb" ] ],
    [ "esp:22", "bb1:17t.a", "", [ "$bb" ] ],
    [ "esp:23", "bb1:18t.a", "", [ "$bb" ] ],
    [ "esp:GND.2", "bb1:19t.a", "", [ "$bb" ] ],
    [ "esp:TX", "bb1:16t.a", "", [ "$bb" ] ],
    [ "esp:RX", "bb1:15t.a", "", [ "$bb" ] ],
    [ "esp:GND.3", "bb1:13t.a", "", [ "$bb" ] ],
    [ "esp:D1", "bb1:3t.a", "", [ "$bb" ] ],
    [ "esp:D0", "bb1:2t.a", "", [ "$bb" ] ],
    [ "esp:CLK", "bb1:1t.a", "", [ "$bb" ] ],
    [ "esp:12", "bb2:7b.j", "", [ "$bb" ] ],
    [ "esp:13", "bb2:5b.j", "", [ "$bb" ] ],
    [ "esp:14", "bb2:8b.j", "", [ "$bb" ] ],
    [ "esp:25", "bb2:11b.j", "", [ "$bb" ] ],
    [ "esp:26", "bb2:10b.j", "", [ "$bb" ] ],
    [ "esp:27", "bb2:9b.j", "", [ "$bb" ] ],
    [ "esp:32", "bb2:13b.j", "", [ "$bb" ] ],
    [ "esp:33", "bb2:12b.j", "", [ "$bb" ] ],
    [ "esp:34", "bb2:15b.j", "", [ "$bb" ] ],
    [ "esp:35", "bb2:14b.j", "", [ "$bb" ] ],
    [ "esp:3V3", "bb2:19b.j", "", [ "$bb" ] ],
    [ "esp:EN", "bb2:18b.j", "", [ "$bb" ] ],
    [ "esp:VP", "bb2:17b.j", "", [ "$bb" ] ],
    [ "esp:VN", "bb2:16b.j", "", [ "$bb" ] ],
    [ "esp:GND.1", "bb2:6b.j", "", [ "$bb" ] ],
    [ "esp:D2", "bb2:4b.j", "", [ "$bb" ] ],
    [ "esp:D3", "bb2:3b.j", "", [ "$bb" ] ],
    [ "esp:CMD", "bb2:2b.j", "", [ "$bb" ] ],
    [ "esp:5V", "bb2:1b.j", "", [ "$bb" ] ],
    [ "r1:1", "bb2:30t.c", "", [ "$bb" ] ],
    [ "r1:2", "bb2:30b.g", "", [ "$bb" ] ],
    [ "r2:1", "bb2:32t.c", "", [ "$bb" ] ],
    [ "r2:2", "bb2:32b.g", "", [ "$bb" ] ],
    [ "r3:1", "bb2:11t.c", "", [ "$bb" ] ],
    [ "r3:2", "bb2:11b.g", "", [ "$bb" ] ],
    [ "bb2:10b.i", "servo1:PWM", "violet", [ "h0", "v422.4" ] ],
    [
      "servo1:V+",
      "bb2:tp.2",
      "red",
      [ "h-67.2", "v-211.1", "h-76.8", "v-86.4", "h-67.2", "v-67.2" ]
    ],
    [
      "bb2:tn.3",
      "servo1:GND",
      "black",
      [ "h-48.1", "v77.6", "h76.8", "v86.4", "h76.8", "v192" ]
    ]
  ],
  "dependencies": {}
}
```

---

## ⚠️ Problemas frecuentes

| Problema | Causa probable | Posible solución |
| :--- | :--- | :--- |
| **El servomotor se queda fijo en `20°` o `180°` todo el tiempo** | Ganancia `Kp` demasiado alta (banda proporcional muy estrecha) | Reducir `Kp` mediante la tecla **`B`** (por ejemplo, `Kp = 10` amplía la banda proporcional a `10 °C`). |
| **La tecla `*` escribe un carácter en lugar de cancelar** | Orden de evaluación en `procesarTeclado()` (`t == '*'` dentro del `if` de dígitos) | Separar el manejo de `*` para cancelar inmediatamente y usar otra tecla (como `D`) si se desea punto decimal. |
| **Desajuste entre código y cableado de columna `C2` en Wokwi** | Código asignado a `GPIO 33` mientras el cableado en `diagram.json` conecta a `bb1:5t.e` (`GPIO 2`) | Verificar en el montaje físico que la columna `C2` del teclado coincida con `pinesCols[1]` (`GPIO 33`). |
| **Caída de tensión al mover el servomotor con los 4 relés encendidos** | Consumo simultáneo excesivo en la línea `5 V` del ESP32 | Alimentar el servomotor y el banco de relevadores desde una fuente externa regulada de **5 V / 2 A** compartiendo `GND`. |
| **Existe un error estacionario permanente ($T_{\text{actual}} < T_{\text{ref}}$)** | Característica inherente del control puramente proporcional ($P$) | Incrementar ligeramente `Kp` o incorporar acción integral ($PI$) para eliminar el *offset* en estado estable. |

---

## 🧠 Conceptos aprendidos

### 1. Ley de Control Proporcional ($P$) y Banda Proporcional
A diferencia del control *On-Off* (donde la salida solo toma valores de `0%` o `100%`), el controlador proporcional calcula una acción continua proporcional al error instantáneo:

$$e(t) = T_{\text{ref}} - T_{\text{actual}}$$

$$P_{\text{out}}(t) = \text{constrain}\big(K_p \cdot e(t),\ 0,\ 100\big)$$

El ángulo final aplicado al actuador (compuerta/válvula del horno) se mapea linealmente dentro de sus límites mecánicos:

$$\theta = \text{map}\big(P_{\text{out}},\ 0,\ 100,\ 20^\circ,\ 180^\circ\big)$$

```text
Ángulo Servo (θ)
  180° ┼───────┐  (P_out = 100% : Saturación superior)
       │        \
       │         \   Banda Proporcional (BP = 100 / Kp)
       │          \
   20° ┼───────────┴──────────────► Temperatura (°C)
                 T_ref (SP)
```

### 2. Efecto de la Ganancia $K_p$
- **Valores altos de $K_p$:** Respuesta rápida ante cambios de temperatura, pero banda proporcional estrecha (el sistema se comporta casi como un controlador *On-Off* y puede oscilar).
- **Valores bajos de $K_p$:** Acción suave sobre el servomotor sin oscilaciones bruscas, pero presenta un mayor **error en estado estable (*offset*)** respecto a $T_{\text{ref}}$.

---

## 📊 Flujo del programa

```text
               INICIO
                 │
                 ▼
  Inicializar Serial, LCD I2C y DS18B20 (GPIO 25)
                 │
                 ▼
  Inicializar Servo (GPIO 26 en 20°) y Activar 4 Relés
                 │
                 ▼
  ┌──────► Leer Teclado Matricial (teclado.getKey())
  │              │
  │         ¿Tecla pulsada? ── SÍ ──► Procesar A (T_ref) / B (Kp) / 0-9 / #
  │              │                    (Activa modoConfig y valida entrada)
  │             NO
  │              │
  │              ▼
  │     ¿Pasaron 500 ms (millis)? ─── NO ──┐
  │              │                         │
  │             SÍ                         │
  │              │                         │
  │              ▼                         │
  │    Leer DS18B20 (OneWire)              │
  │              │                         │
  │              ▼                         │
  │     ¿modoConfig == false? ─────── NO ──┤
  │              │                         │
  │             SÍ                         │
  │              │                         │
  │              ▼                         │
  │    Calcular Error: e = T_ref - T       │
  │    Calcular Salida: P = Kp * e [0..100]│
  │              │                         │
  │              ▼                         │
  │    Mapear y Mover Servo (20° a 180°)   │
  │    Actualizar LED Rojo (P > 2.0%)      │
  │              │                         │
  │              ▼                         │
  │     Actualizar Pantalla LCD            │
  │              │                         │
  └──────────────┴─────────────────────────┘
```

---

## 📝 Actividad para el estudiante

Modifique el programa y el circuito para perfeccionar la respuesta dinámica y la precisión en estado estable del controlador:

### Nivel 1 — Básico
1. Corregir la lógica de cancelación en `procesarTeclado()` para que la tecla **`*`** cancele la edición inmediatamente, y asignar la tecla **`D`** para ingresar el punto decimal (`.`) en `T_ref` y `Kp`.
2. Imprimir en el **Monitor Serial** cada `500 ms` la trama de datos (`Tiempo,T_ref,T_actual,Error,Salida_%,Angulo_Servo`) para analizar la curva de respuesta en el *Serial Plotter*.

### Nivel 2 — Intermedio
1. Agregar un término de **sesgo (*Bias* o $u_0$)** en la ecuación de control ($P_{\text{out}} = K_p \cdot e + u_0$) para compensar las pérdidas térmicas del recinto y reducir el error estacionario cuando $T_{\text{actual}} \approx T_{\text{ref}}$.
2. Modificar el control de los relevadores para que la **celda Peltier** (`GPIO 27`) entre en operación únicamente cuando la temperatura supere el punto de referencia ($T_{\text{actual}} > T_{\text{ref}} + 0.5\text{ }^\circ\text{C}$), ahorrando energía durante la fase de calentamiento.

### Nivel 3 — Integración
1. Evolucionar el controlador proporcional ($P$) hacia un **Controlador PID completo** ($u(t) = K_p e(t) + K_i \int e(t)dt + K_d \frac{de(t)}{dt}$) con técnica *anti-windup*, permitiendo sintonizar $K_p$, $K_i$ y $K_d$ mediante las teclas `B`, `C` y `D` del teclado matricial.
2. Almacenar los parámetros sintonizados (`T_ref`, `Kp`, `Ki`, `Kd`) en la memoria flash del ESP32 mediante `Preferences.h`.

---

## 📈 Extensión: Control clásico y modulación continua en procesos térmicos

A partir de esta arquitectura de lazo cerrado con actuador proporcional (`Servomotor`), el sistema establece las bases para el control regulatorio industrial:

```text
  Keypad 4×4 (T_ref, Kp) ──► [ Sumador ] ──► Controlador P ──► Servomotor (20°–180°) ──► Planta Térmica
                                 ▲                                                            │
                                 └────────────────── Sensor DS18B20 (OneWire) ◄───────────────┘
```

---

## 📌 Competencias desarrolladas

- Implementación de algoritmos de **Control Proporcional ($P$)** en tiempo discreto sobre microcontroladores ESP32.
- Mapeo de variables de control continuo hacia actuadores angulares (**Servomotores PWM**).
- Desarrollo de interfaces de parametrización en tiempo real mediante **Keypad matricial 4×4** y **LCD 16×2 I2C**.
- Adquisición digital de temperatura mediante el bus **OneWire** (`DS18B20`) y gestión de temporización no bloqueante con `millis()`.
- Integración electromecánica y simulación de sistemas en lazo cerrado mediante **Wokwi**.

---

## 👨‍💻 Autores

**Ángel de Jesús Alaniz Guerrero**  
**Astrid Atzin Vargas Torres**  
**Edgar Antonio Ramirez Torres**  

Sistemas Embebidos — ESP32  
Práctica orientada al desarrollo de sistemas embebidos para instrumentación, control automático y regulación de procesos térmicos.
````[cite: 7]
