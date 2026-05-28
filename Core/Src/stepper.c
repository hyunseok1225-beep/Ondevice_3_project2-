#include "stepper.h"
#include "tim.h"

/* ==============================================================================
 * [1] 상수 및 배열 정의
 * ============================================================================== */
static const uint16_t speedTable[] = {1000, 800, 600, 400, 200};
#define SPEED_TABLE_SIZE (sizeof(speedTable) / sizeof(speedTable[0]))

const int32_t FLOOR_STEPS[4] = {0, 0, 8000, 16000};

/* ==============================================================================
 * [2] 전역 변수 선언
 * ============================================================================== */
volatile int32_t currentAbsoluteStep = 0;
volatile int32_t targetAbsoluteStep = 0;
volatile uint8_t motorDirection = DIR_CW;
static volatile uint8_t currentStep = 0;

// 예약 장부 3개
volatile uint8_t callCar[4]  = {0, 0, 0, 0};
volatile uint8_t callUp[4]   = {0, 0, 0, 0};
volatile uint8_t callDown[4] = {0, 0, 0, 0};

// 방향 잠금 변수 (0: 위로만, 1: 아래로만, 2: 자유)
volatile uint8_t lockedDirection = 2;

/* ==============================================================================
 * [3] 하드웨어 제어 기본 함수
 * ============================================================================== */
void stepperSpeed(TIM_HandleTypeDef *htim, uint8_t speedLevel)
{
    if (htim->Instance == TIM10) {
        if (speedLevel >= SPEED_TABLE_SIZE) return;
        uint16_t frequency = speedTable[speedLevel];
        uint16_t arr = (1000000 / frequency) - 1;
        htim->Instance->PSC = 100-1;
        htim->Instance->ARR = arr;
        __HAL_TIM_SET_COUNTER(htim, 0);
    }
}

void elevator_homing(void)
{
    while (HAL_GPIO_ReadPin(IN5_PORT, IN5_PIN) == GPIO_PIN_SET)
    {
    	 //currentStep = (currentStep + 1) % 8; // 시계 방향
        currentStep = (currentStep == 0) ? 7 : currentStep - 1;
        HAL_GPIO_WritePin(IN1_PORT, IN1_PIN, HALF_STEP_SEQ[currentStep][0]);
        HAL_GPIO_WritePin(IN2_PORT, IN2_PIN, HALF_STEP_SEQ[currentStep][1]);
        HAL_GPIO_WritePin(IN3_PORT, IN3_PIN, HALF_STEP_SEQ[currentStep][2]);
        HAL_GPIO_WritePin(IN4_PORT, IN4_PIN, HALF_STEP_SEQ[currentStep][3]);
        HAL_Delay(3);
    }
    HAL_GPIO_WritePin(IN1_PORT, IN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN2_PORT, IN2_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN3_PORT, IN3_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN4_PORT, IN4_PIN, GPIO_PIN_RESET);
    currentAbsoluteStep = 0;
    targetAbsoluteStep = 0;
}

void emergencyStop(TIM_HandleTypeDef *htim)
{
    targetAbsoluteStep = currentAbsoluteStep;
    HAL_TIM_Base_Stop_IT(htim);
    HAL_GPIO_WritePin(IN1_PORT, IN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN2_PORT, IN2_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN3_PORT, IN3_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN4_PORT, IN4_PIN, GPIO_PIN_RESET);
}

/* ==============================================================================
 * [4] 엘리베이터 스케줄링 로직
 * ============================================================================== */
void requestCarCall(uint8_t floor)  { if(floor >= 1 && floor <= 3) callCar[floor] = 1; }
void requestHallUp(uint8_t floor)   { if(floor >= 1 && floor <= 2) callUp[floor] = 1; }
void requestHallDown(uint8_t floor) { if(floor >= 2 && floor <= 3) callDown[floor] = 1; }

uint8_t getCurrentApproxFloor(void)
{
    if (currentAbsoluteStep >= 12000) return 3;
    else if (currentAbsoluteStep >= 4000) return 2;
    else return 1;
}

