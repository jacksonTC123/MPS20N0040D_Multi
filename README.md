# MPS20N0040D_Multi

[![Version](https://img.shields.io/badge/version-1.0.0-blue.svg)](https://github.com/jacksonTC123/MPS20N0040D_Multi/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Arduino%20%7C%20ESP32%20%7C%20STM32-lightgrey.svg)](https://www.arduino.cc/)

Librería ligera para Arduino y ESP32 que permite leer de **1 a 8 módulos de presión MPS20N0040D-S (con chip HX710B)** en paralelo, compartiendo un único pin de reloj (`SCK`), de forma **no bloqueante** y a **40 Hz**.

Diseñada originalmente para sistemas embebidos de robótica blanda bajo la filosofía de ingeniería frugal, resulta ideal para cualquier proyecto que necesite múltiples sensores de presión ahorrando pines y sin detener el bucle principal o tareas en tiempo real (FreeRTOS).

---

## Características principales

* **Ahorro de pines:** Todos los módulos comparten una sola línea `SCK` y solo requieren un pin digital independiente por cada salida `OUT`.
* **Lectura simultánea y no bloqueante:** Muestrea todos los canales en el mismo tren de pulsos únicamente cuando el dato está listo (`OUT == LOW`), evitando esperas activas (`while`) dentro de `loop()`.
* **Modo rápido a 40 Hz:** Envía 27 pulsos de reloj por lectura (24 bits de datos + 3 pulsos de configuración) para fijar el HX710B en su modo diferencial de 40 Hz en lugar de los 10 Hz por defecto.
* **Tara individual automática:** Compensa al arranque el *offset* propio de cada puente piezoresistivo en reposo (`0 kPa` relativos).
* **Presión manométrica o absoluta:** Permite obtener lecturas relativas (`0 kPa` al aire libre) o absolutas sumando la presión atmosférica local configurable.

---

## ¿Cómo funciona?

El módulo comercial rojo integra dos componentes: el sensor piezoresistivo **MPS20N0040D-S** (puente de Wheatstone) y el convertidor ADC de 24 bits **HX710B**.

1. **Verificación no bloqueante:** Al llamar a `medir()`, la librería comprueba si todos los pines `OUT` han bajado a `LOW`. Si alguno aún está convirtiendo, devuelve `false` de inmediato sin detener el programa.
2. **Adquisición en paralelo:** Cuando todos están listos, genera 24 pulsos sobre el pin `SCK` compartido y captura en paralelo el bit correspondiente de cada canal `OUT`, seguido de 3 pulsos extra (27 en total) para mantener la tasa de 40 Hz.
3. **Conversión física:** Extiende el signo de 24 a 32 bits y convierte las cuentas digitales a kilopascales (kPa):

$$P_{\text{manométrica}} = \frac{\text{raw}_i - \text{tara}_i}{S_P}$$

$$P_{\text{absoluta}} = P_{\text{manométrica}} + P_{\text{atm}}$$

---

## Nota de hardware: el problema de saturación de fábrica (y cómo solucionarlo)

Aunque el catálogo comercial del módulo MPS20N0040D-S promociona un rango de **0 a 40 kPa**, en la práctica **el módulo de fábrica suele saturar mucho antes** (alrededor de 10–15 kPa, dependiendo del *offset* de cada unidad).

### ¿Por qué ocurre esto?
El chip HX710B posee una ganancia interna fija de **128×** y un límite digital positivo de 24 bits con signo ($2^{23} - 1 = 8\,388\,607$ cuentas). La sensibilidad diferencial del puente del MPS20N0040D-S, sumada a su desbalance inicial de fabricación, excede el rango de entrada diferencial del HX710B antes de alcanzar los 40 kPa.

### Solución por hardware (resistencia de atenuación)
Para aprovechar el rango completo y extender la medición sin saturación hasta **~60 kPa**, se puede soldar una **resistencia de atenuación de $R_s = 1.5\text{ k}\Omega$** directamente entre los terminales diferenciales de salida del sensor (entradas `IN+` e `IN-` del HX710B, en paralelo al puente piezoresistivo).

| Configuración del módulo | Factor de escala ($S_P$) | Rango útil aproximado sin saturación |
| :--- | :--- | :--- |
| **De fábrica (sin modificar)** | Calibrar según unidad | ~0 a 15 kPa (satura antes de 40 kPa) |
| **Con resistencia $R_s = 1.5\text{ k}\Omega$** | `128668.0` cuentas/kPa *(por defecto)* | **0 a ~60 kPa** (margen teórico hasta ~63 kPa) |

> **Importante sobre el voltaje:** Aunque el módulo admite 3.3 V a 5 V en `VCC`, el pin `OUT` entrega el mismo nivel lógico de su alimentación. Si usas un **ESP32 / STM32** (cuyos pines no toleran 5 V), alimenta `VCC` estrictamente con **3.3 V**.

---

## Conexión eléctrica

```text
Microcontrolador               Módulos MPS20N0040D-S (1 a 8)
----------------               -----------------------------
   3.3V (o 5V)  -------------> VCC  (todos los módulos)
   GND          -------------> GND  (todos los módulos)
   PIN_SCK      -------------> SCK  (compartido entre todos)
   PIN_OUT[0]   <------------- OUT  (Sensor 1)
   PIN_OUT[1]   <------------- OUT  (Sensor 2)
   PIN_OUT[n-1] <------------- OUT  (Sensor n)
```

---

## Instalación

### Opción 1: Gestor de Bibliotecas de Arduino IDE
1. Abre **Arduino IDE** y ve a **Programa → Incluir Librería → Administrar Bibliotecas**.
2. Busca **`MPS20N0040D_Multi`** e instálala.

### Opción 2: Instalación manual (.ZIP)
1. Descarga este repositorio en **Code → Download ZIP**.
2. En Arduino IDE ve a **Programa → Incluir Librería → Añadir biblioteca .ZIP** y selecciona el archivo descargado.

---

## Uso rápido

```cpp
#include <MPS20N0040D_Multi.h>

const int N_SENSORES = 4;
const int PIN_OUT[N_SENSORES] = {5, 6, 7, 8};
const int PIN_SCK = 9;

MPS20N0040D_Multi sensores;
float p[N_SENSORES];

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Configuración básica (usa escala y P_atm por defecto)
  sensores.configurar(PIN_OUT, N_SENSORES, PIN_SCK);

  if (sensores.tarar()) {
    Serial.println("Tara OK");
  } else {
    Serial.println("Error al tarar: revisa conexiones OUT y SCK.");
  }
}

void loop() {
  // medir(p) devuelve presión manométrica (0 kPa en reposo)
  // medir(p, true) devuelve presión absoluta (P_gauge + P_atm)
  if (sensores.medir(p)) {
    for (int i = 0; i < N_SENSORES; i++) {
      Serial.print("P");
      Serial.print(i + 1);
      Serial.print(": ");
      Serial.print(p[i], 2);
      Serial.print(" kPa");
      if (i < N_SENSORES - 1) Serial.print(" | ");
    }
    Serial.println();
  }
}
```

---

## Cómo ajustar la librería a tu proyecto

### 1. Cambiar cantidad de sensores, escala o presión atmosférica
La función `configurar()` acepta dos parámetros opcionales al final (`escala` y `pAtm`):

```cpp
// Ejemplo: 2 sensores, escala personalizada y presión atmosférica de tu ciudad (ej. 81.23 kPa)
const int PINES[2] = {4, 5};
sensores.configurar(PINES, 2, 18, 128668.0f, 81.23f);
```

### 2. ¿Cómo calibrar tu propio factor de escala ($S_P$)?
Si usas el módulo **sin la resistencia de $1.5\text{ k}\Omega$** o con un valor de resistencia diferente, obtén tu propia escala en tres pasos:

1. Configura inicialmente con `escala = 1.0f` para que `medir()` te entregue las cuentas crudas ya taradas ($\text{raw} - \text{tara}$).
2. Aplica una presión conocida $P_{\text{ref}}$ (en kPa) usando un manómetro de referencia y anota la lectura promedio de cuentas ($\Delta\text{cuentas}$).
3. Calcula tu factor de escala y pásalo a `configurar()`:

$$S_P = \frac{\Delta\text{cuentas}}{P_{\text{ref}}}$$

---

## Referencia de la API

| Método | Descripción |
| :--- | :--- |
| `configurar(pinesOut, cant, sck, esc, pAtm)` | Inicializa los pines (`cant` de 1 a 8). Valores por defecto: `esc = 128668.0f` cuentas/kPa y `pAtm = 101.325f` kPa. |
| `tarar(muestras = 25)` | Descarta las 3 primeras lecturas (transición a 40 Hz) y promedia `muestras` en reposo para fijar el cero de cada sensor. Devuelve `false` si algún sensor no responde en 1 s. |
| `medir(p, absoluta = false)` | Lectura paralela no bloqueante. Si hay dato nuevo, escribe las presiones en kPa en el arreglo `p` y devuelve `true`. Con `absoluta = true` suma `pAtm`. |
| `obtenerTara(i)` | Devuelve el valor entero (`long`) de la tara calculada para el canal `i`. |

---

## Autor y licencia

Desarrollado por **Jason Cristopher Tarifa Calizaya** ([@jacksonTC123](https://github.com/jacksonTC123)).  
Distribuido bajo la licencia **MIT**. Consulta el archivo [LICENSE](LICENSE) para más información.
