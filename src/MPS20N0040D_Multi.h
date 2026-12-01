#ifndef MPS20N0040D_MULTI_H
#define MPS20N0040D_MULTI_H

#include <Arduino.h>

class MPS20N0040D_Multi {
  public:
    void configurar(const int* pinesOut, int cant, int sck,
                    float esc = 128668.0f, float pAtm = 101.325f);
    bool tarar(int muestras = 25);
    bool medir(float* p, bool absoluta = false);
    long obtenerTara(int i) { return tara[i]; }

  private:
    static const int MAX_CANALES = 8;
    int pinOut[MAX_CANALES];
    int pinSck = -1;
    int n = 0;
    float escala = 128668.0f;
    float patm   = 101.325f;
    long tara[MAX_CANALES] = {0};
    long raw[MAX_CANALES]  = {0};
};

#endif