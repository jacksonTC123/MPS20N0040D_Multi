#include "MPS20N0040D_Multi.h"

void MPS20N0040D_Multi::configurar(const int* pinesOut, int cant, int sck,
                                   float esc, float pAtm) {
  n      = (cant > MAX_CANALES) ? MAX_CANALES : cant;
  pinSck = sck;
  escala = esc;
  patm   = pAtm;

  pinMode(pinSck, OUTPUT);
  digitalWrite(pinSck, LOW);
  for (int i = 0; i < n; i++) {
    pinOut[i] = pinesOut[i];
    pinMode(pinOut[i], INPUT);
    tara[i] = 0;
  }
  delay(100);
}

bool MPS20N0040D_Multi::tarar(int muestras) {
  float aux[MAX_CANALES];
  int64_t suma[MAX_CANALES] = {0};

  // 3 lecturas de descarte (pasa a 40 Hz) + promedio en reposo
  for (int k = 0; k < muestras + 3; k++) {
    unsigned long t0 = millis();
    while (!medir(aux)) {
      if (millis() - t0 > 1000) return false;
      delay(1);
    }
    if (k >= 3)
      for (int i = 0; i < n; i++) suma[i] += raw[i];
  }

  for (int i = 0; i < n; i++) tara[i] = (long)(suma[i] / muestras);
  return true;
}

bool MPS20N0040D_Multi::medir(float* p, bool absoluta) {
  for (int i = 0; i < n; i++)
    if (digitalRead(pinOut[i])) return false;

  for (int i = 0; i < n; i++) raw[i] = 0;

  // 24 bits de datos + 3 pulsos extra (27 en total -> 40 Hz)
  for (int b = 0; b < 27; b++) {
    digitalWrite(pinSck, HIGH);
    delayMicroseconds(1);
    if (b < 24)
      for (int i = 0; i < n; i++) raw[i] = (raw[i] << 1) | digitalRead(pinOut[i]);
    digitalWrite(pinSck, LOW);
    delayMicroseconds(1);
  }

  for (int i = 0; i < n; i++) {
    if (raw[i] & 0x800000) raw[i] |= 0xFF000000;
    p[i] = (float)(raw[i] - tara[i]) / escala;
    if (absoluta) p[i] += patm;
  }
  return true;
}