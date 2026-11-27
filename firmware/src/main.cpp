#include <Arduino.h>
#include "pins.h"
                                                                       
void setup() {                                                     
  Serial.begin(115200);                                            
  analogReadResolution(12);                                        
}                                                                  
                                                                    
void loop() {                                                      
  int raw = analogRead(Pins::SLOT_ECHO);                                  
  int mv  = analogReadMilliVolts(Pins::SLOT_ECHO);                        
  Serial.printf("ADC=%d | V_out=%d mV\n", raw, mv);                
  delay(500);                                                      
}