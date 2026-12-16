#pragma once
#include <stdint.h>
constexpr uint8_t LPWM[4]={2,14,42,10},RPWM[4]={1,13,41,11};   // v6.11c: motor 4 LPWM 12 -> 10 (GPIO12 nhuong XSHUT cam bien PHAI)
constexpr uint8_t ENC_A[4]={17,8,15,6},ENC_B[4]={18,9,16,7}; // Keo len; chua dung encoder trong ban co ban.
constexpr int8_t MOTOR_SIGN[4]={1,1,1,1};
// Bu so bo hai motor truoc333RPM / sau251RPM; khong phai dieu toc kin.
constexpr float WHEEL_SCALE[4]={251.0f/333.0f,1,251.0f/333.0f,1};
constexpr uint8_t UART_RX=4,UART_TX=5;
constexpr uint32_t UART_TIMEOUT_MS=250,REVERSE_MS=80;
constexpr int MAX_PWM=255;   // v6.25: 100 -> 255 (PWM 8 bit: 255 = 100 % dien ap pin). Motor 12 V + pin 3S: an toan
constexpr float ACCEL_PWM=180,DECEL_PWM=300;
constexpr float TURN_ACCEL_PWM=420,TURN_DECEL_PWM=600;
