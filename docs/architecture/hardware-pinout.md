# Sơ đồ chân SmartParking

> Vi điều khiển: ESP32 NodeMCU - 32S CH340
> <br>Số chân: 30

## Bảng phân bổ chân GPIO

| GPIO | Linh kiện và chân nối |
| --- | --- |
| `GPIO 34` | Cảm biến quang trở LDR MKE-S02 (`SIG`) | 
| `GPIO 35` | HC-SR04 (`ECHO`) |
| `GPIO 32` | HC-SR04 (`TRIG`) |
| `GPIO 33` | Cảm biến hồng ngoại IR (`OUT`) |
| `GPIO 25` | Còi Active Buzzer MKE-M03 (`SIG`) |
| `GPIO 18` | Servo SG90 (`PWM`, dây cam hoặc vàng) |
| `GPIO 19` | LED RGB WS2812B MKE-M22 (`DIN` / `SIG`) |
