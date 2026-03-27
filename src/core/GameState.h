#pragma once
#include "Player.h"
#include <vector>
#include <array>

constexpr int MAX_PLAYERS = 6;
constexpr int MIN_PLAYERS = 4;
constexpr int TOTAL_ROUNDS = 5;
constexpr int DISCUSSION_SECONDS = 180;  // 3분
constexpr int DECISION_SECONDS  = 30;

struct GameState {
    std::vector<Player> players;
    int currentRound;       // 1~5
    GamePhase phase;
    int timerSeconds;       // 현재 페이즈 남은 시간(초)

    // 이번 라운드에 덱에서 뽑히지 않은 카드 목록 (심리전용 불확실성)
    std::vector<CardType> unusedCards;

    // 능력 결과
    int psychologistRevealTarget;   // 심리학자가 확인한 플레이어 인덱스 (-1이면 미사용)
    int tyrantBlockTarget;          // 폭군이 차단한 플레이어 인덱스 (-1이면 미사용)
    int gamblersGuess;              // 도박꾼의 배신자 수 예측 (-1이면 미예측)

    GameState()
        : currentRound(1), phase(GamePhase::Lobby), timerSeconds(0),
          psychologistRevealTarget(-1), tyrantBlockTarget(-1), gamblersGuess(-1) {}

    int PlayerCount() const { return static_cast<int>(players.size()); }
    int DeckSize()    const { return PlayerCount() + 6; }
    bool IsLastRound() const { return currentRound == TOTAL_ROUNDS; }
};
