#ifndef REEF_BOARD_PROFILE_H
#define REEF_BOARD_PROFILE_H

#if defined(REEFSWEEP_BOARD_D1_MINI)
#define REEF_BOARD_NAME "Wemos D1 mini / ESP8266"
#if defined(REEFSWEEP_MOTOR_TMC2209)
#define REEF_BOARD_ID "esp8266-d1-mini-tmc2209"
#elif defined(REEFSWEEP_SERVO_PIN_D8)
#define REEF_BOARD_ID "esp8266-d1-mini-servo-d8"
#else
#define REEF_BOARD_ID "esp8266-d1-mini"
#endif
#if defined(REEFSWEEP_SERVO_PIN_D8)
#define REEF_SERVO_GPIO 15  /* D8: GPIO15 must remain LOW during reset. */
#else
#define REEF_SERVO_GPIO 14  /* D5: GPIO14, stable default. */
#endif
/* TMC2209 StepStick, Wemos D1 mini; UART RX/TX via 1k half-duplex link. */
#define REEF_STEPPER_STEP_GPIO 14 /* D5 */
#define REEF_STEPPER_DIR_GPIO 12  /* D6 */
#define REEF_STEPPER_ENN_GPIO 13  /* D7, LOW=enable */
#define REEF_TMC_UART_RX_GPIO 5  /* D1 */
#define REEF_TMC_UART_TX_GPIO 4  /* D2 */
#define REEF_STEPPER_HOME_GPIO 5 /* LEGACY, not wired: sensorless only */
#define REEF_BOARD_HAS_BLE 0
#if defined(REEFSWEEP_MOTOR_TMC2209)
#define REEF_BOARD_HAS_SERVO 0
#else
#define REEF_BOARD_HAS_SERVO 1
#endif
#elif defined(REEFSWEEP_BOARD_C3_DEVKIT)
#define REEF_BOARD_NAME "ESP32-C3-DevKitM-1 (reference build)"
#define REEF_BOARD_ID "esp32-c3-devkitm-1"
#define REEF_SERVO_GPIO 4
#define REEF_STEPPER_STEP_GPIO 5
#define REEF_STEPPER_DIR_GPIO 6
#define REEF_STEPPER_HOME_GPIO 7
#define REEF_BOARD_HAS_BLE 1
#define REEF_BOARD_HAS_SERVO 0 /* Driver still stubbed; no C3 motor test yet. */
#else
#error "Select a ReefSweep board profile in platformio.ini"
#endif
#endif
