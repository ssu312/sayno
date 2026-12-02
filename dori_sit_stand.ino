/*
 * Acebott 4족 거미로봇 (ESP8266) - 도리도리 하고 앉았다 일어나기
 *
 * 순서: 일어서기 → 도리도리 (몸을 좌우로 돌리기) → 앉기 → 일어서기
 * 이걸 REPEAT 번 반복하고 서 있는 자세로 멈춥니다.
 * 다시 보려면 리셋 버튼을 누르세요.
 */

#include <Arduino.h>
#include <Servo.h>

// 순서: 0=왼쪽앞(검지), 1=오른쪽앞(약지), 2=오른쪽뒤(새끼), 3=왼쪽뒤(엄지)
//                         왼쪽앞      오른쪽앞     오른쪽뒤     왼쪽뒤
const int HIP_PIN[4]  = { 16 /*D0*/, 14 /*D5*/, 13 /*D7*/, 4 /*D2*/ };
const int KNEE_PIN[4] = {  5 /*D1*/, 12 /*D6*/, 15 /*D8*/, 2 /*D4*/ };

// 걷기 코드에서 확인된 방향 그대로
const int HIP_DIR[4]  = { -1, 1, 1, -1 };
const int KNEE_DIR[4] = { 1, -1, -1, 1 };

const int NEUTRAL = 90;

// 각도 기준: hip + = 앞쪽, - = 뒤쪽 / knee - = 바닥을 눌러 몸을 올림, + = 다리를 듦
//                     왼쪽앞  오른쪽앞  오른쪽뒤  왼쪽뒤
const float STAND_HIP[4]  = { -10, -10,   0,   0 };   // 검지·약지 살짝 벌린 자세
const float STAND_KNEE[4] = { -25, -25, -25, -25 };   // 관절 세우고 서기
const float SIT_KNEE[4]   = {  20,  20,  20,  20 };   // 몸을 바닥에 내리고 앉기

const float DORI_ANGLE = 32.0;  // 도리도리 크기(도)
const int   DORI_TIMES = 5;     // 도리도리 횟수 (왼쪽-오른쪽 한 번이 1회)
const float BACK_RATIO = 1.0;    // 뒷다리 움직임 비율 - 작을수록 앞쪽(머리)만 흔들림
const int   DORI_MS    = 220;   // 한쪽으로 돌리는 시간(ms) - 작을수록 빠름
const int   REPEAT     = 3;     // 전체 반복 횟수

Servo hipServo[4];
Servo kneeServo[4];
float hipNow[4]  = { 0, 0, 0, 0 };
float kneeNow[4] = { 0, 0, 0, 0 };

void writeLeg(int leg) {
  int h = NEUTRAL + (int)(HIP_DIR[leg]  * hipNow[leg]);
  int k = NEUTRAL + (int)(KNEE_DIR[leg] * kneeNow[leg]);
  hipServo[leg].write(constrain(h, 0, 180));
  kneeServo[leg].write(constrain(k, 0, 180));
}

void moveTo(const float hipT[4], const float kneeT[4], int ms) {
  float h0[4], k0[4];
  for (int i = 0; i < 4; i++) { h0[i] = hipNow[i]; k0[i] = kneeNow[i]; }
  int steps = max(1, ms / 15);
  for (int s = 1; s <= steps; s++) {
    float e = 0.5f - 0.5f * cos(PI * s / steps);
    for (int i = 0; i < 4; i++) {
      hipNow[i]  = h0[i] + (hipT[i]  - h0[i]) * e;
      kneeNow[i] = k0[i] + (kneeT[i] - k0[i]) * e;
      writeLeg(i);
    }
    delay(15);
    yield();
  }
}

// 몸 돌리기: 발은 바닥에 둔 채 왼쪽 다리는 앞으로, 오른쪽 다리는 뒤로 (또는 반대)
// dir = 1 이면 한쪽, -1 이면 반대쪽, 0 이면 정면
void twist(float dir, int ms) {
  float hipT[4];
  hipT[0] = STAND_HIP[0] + dir * DORI_ANGLE;  // 왼쪽앞
  hipT[3] = STAND_HIP[3] + dir * DORI_ANGLE * BACK_RATIO;  // 왼쪽뒤
  hipT[1] = STAND_HIP[1] - dir * DORI_ANGLE;  // 오른쪽앞
  hipT[2] = STAND_HIP[2] - dir * DORI_ANGLE * BACK_RATIO;  // 오른쪽뒤
  moveTo(hipT, STAND_KNEE, ms);
}

void doriDori() {
  twist(1, DORI_MS / 2 + 60);
  for (int i = 0; i < DORI_TIMES; i++) {
    twist(-1, DORI_MS);
    if (i < DORI_TIMES - 1) twist(1, DORI_MS);
  }
  twist(0, DORI_MS / 2 + 60);   // 정면으로
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) {
    hipServo[i].attach(HIP_PIN[i], 500, 2400);
    kneeServo[i].attach(KNEE_PIN[i], 500, 2400);
    writeLeg(i);   // 기본 대기 자세
  }
  delay(1000);

  moveTo(STAND_HIP, STAND_KNEE, 1000);   // 일어서기
  delay(800);

  for (int r = 0; r < REPEAT; r++) {
    doriDori();                            // 도리도리
    delay(500);
    moveTo(STAND_HIP, SIT_KNEE, 900);      // 앉기
    delay(800);
    moveTo(STAND_HIP, STAND_KNEE, 700);    // 일어서기
    delay(800);
  }
}

void loop() {
  // 서 있는 자세로 멈춤
}
