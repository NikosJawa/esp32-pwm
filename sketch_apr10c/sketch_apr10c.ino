#include <Adafruit_NeoPixel.h>
#include "driver/gpio.h"
#include "esp_timer.h"
#include "soc/gpio_reg.h"

// =====================
// WS2812 LED
// =====================
#define LED_PIN   21
#define LED_COUNT 1
Adafruit_NeoPixel pixel(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// =====================
// PWM pins
// =====================
#define PIN_SIG1  8
#define PIN_SIG2  7

// =====================
// PWM ISR
// =====================
void pwm_isr(void* arg) {
    static int64_t start = 0;
    int64_t t = esp_timer_get_time() - start;

    if (t >= 312) {
        start = esp_timer_get_time();
        t = 0;

        REG_WRITE(GPIO_OUT_W1TS_REG, 1 << PIN_SIG1);
        REG_WRITE(GPIO_OUT_W1TC_REG, 1 << PIN_SIG2);
    }
    else if (t == 156) {
        REG_WRITE(GPIO_OUT_W1TC_REG, 1 << PIN_SIG1);
    }
    else if (t == 234) {
        REG_WRITE(GPIO_OUT_W1TS_REG, 1 << PIN_SIG2);
    }
}

// =====================
// LED Task
// =====================
void ledTask(void *param) {
  vTaskDelay(100 / portTICK_PERIOD_MS);

  pixel.begin();
  pixel.setBrightness(50);

  while (true) {
    pixel.setPixelColor(0, pixel.Color(0, 50, 0));
    pixel.show();
    vTaskDelay(500 / portTICK_PERIOD_MS);

    pixel.setPixelColor(0, pixel.Color(0, 0, 0));
    pixel.show();
    vTaskDelay(500 / portTICK_PERIOD_MS);
  }
}

// =====================
// Setup
// =====================
void setup() {
  Serial.begin(115200);

  gpio_set_direction((gpio_num_t)PIN_SIG1, GPIO_MODE_OUTPUT);
  gpio_set_direction((gpio_num_t)PIN_SIG2, GPIO_MODE_OUTPUT);

  const esp_timer_create_args_t timer_args = {
      .callback = &pwm_isr,
      .arg = NULL,
      .dispatch_method = ESP_TIMER_TASK,
      .name = "pwm_timer"
  };

  esp_timer_handle_t timer;
  esp_timer_create(&timer_args, &timer);
  esp_timer_start_periodic(timer, 1);  // 1 µs tick

  xTaskCreatePinnedToCore(
    ledTask, "LED", 4096, NULL, 1, NULL, 0
  );

  Serial.println("PWM (esp_timer) + LED running");
}

void loop() {
  vTaskDelay(1000 / portTICK_PERIOD_MS);
}
