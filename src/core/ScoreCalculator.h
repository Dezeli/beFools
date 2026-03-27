#pragma once
#include "CardType.h"

// 각 카드별 결과에 따른 기본 점수 반환 (세무관/도박꾼 등 특수 카드 제외)
int GetBaseScore(CardType card, RoundOutcome outcome);

// 따라쟁이 전용: 독식 따라가기 실패 시 점수
int GetCopycatFailScore();
