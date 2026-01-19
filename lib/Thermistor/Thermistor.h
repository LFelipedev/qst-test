#ifndef THERMISTOR_H
#define THERMISTOR_H

#include <Arduino.h>

class Thermistor {
  public:
    Thermistor(int pin);
    double getTemp();

  private:
    int _pin;
};

#endif
