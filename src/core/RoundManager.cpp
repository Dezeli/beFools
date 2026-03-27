#include "RoundManager.h"
#include "ScoreCalculator.h"
#include <algorithm>
#include <random>
#include <numeric>

// 능력 카드 풀 (시민 제외)
static const std::vector<CardType> ABILITY_CARDS = {
    CardType::BigWolf, CardType::Pacifist, CardType::Helper,
    CardType::Psychologist, CardType::Prophet, CardType::Copycat,
    CardType::Gambler, CardType::Tyrant, CardType::TaxCollector,
    CardType::Devil, CardType::Performer,
};

void BuildAndDealDeck(GameState& state) {
    int deckSize = state.DeckSize();
    int playerCount = state.PlayerCount();

    // 덱 구성: 시민 3장 + 능력 카드
    std::vector<CardType> deck;
    deck.push_back(CardType::Citizen);
    deck.push_back(CardType::Citizen);
    deck.push_back(CardType::Citizen);

    // 능력 카드로 나머지 채우기
    std::vector<CardType> pool = ABILITY_CARDS;
    std::shuffle(pool.begin(), pool.end(), std::mt19937{std::random_device{}()});

    int needed = deckSize - 3;
    for (int i = 0; i < needed && i < (int)pool.size(); ++i)
        deck.push_back(pool[i]);

    std::shuffle(deck.begin(), deck.end(), std::mt19937{std::random_device{}()});

    // 수행자가 다음 카드를 선택했으면 그걸 지급, 아니면 덱에서 배정
    for (int i = 0; i < playerCount; ++i) {
        if (state.players[i].hasNextCard) {
            state.players[i].card = state.players[i].nextCard;
            state.players[i].hasNextCard = false;
            deck.erase(std::find(deck.begin(), deck.end(), state.players[i].card));
        } else {
            state.players[i].card = deck[i];
        }
    }

    // 5라운드: 수행자 → 시민으로 교체
    if (state.IsLastRound()) {
        for (auto& p : state.players)
            if (p.card == CardType::Performer)
                p.card = CardType::Citizen;
    }

    // 나머지 카드(미배정)는 unusedCards에 보관
    state.unusedCards.clear();
    for (int i = playerCount; i < (int)deck.size(); ++i)
        state.unusedCards.push_back(deck[i]);

    // 플레이어 상태 초기화
    for (auto& p : state.players) {
        p.choice = PlayerChoice::None;
        p.roundScore = 0;
        p.isBlocked = false;
        p.hasCopiedTarget = false;
        p.copiedTargetIndex = -1;
        p.prophetLocked = false;
    }

    state.psychologistRevealTarget = -1;
    state.tyrantBlockTarget = -1;
    state.gamblersGuess = -1;
}

static RoundOutcome DetermineOutcome(const GameState& state, int playerIndex) {
    int betrayCount = 0;
    for (const auto& p : state.players)
        if (p.choice == PlayerChoice::Betray) betrayCount++;

    const Player& me = state.players[playerIndex];
    bool iBetrayed = (me.choice == PlayerChoice::Betray);

    if (betrayCount == 0) return RoundOutcome::AllCooperate;
    if (betrayCount == (int)state.players.size()) return RoundOutcome::AllBetrayal;
    if (betrayCount == 1 && iBetrayed) return RoundOutcome::SoloBetrayal;
    if (betrayCount == 1 && !iBetrayed) return RoundOutcome::OtherBetrayal;
    // betrayCount >= 2
    if (iBetrayed) return RoundOutcome::MultiBetrayal;
    return RoundOutcome::MultiBetrayal; // 협력했지만 다수 배신 상황
}

// 다수 배신 시 협력자 보너스 여부 확인
static bool IsCooperatorInMultiBetrayal(const GameState& state, int playerIndex) {
    int betrayCount = 0;
    for (const auto& p : state.players)
        if (p.choice == PlayerChoice::Betray) betrayCount++;
    return betrayCount >= 2 && state.players[playerIndex].choice == PlayerChoice::Cooperate;
}

void CalculateRoundResult(GameState& state) {
    int playerCount = state.PlayerCount();
    int betrayCount = 0;
    for (const auto& p : state.players)
        if (p.choice == PlayerChoice::Betray) betrayCount++;

    // 1단계: 각 플레이어 기본 점수 계산
    for (int i = 0; i < playerCount; ++i) {
        Player& p = state.players[i];
        RoundOutcome outcome = DetermineOutcome(state, i);
        int score = 0;

        switch (p.card) {
            case CardType::Devil:
                // 혼자 독식 or 전원 독식 시에만 10점
                if (outcome == RoundOutcome::SoloBetrayal ||
                    (outcome == RoundOutcome::AllBetrayal && p.choice == PlayerChoice::Betray))
                    score = 10;
                else
                    score = 0;
                break;

            case CardType::TaxCollector:
                // 자신의 선택 점수는 0 (나중에 타인 점수로 계산)
                score = 0;
                break;

            case CardType::Copycat: {
                // 따라쟁이: 협력 상황은 기본 점수, 독식 따라가기 실패는 2점
                bool copycatBetrayed = (p.choice == PlayerChoice::Betray);
                if (!copycatBetrayed) {
                    // 협력을 따라함
                    if (betrayCount == 0) score = 6;         // 전원 협력
                    else if (IsCooperatorInMultiBetrayal(state, i)) score = 4; // 다수 배신
                    else score = 0;                          // 타인 독식 성공
                } else {
                    // 독식을 따라했지만 단독 독식은 불가 (2명 이상 독식)
                    score = GetCopycatFailScore();           // 2점
                }
                break;
            }

            case CardType::Gambler:
                // 시민과 동일한 기본 점수 (도박꾼 보너스는 별도 처리)
                score = GetBaseScore(CardType::Citizen, outcome);
                break;

            default:
                score = GetBaseScore(p.card, outcome);
                break;
        }

        // 다수 배신 공멸: 배신 선택자는 무조건 0점 (따라쟁이·악마 제외 — 전원 배신 시에는 적용 안 함)
        if (betrayCount >= 2 && betrayCount < playerCount &&
            p.choice == PlayerChoice::Betray && p.card != CardType::Copycat && p.card != CardType::Devil)
            score = 0;

        p.roundScore = score;
    }

    // 2단계: 세무관 점수 계산 (타인 점수 합계의 50%)
    for (int i = 0; i < playerCount; ++i) {
        if (state.players[i].card != CardType::TaxCollector) continue;
        int othersTotal = 0;
        for (int j = 0; j < playerCount; ++j)
            if (j != i) othersTotal += state.players[j].roundScore;
        state.players[i].roundScore = othersTotal / 2;
    }

    // 3단계: 도박꾼 보너스/패널티
    for (int i = 0; i < playerCount; ++i) {
        if (state.players[i].card != CardType::Gambler) continue;
        if (state.gamblersGuess < 0) continue;
        if (state.gamblersGuess == betrayCount)
            state.players[i].roundScore += 5;
        else
            state.players[i].roundScore -= 2;
    }

    // 4단계: 5라운드 2배 적용
    if (state.IsLastRound())
        for (auto& p : state.players)
            p.roundScore *= 2;

    // 5단계: 누적 점수 반영
    for (auto& p : state.players)
        p.totalScore += p.roundScore;
}

void PrepareNextRound(GameState& state) {
    state.currentRound++;
    state.phase = GamePhase::CardDeal;
}

int GetWinnerIndex(const GameState& state) {
    int best = 0;
    for (int i = 1; i < (int)state.players.size(); ++i)
        if (state.players[i].totalScore > state.players[best].totalScore)
            best = i;
    return best;
}