uint8_t getNextTargetFloor(uint8_t currentFloor, uint8_t direction)
{
    if (direction == DIR_CW) // 올라가는 중
    {
        for (uint8_t f = currentFloor; f <= 3; f++) if (callCar[f] || callUp[f]) return f;
        for (int8_t f = 3; f >= currentFloor; f--)  if (callDown[f]) return f;
        for (int8_t f = currentFloor - 1; f >= 1; f--) if (callCar[f] || callDown[f] || callUp[f]) return f;
    }
    else // 내려가는 중
    {
        for (int8_t f = currentFloor; f >= 1; f--)  if (callCar[f] || callDown[f]) return f;
        for (uint8_t f = 1; f <= currentFloor; f++) if (callUp[f]) return f;
        for (uint8_t f = currentFloor + 1; f <= 3; f++) if (callCar[f] || callUp[f] || callDown[f]) return f;
    }
    return 0;
}

void startElevatorIfNeeded(TIM_HandleTypeDef *htim)
{
    if ((htim->Instance->CR1 & TIM_CR1_CEN) == 0)
    {
        uint8_t currentFloor = getCurrentApproxFloor();
        uint8_t nextFloor = getNextTargetFloor(currentFloor, motorDirection);
        if (nextFloor != 0) {
            targetAbsoluteStep = FLOOR_STEPS[nextFloor];
            motorDirection = (targetAbsoluteStep >= currentAbsoluteStep) ? DIR_CW : DIR_CCW;
            stepperSpeed(htim, 0);
            HAL_TIM_Base_Start_IT(htim);
        }
    }
}

