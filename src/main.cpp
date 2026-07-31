#include <Arduino.h>

constexpr uint8_t LED_PIN = 4;
constexpr uint8_t BUTTON_PIN = 5;
constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t BLINK_INTERVAL = 1000;

enum class ComponentStatus { OFF, ON };
enum class ButtonMode { OFF, STEADY, BLINKY };

class LedGlobalConfig
{
  static const int blink_sequency_longevity = 3;
  static const int blink_pause_ms = 200;
};

class Led
{
  private:
    uint8_t _pin;
    ComponentStatus _status;

  public:
    Led(uint8_t pin, ComponentStatus initial_status) 
    {
      this->_pin = pin;
      this->set(initial_status);
    }  

    uint8_t pin()
    {
      return this->_pin;
    }

    ComponentStatus status()
    {
      return this->_status;
    }

    void init() 
    {
      pinMode(this->_pin, OUTPUT);
    }

    void set(ComponentStatus status)
    {
      this->_status = status;
    }
};

class Button 
{
  private:
    uint8_t _pin;
    ButtonMode _mode;
    ComponentStatus _status;
    ComponentStatus _status_prev;

  public:
    Button(uint8_t pin) 
    {
      this->_pin = pin;
      this->_mode = ButtonMode::OFF;
      this->set(ComponentStatus::ON);
    }  

    uint8_t pin()
    {
      return this->_pin;
    }

    ButtonMode mode()
    {
      return this->_mode;
    }

    ComponentStatus status()
    {
      return this->_status;
    }

    ComponentStatus status_prev()
    {
      return this->_status_prev;
    }

    void init() 
    {
      pinMode(this->_pin, INPUT_PULLUP);
    }

    void set(ComponentStatus status)
    {
      this->_status_prev = this->_status;
      this->_status = status;
    }

    void change_mode()
    {
      switch (this->_mode)
      {
        case ButtonMode::OFF: 
          this->_mode = ButtonMode::STEADY; break;
        case ButtonMode::STEADY: 
          this->_mode = ButtonMode::BLINKY; break;
        case ButtonMode::BLINKY: 
          this->_mode = ButtonMode::OFF; break;
        default: break;
      }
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

    ComponentStatus status = led->status() == ComponentStatus::ON ? ComponentStatus::OFF : ComponentStatus::ON;
    led->set(status);

    Serial.printf("led status after: %d\n", led->status());

    digitalWrite(led->pin(), (uint8_t)status);
  }
}

void listen_button(Button* button)
{
  static uint32_t last_change_ms = 0;

  uint8_t button_state = digitalRead(button->pin());

  if (button_state != (uint8_t)button->status())
  {
    last_change_ms = millis();
  }

  if (millis() - last_change_ms > DEBOUNCE_MS)
  {
    uint8_t button_state_prev = (uint8_t)button->status_prev();
    
    if (button_state == LOW && button_state_prev == HIGH)
    {
      Serial.println("STOP");
      button->change_mode();
    }

    button->set((ComponentStatus)button_state);
  }

  
}

Led led{ LED_PIN, ComponentStatus::OFF };
Button button{ BUTTON_PIN };

void setup() 
{
  Serial.begin(115200);
  
  led.init();
  button.init();
}

void loop() 
{
  blink(&led);
  listen_button(&button);
}