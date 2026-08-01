#include <Arduino.h>

constexpr uint8_t LED_PIN = 4;
constexpr uint8_t BUTTON_PIN = 5;
constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t BLINK_INTERVAL = 1000;

enum class ComponentStatus { OFF, ON };
enum class ButtonMode { OFF, STEADY, BLINKY };

static uint32_t last_toggle_ms = 0;
static uint32_t last_change_ms = 0;
static uint32_t last_blinky_toggle_ms = 0;
static uint8_t blinky_toggle_count = 0;

class LedGlobalConfig
{
  public:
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

    void set_prev(ComponentStatus status)
    {
      this->_status_prev = status;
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



void blink_off(Led* led)
{
  if (led->status() == ComponentStatus::ON)
  {
    led->set(ComponentStatus::OFF);
    digitalWrite(led->pin(), LOW);
  }
}

void blink_steady(Led* led, uint32_t now)
{
  if (now - last_toggle_ms >= BLINK_INTERVAL)
  {
    last_toggle_ms = now;
   
    ComponentStatus status = led->status() == ComponentStatus::ON ? ComponentStatus::OFF : ComponentStatus::ON;
    led->set(status);

    digitalWrite(led->pin(), (uint8_t)status);
  }
}

void blink_blinky(Led* led, uint32_t now)
{
  uint8_t toggles_per_sequence = LedGlobalConfig::blink_sequency_longevity * 2;
  uint32_t interval = blinky_toggle_count >= toggles_per_sequence ? BLINK_INTERVAL : LedGlobalConfig::blink_pause_ms;

  if (now - last_blinky_toggle_ms >= interval)
  {
    last_blinky_toggle_ms = now;

    if (blinky_toggle_count >= toggles_per_sequence)
    {
      blinky_toggle_count = 0;
      digitalWrite(led->pin(), LOW);
    }

    ComponentStatus status = led->status() == ComponentStatus::ON ? ComponentStatus::OFF : ComponentStatus::ON;
    led->set(status);
    digitalWrite(led->pin(), (uint8_t)status);

    blinky_toggle_count++;
  }
}

void handle_led(Led* led, Button* button)
{
  uint32_t now = millis();

  switch (button->mode())
  {
    case ButtonMode::STEADY:
      blink_steady(led, now);
      break;
    case ButtonMode::BLINKY:
      blink_blinky(led, now);
      break;
    default:
      blink_off(led);
      break;
  }
}

void listen_button(Button* button)
{
  uint32_t now = millis();
  uint8_t raw = digitalRead(button->pin());

  if (raw != (uint8_t)button->status_prev())
  {
    last_change_ms = now;
    button->set_prev((ComponentStatus)raw);
  }

  if ((now - last_change_ms) > DEBOUNCE_MS && raw != (uint8_t)button->status())
  {
    ComponentStatus prev = button->status();
    button->set((ComponentStatus)raw);

    if (raw == LOW && (uint8_t)prev == HIGH)
    {
      Serial.println("BUTTON PRESSED");
      button->change_mode();
      Serial.printf("mode: %d; state: %d;\n", button->mode(), button->status());
    }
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
  handle_led(&led, &button);
  listen_button(&button);
}