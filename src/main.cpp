#include <Arduino.h>

constexpr int LED_PIN = 4;
constexpr int BLINK_INTERVAL = 1000;

enum class LedStatus { OFF, ON };

class LedGlobalConfig
{
  static const int blink_sequency_longevity = 3;
  static const int blink_pause_ms = 200;
};

class Led
{
  private:
    int _pin;
    LedStatus _status;

  public:
    Led(int pin, LedStatus initial_status) {
      this->_pin = pin;
      this->set(initial_status);
    }  

    int pin()
    {
      return this->_pin;
    }

    LedStatus status()
    {
      return this->_status;
    }

    void init() 
    {
      pinMode(this->_pin, OUTPUT);
    }

    void set(LedStatus status)
    {
      this->_status = status;
    }
};

void blink(Led* led)
{
  static uint32_t last_toggle_ms = 0;
  uint32_t now = millis();

  

  if (now - last_toggle_ms >= BLINK_INTERVAL)
  {
    last_toggle_ms = now;
   
    Serial.printf("led status before: %d\n", led->status());

    LedStatus status = led->status() == LedStatus::ON ? LedStatus::OFF : LedStatus::ON;
    led->set(status);

    Serial.printf("led status after: %d\n", led->status());

    digitalWrite(led->pin(), (int)status);
  }
}

Led led{ LED_PIN, LedStatus::OFF };

void setup() 
{
  Serial.begin(115200);
  
  led.init();
}

void loop() 
{
  blink(&led);
}