#pragma once
#include "GameState.h"
#include <vector>

// 덱 생성 및 카드 배정
void BuildAndDealDeck(GameState& state);

// 라운드 결과 계산 (모든 플레이어의 choice가 확정된 후 호출)
void CalculateRoundResult(GameState& state);

// 다음 라운드 준비 (수행자 카드 처리, 5라운드 규칙 적용 등)
void PrepareNextRound(GameState& state);

// 최종 승자 인덱스 반환
int GetWinnerIndex(const GameState& state);
