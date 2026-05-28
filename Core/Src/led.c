
#include "led.h"
#include "stepper.h"

extern volatile uint8_t arrival_flag;
extern uint32_t arrival_time;
extern uint8_t checkAnyCallExists(void);


// 불을 켜는 함수
void Eco_LED_On(void)
{
    HAL_GPIO_WritePin(ECO_LED_PORT, ECO_LED_PIN, GPIO_PIN_SET);
}

// 불을 끄는 함수
void Eco_LED_Off(void)
{
    HAL_GPIO_WritePin(ECO_LED_PORT, ECO_LED_PIN, GPIO_PIN_RESET);
}

// 불을 반전(토글)하는 함수 (나중에 경고등 같은 곳에 쓰기 좋습니다)
void Eco_LED_Toggle(void)
{
    HAL_GPIO_TogglePin(ECO_LED_PORT, ECO_LED_PIN);
}

void processEcoMode(TIM_HandleTypeDef *htim)
{
    // 1. [도착 직후] 방금 막 목표 층에 도착했다면? (문 열림)
    if (arrival_flag == 1) {
        Eco_LED_On();
        arrival_time = HAL_GetTick(); // 도착한 시간 기록
        arrival_flag = 2;             // 3초 필수 대기 상태로 진입!
    }

    // 2. [대기 중] 3초를 세는 중이라면? (승객 승하차 대기)
    if (arrival_flag == 2) {
        // 장부에 예약이 있든 없든 무조건 3초를 버팁니다.
        if (HAL_GetTick() - arrival_time > 3000) {
            arrival_flag = 0; // 3초가 끝났으니 대기 해제 (문 닫힘)

            if (checkAnyCallExists() == 0) {
                Eco_LED_Off(); // 밀린 예약마저 없으면 완전 소등!
            }
        }
    }

    // 3. [출발 조건] 3초 대기 상태(2)가 끝났고, 장부에 밀린 예약이 있다면?
    if (arrival_flag == 0 && checkAnyCallExists() == 1) {
        Eco_LED_On(); // 불 켜기 (대기 상태에서 깨어날 때를 대비)

        // 모터가 완전히 멈춰있을 때만 다음 층으로 스무스하게 출발!
        if ((htim->Instance->CR1 & TIM_CR1_CEN) == 0) {
            startElevatorIfNeeded(htim);
        }
    }
}
