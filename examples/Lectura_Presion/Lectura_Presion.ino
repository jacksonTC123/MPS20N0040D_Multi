/*
  Ejemplo: Lectura_Presion
  Libreria: MPS20N0040D_Multi

  Lee de 1 a 8 sensores de presion MPS20N0040D-S (HX710B) en paralelo
  compartiendo un unico pin SCK, de forma no bloqueante a 40 Hz.
*/

#include <MPS20N0040D_Multi.h>

// Cantidad de sensores y pines (ajustar segun tu placa)
const int N_SENSORES = 4;
const int PIN_OUT[N_SENSORES] = {5, 6, 7, 8};
const int PIN_SCK = 9;

// Calibracion (opcional)
const float ESCALA = 128668.0f; // cuentas/kPa (con atenuacion Rs = 1.5 kOhm)
const float P_ATM  = 101.325f;  // presion atmosferica local en kPa (nivel del mar)

MPS20N0040D_Multi sensores;
float p[N_SENSORES];

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Configurar pines, escala y presion atmosferica
  sensores.configurar(PIN_OUT, N_SENSORES, PIN_SCK, ESCALA, P_ATM);

  Serial.println("Tarando sensores en reposo...");
  if (sensores.tarar()) {
    Serial.println("Tara OK.");
  } else {
    Serial.println("Error al tarar: revisa conexiones OUT y SCK.");
  }
}

void loop() {
  // medir(p) -> presion manometrica (0 kPa en reposo)
  // medir(p, true) -> presion absoluta (P_gauge + P_ATM)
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