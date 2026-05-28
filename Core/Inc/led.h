

#ifndef INC_LED_H_
#define INC_LED_H_

#include "main.h"

// ⭐️ 현재 연결하신 엘리베이터 조명(LED) 핀에 맞게 수정하세요.
// (예시로 PA5를 사용했습니다)
#define ECO_LED_PORT GPIOA
#define ECO_LED_PIN  GPIO_PIN_5

// 외부에서 가져다 쓸 수 있도록 함수 이름표(원형) 선언
void Eco_LED_On(void);
void Eco_LED_Off(void);
void Eco_LED_Toggle(void); // 깜빡임 테스트용

void processEcoMode(TIM_HandleTypeDef *htim);

#endif /* INC_LED_H_ */