/* ==============================================================================
 * [5] 타이머 인터럽트 콜백
 * ============================================================================== */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM10)
    {
        if (currentAbsoluteStep != targetAbsoluteStep)
        {
            if (motorDirection == DIR_CW) {
                currentStep = (currentStep + 1) % 8;
                currentAbsoluteStep++;
            } else if (motorDirection == DIR_CCW) {
                currentStep = (currentStep == 0) ? 7 : currentStep - 1;
                currentAbsoluteStep--;
            }
            HAL_GPIO_WritePin(IN1_PORT, IN1_PIN, HALF_STEP_SEQ[currentStep][0]);
            HAL_GPIO_WritePin(IN2_PORT, IN2_PIN, HALF_STEP_SEQ[currentStep][1]);
            HAL_GPIO_WritePin(IN3_PORT, IN3_PIN, HALF_STEP_SEQ[currentStep][2]);
            HAL_GPIO_WritePin(IN4_PORT, IN4_PIN, HALF_STEP_SEQ[currentStep][3]);
        }
        else
        {
            uint8_t currentFloor = getCurrentApproxFloor();

            // 방향 잠금 판단
            if (motorDirection == DIR_CW && callUp[currentFloor] == 1) {
                lockedDirection = DIR_CW;
            } else if (motorDirection == DIR_CCW && callDown[currentFloor] == 1) {
                lockedDirection = DIR_CCW;
            } else {
                lockedDirection = 2;
            }

            // 장부 지우기
            callCar[currentFloor] = 0;
            if (motorDirection == DIR_CW) callUp[currentFloor] = 0;
            if (motorDirection == DIR_CCW) callDown[currentFloor] = 0;

            if (currentFloor == 3) callDown[3] = 0;
            if (currentFloor == 1) callUp[1] = 0;

            // ⭐️ [수정된 부분] 다음 층을 여기서 찾지 않고, 무조건 멈춥니다! ⭐️
            HAL_TIM_Base_Stop_IT(htim);
            HAL_GPIO_WritePin(IN1_PORT, IN1_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(IN2_PORT, IN2_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(IN3_PORT, IN3_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(IN4_PORT, IN4_PIN, GPIO_PIN_RESET);

            extern volatile uint8_t arrival_flag;
            arrival_flag = 1; // "도착 완료" 깃발 올리기
        }
    }
}

// ==============================================================================
// [6] 사용자 버튼 입력 처리 (8개 버튼 순정 엘리베이터!)
// ==============================================================================
void handleElevatorButtons(TIM_HandleTypeDef *htim)
{
    // --- 🏢 [1] 외부 복도 예약 버튼 ---
    if (HAL_GPIO_ReadPin(BTN_HALL_UP1_PORT, BTN_HALL_UP1_PIN) == GPIO_PIN_RESET) {
        requestHallUp(1); startElevatorIfNeeded(htim);
        HAL_Delay(50); while(HAL_GPIO_ReadPin(BTN_HALL_UP1_PORT, BTN_HALL_UP1_PIN) == GPIO_PIN_RESET); HAL_Delay(50);
    }
    if (HAL_GPIO_ReadPin(BTN_HALL_UP2_PORT, BTN_HALL_UP2_PIN) == GPIO_PIN_RESET) {
        requestHallUp(2); startElevatorIfNeeded(htim);
        HAL_Delay(50); while(HAL_GPIO_ReadPin(BTN_HALL_UP2_PORT, BTN_HALL_UP2_PIN) == GPIO_PIN_RESET); HAL_Delay(50);
    }
    if (HAL_GPIO_ReadPin(BTN_HALL_DN2_PORT, BTN_HALL_DN2_PIN) == GPIO_PIN_RESET) {
        requestHallDown(2); startElevatorIfNeeded(htim);
        HAL_Delay(50); while(HAL_GPIO_ReadPin(BTN_HALL_DN2_PORT, BTN_HALL_DN2_PIN) == GPIO_PIN_RESET); HAL_Delay(50);
    }
    if (HAL_GPIO_ReadPin(BTN_HALL_DN3_PORT, BTN_HALL_DN3_PIN) == GPIO_PIN_RESET) {
        requestHallDown(3); startElevatorIfNeeded(htim);
        HAL_Delay(50); while(HAL_GPIO_ReadPin(BTN_HALL_DN3_PORT, BTN_HALL_DN3_PIN) == GPIO_PIN_RESET); HAL_Delay(50);
    }


    // --- 🛗 [2] 내부 승강기 목적지 직행 버튼 방어막 적용 ---
    if (HAL_GPIO_ReadPin(BTN_CAR_1_PORT, BTN_CAR_1_PIN) == GPIO_PIN_RESET) {
        if (lockedDirection != DIR_CW) { requestCarCall(1); lockedDirection = 2; }
        //startElevatorIfNeeded(htim);
        HAL_Delay(50); while(HAL_GPIO_ReadPin(BTN_CAR_1_PORT, BTN_CAR_1_PIN) == GPIO_PIN_RESET); HAL_Delay(50);
    }
    if (HAL_GPIO_ReadPin(BTN_CAR_2_PORT, BTN_CAR_2_PIN) == GPIO_PIN_RESET) {
        requestCarCall(2); lockedDirection = 2; // 2층은 양방향 갈 수 있으니 자유
        //startElevatorIfNeeded(htim);
        HAL_Delay(50); while(HAL_GPIO_ReadPin(BTN_CAR_2_PORT, BTN_CAR_2_PIN) == GPIO_PIN_RESET); HAL_Delay(50);
    }
    if (HAL_GPIO_ReadPin(BTN_CAR_3_PORT, BTN_CAR_3_PIN) == GPIO_PIN_RESET) {
        if (lockedDirection != DIR_CCW) { requestCarCall(3); lockedDirection = 2; }
        //startElevatorIfNeeded(htim);
        HAL_Delay(50); while(HAL_GPIO_ReadPin(BTN_CAR_3_PORT, BTN_CAR_3_PIN) == GPIO_PIN_RESET); HAL_Delay(50);
    }


    // --- 🚨 [3] 비상 정지 버튼 ---
    if (HAL_GPIO_ReadPin(IN6_PORT, IN6_PIN) == GPIO_PIN_RESET) {
        emergencyStop(htim);
        HAL_Delay(50); while(HAL_GPIO_ReadPin(IN6_PORT, IN6_PIN) == GPIO_PIN_RESET); HAL_Delay(50);
    }
}
