#ifndef CONFIG_H
#define CONFIG_H

//Framework Arduino
#include <Arduino.h>

//Biblioteca para utilizar o termopar
//#include <max6675.h>

//Biblioteca para utilizar o thermistor
#include <Thermistor.h>

//Bibliotecas para o DIsplay
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

//Bibliotecas para o RTOS
#include "Arduino_FreeRTOS.h"
#include "task.h"
#include "semphr.h"

//Pinout do Projeto
//#define SO_PIN 8
//#define CS_PIN 9
//#define SCK_PIN 10

//#define lm35 A0
#define peltier 3
#define set_button 11 
#define potenciometro A3

#endif