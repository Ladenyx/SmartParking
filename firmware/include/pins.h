#pragma once                                
#include <stdint.h>                         
                                            
namespace Pins {                            
constexpr uint8_t SLOT_TRIG   = 32; // ID 1:HC-SR04 TRIG                                
constexpr uint8_t SLOT_ECHO   = 35; // ID 1:HC-SR04 ECHO (qua cầu chia áp 1 kOhm / 2 kOhm)                                       
constexpr uint8_t GATE_SERVO  = 18; // ID 2:Servo SG90 PWM                              
constexpr uint8_t OBSTACLE_IR = 33; // ID 3:Cảm biến hồng ngoại IR OUT                  
constexpr uint8_t BUZZER      = 25; // ID 3:Active Buzzer MKE-M03 SIG                   
constexpr uint8_t LIGHT_LDR   = 34; // ID 4:LDR MKE-S02 SIG (ADC1_CH6)                  
constexpr uint8_t STATUS_LED  = 19; // ID 5:LED RGB WS2812B MKE-M22 DIN                 
} // namespace Pins