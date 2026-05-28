#ifndef INC_STEPPER_H_
#define INC_STEPPER_H_

#include "main.h"

// 프로젝트에 사용될 스태퍼모터의 갯수
#define STEPPER_UNITS     1

// 스태퍼모터 동작 방향
#define DIR_CW            0  // 올라감
#define DIR_CCW           1  // 내려감

// --- [모터 구동 핀 설정] ---
#define IN1_PIN   GPIO_PIN_1
#define IN1_PORT  GPIOB
#define IN2_PIN   GPIO_PIN_15
#define IN2_PORT  GPIOB
#define IN3_PIN   GPIO_PIN_14
#define IN3_PORT  GPIOB
#define IN4_PIN   GPIO_PIN_13
#define IN4_PORT  GPIOB

// --- [시스템 제어 핀] ---
#define IN5_PIN   GPIO_PIN_4 // 초기화(호밍) 리미트 스위치
#define IN5_PORT  GPIOC
#define IN6_PIN   GPIO_PIN_8 // STOP (긴급 정지)
#define IN6_PORT  GPIOC

// --- 🏢 [외부 복도 예약 버튼 핀] ---
#define BTN_HALL_UP1_PIN  GPIO_PIN_10
#define BTN_HALL_UP1_PORT GPIOC
#define BTN_HALL_UP2_PIN  GPIO_PIN_11
#define BTN_HALL_UP2_PORT GPIOC
#define BTN_HALL_DN2_PIN  GPIO_PIN_12
#define BTN_HALL_DN2_PORT GPIOC
#define BTN_HALL_DN3_PIN  GPIO_PIN_2
#define BTN_HALL_DN3_PORT GPIOD

// --- 🛗 [내부 승강기 직행 버튼 핀] ---
#define BTN_CAR_1_PIN     GPIO_PIN_9
#define BTN_CAR_1_PORT    GPIOC
#define BTN_CAR_2_PIN     GPIO_PIN_8
#define BTN_CAR_2_PORT    GPIOB
#define BTN_CAR_3_PIN     GPIO_PIN_9
#define BTN_CAR_3_PORT    GPIOB

static const uint8_t HALF_STEP_SEQ[8][4] =
{
    {1, 0, 0, 0},
    {1, 1, 0, 0},
    {0, 1, 0, 0},
    {0, 1, 1, 0},
    {0, 0, 1, 0},
    {0, 0, 1, 1},
    {0, 0, 0, 1},
    {1, 0, 0, 1},
};

/* ==============================================================================
 * [외부에서 호출 가능한 함수 목록]
 * ============================================================================== */
void stepperSpeed(TIM_HandleTypeDef *htim, uint8_t speedLevel);
void elevator_homing(void);
void emergencyStop(TIM_HandleTypeDef *htim);

void requestCarCall(uint8_t floor);
void requestHallUp(uint8_t floor);
void requestHallDown(uint8_t floor);

uint8_t getCurrentApproxFloor(void);
uint8_t getNextTargetFloor(uint8_t currentFloor, uint8_t direction);
void startElevatorIfNeeded(TIM_HandleTypeDef *htim);
void handleElevatorButtons(TIM_HandleTypeDef *htim);

#endif /* INC_STEPPER_H_ */
