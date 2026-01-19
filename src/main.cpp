#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <config.h>

// ================= LCD =================
LiquidCrystal_I2C lcd(0x3F, 20, 4);

// ================= NTC =================
Thermistor ntc(A1);

// ================= VARIÁVEIS =================
int temperature = 0;
uint8_t temp_pot = 0;
uint8_t temp_set = 0;
uint8_t temp_pot_ant = 0;

// ================= BOTÃO ORIGINAL =================
bool button_state = false;
bool prev_button_state = false;
bool prev_temp_set = false;

// ================= EMERGÊNCIA =================
#define EMERGENCY_BUTTON 2

volatile bool emergencyISRFlag = false;
bool emergencyLatched = false;   // 🔒 trava definitiva

// ================= TIMERS =================
unsigned long lastPotRead = 0;
unsigned long lastTempRead = 0;
unsigned long lastDisplay = 0;

// ================= PID =================
int pwm = 0;
double pid;
double error = 0, last_error = 0;
unsigned long last_process = 0;

double kp = 10, ki = 1.0, kd = 2;
double p = 0, i = 0, d = 0;

// ================= PROTÓTIPOS =================
void showDisplay(int current_temperature, int set_temperature, int temperature);
void emergencyISR();

// =====================================================
void setup()
{
    Serial.begin(9600);

    lcd.init();
    lcd.backlight();
    lcd.clear();

    pinMode(set_button, INPUT);
    pinMode(EMERGENCY_BUTTON, INPUT_PULLUP);

    pinMode(peltier, OUTPUT);
    digitalWrite(peltier, LOW);   // garante desligado ao iniciar

    attachInterrupt(
        digitalPinToInterrupt(EMERGENCY_BUTTON),
        emergencyISR,
        FALLING
    );

    last_process = millis();

    Serial.println("Sistema iniciado");
}

// =====================================================
void loop()
{
    // ========= SE EMERGÊNCIA ATIVOU =========
    if (emergencyISRFlag)
    {
        noInterrupts();
        emergencyISRFlag = false;
        interrupts();

        emergencyLatched = true;

        temp_set = 25;      // força setpoint seguro
        pwm = 0;

        // 🔴 CORTE FÍSICO DEFINITIVO
        analogWrite(peltier, 0);
        digitalWrite(peltier, LOW);
        pinMode(peltier, OUTPUT);

        // zera PID
        i = 0;
        last_error = 0;

        Serial.println("!!! EMERGENCIA ATIVADA !!!");
        Serial.println("PELTIERT DESLIGADO ATE RESET");
    }

    // ========= SE ESTIVER EM EMERGÊNCIA =========
    if (emergencyLatched)
    {
        // garante que nunca religue
        digitalWrite(peltier, LOW);

        // display informativo
        lcd.clear();
        lcd.setCursor(0, 1);
        lcd.print("!!! PARADO !!!");
        lcd.setCursor(0, 2);
        lcd.print("RESET NECESSARIO");

        delay(500);
        return;   // 🔒 NADA MAIS EXECUTA
    }

    unsigned long now = millis();

    // ========= POTENCIÔMETRO =========
    if (now - lastPotRead >= 100)
    {
        lastPotRead = now;

        int valor_pot = analogRead(potenciometro);
        temp_pot = map(valor_pot, 0, 1023, 25, 42);

        if (abs(temp_pot - temp_pot_ant) >= 1)
        {
            temp_pot_ant = temp_pot;
            prev_temp_set = true;

            Serial.print("Temperatura desejada: ");
            Serial.println(temp_pot);
        }
    }

    // ========= BOTÃO ORIGINAL =========
    button_state = !digitalRead(set_button);

    if (button_state && !prev_button_state && prev_temp_set)
    {
        temp_set = temp_pot;
        prev_temp_set = false;

        Serial.print("Temperatura setada: ");
        Serial.println(temp_set);
    }

    prev_button_state = button_state;

    // ========= PID =========
    if (now - lastTempRead >= 100)
    {
        lastTempRead = now;

        temperature = ntc.getTemp();

        error = temp_set - temperature;
        double delta = (now - last_process) / 1000.0;
        last_process = now;

        p = error * kp;
        i += (error * ki) * delta;
        d = ((error - last_error) / delta) * kd;

        pid = p + i + d;
        pwm = constrain(pid, 0, 255);

        analogWrite(peltier, pwm);

        last_error = error;
    }

    // ========= DISPLAY =========
    if (now - lastDisplay >= 300)
    {
        lastDisplay = now;
        showDisplay(temperature, temp_set, temp_pot);
    }
}

// =====================================================
void emergencyISR()
{
    emergencyISRFlag = true;
}

// =====================================================
void showDisplay(int current_temperature, int set_temperature, int temperature)
{
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("TEMP:");
    lcd.setCursor(0, 1);
    lcd.print(temperature);
    lcd.print("C");

    lcd.setCursor(0, 2);
    lcd.print("SET:");
    lcd.setCursor(0, 3);
    lcd.print(set_temperature);
    lcd.print("C");

    lcd.setCursor(10, 0);
    lcd.print("CURRENT:");
    lcd.setCursor(10, 1);
    lcd.print(current_temperature);
    lcd.print("C");
}
