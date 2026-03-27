#pragma once
#include "CardType.h"
#include <string>
#include <cstdint>

struct Player {
    uint64_t steamId;       // Steamworks player ID (0 for local testing)
    std::string name;
    CardType card;
    CardType nextCard;      // 수행자가 다음 라운드에 선택한 카드
    bool hasNextCard;
    PlayerChoice choice;
    int totalScore;
    int roundScore;         // 이번 라운드 획득 점수

    // 능력 관련 상태
    bool isBlocked;         // 폭군에게 독식 차단됨
    bool hasCopiedTarget;   // 따라쟁이: 지목 완료 여부
    int copiedTargetIndex;  // 따라쟁이: 따라할 플레이어 인덱스
    bool prophetLocked;     // 예언자: 선택 선점 완료 여부

    Player()
        : steamId(0), card(CardType::Citizen), nextCard(CardType::Citizen),
          hasNextCard(false), choice(PlayerChoice::None), totalScore(0), roundScore(0),
          isBlocked(false), hasCopiedTarget(false), copiedTargetIndex(-1), prophetLocked(false) {}
};
