#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include "driver/gpio.h"
#include "esp_intr_types.h"
#define LOOP_DELAY_MS 100
#define TRIGGER 11
#define ECHO 12
#define CONVFACTOR 58
int timeHigh = 0;
int timeLow = 0;
int pulseWidth = 0;
esp_timer_handle_t oneshot_timer; 

void IRAM_ATTR echo_isr_handler(void *arg){
    if (gpio_get_level(ECHO)){
        timeHigh = esp_timer_get_time();
    }
    if (!gpio_get_level(ECHO)){
        timeLow = esp_timer_get_time();
        pulseWidth = timeLow - timeHigh;
    }
}
void IRAM_ATTR one_shot_handler(void *arg){
    gpio_set_level(TRIGGER, 0);
}

void hc_sr04_init() {
    //Trigger is an output, initially 0
    gpio_reset_pin(TRIGGER);
    gpio_set_direction(TRIGGER, GPIO_MODE_OUTPUT);
    gpio_set_level(TRIGGER, 0); // Ensure trig is low initially
   
   
    // Configure echo to interrupt on both edges.
    gpio_reset_pin(ECHO);
    gpio_set_direction(ECHO, GPIO_MODE_INPUT);
    gpio_set_intr_type(ECHO, GPIO_INTR_ANYEDGE);
    gpio_intr_enable(ECHO);  // Enable interrupts on ECHO
    gpio_install_isr_service(0);  // Creates global ISR for all GPIO interrupts
   
    //Dispatch pin handler for ECHO
    gpio_isr_handler_add(ECHO, echo_isr_handler, NULL);
   
    // Create one-shot esp timer for trigger
    const esp_timer_create_args_t oneshot_timer_args = {
        .callback = &one_shot_handler,
        .name = "one-shot"
    };
   
    esp_timer_create(&oneshot_timer_args, &oneshot_timer);
   
}



void app_main(void){
    hc_sr04_init();
    while(1){
        esp_timer_start_once(oneshot_timer, 1e-6);
        gpio_set_level(TRIGGER, 1);
        printf("%d\n", pulseWidth / CONVFACTOR);
        vTaskDelay(LOOP_DELAY_MS/ portTICK_PERIOD_MS);
    }  
}
