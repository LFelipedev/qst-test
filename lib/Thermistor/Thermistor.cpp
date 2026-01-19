/**************************************************************/
/*              max mayfield                                  */
/*              mm systems                                    */
/*                                                            */
/*  Biblioteca ajustada para:                                 */
/*  - Módulo NTC 10k                                          */
/*  - Média de N leituras ADC                                 */
/*  - Offset de calibração                                    */
/**************************************************************/

#include <Arduino.h>
#include "Thermistor.h"
#include <math.h>

/* ================= CONFIGURAÇÃO ================= */

#define NUM_SAMPLES 20      // 🔥 número de leituras para média
#define TEMP_OFFSET 8.5     // ajuste fino (calibração)

/* ================================================= */

Thermistor::Thermistor(int pin) {
  _pin = pin;
}

double Thermistor::getTemp() {

  long adcSum = 0;

  // ===== LEITURA MÚLTIPLA =====
  for (int i = 0; i < NUM_SAMPLES; i++) {
    adcSum += analogRead(_pin);
    delayMicroseconds(200); // pequeno delay para estabilidade
  }

  double RawADC = adcSum / (double)NUM_SAMPLES;

  // Proteção
  if (RawADC <= 0.0) return -273.15;

  // ===== CONVERSÃO PARA RESISTÊNCIA =====
  double Resistance = (10240000.0 / RawADC) - 10000.0;

  // ===== STEINHART-HART =====
  double lnR = log(Resistance);
  double TempK = 1.0 / (
      0.001129148 +
      (0.000234125 * lnR) +
      (0.0000000876741 * lnR * lnR * lnR)
  );

  // Kelvin → Celsius
  double TempC = TempK - 273.15;

  // ===== CALIBRAÇÃO =====
  TempC -= TEMP_OFFSET;

  return TempC;
}
