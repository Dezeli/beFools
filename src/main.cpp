#include "core/GameState.h"
#include "core/RoundManager.h"
#include <iostream>
#include <string>
#include <numeric>
#include <algorithm>
#include <windows.h>

// 카드 이름 한국어 변환
const char* CardName(CardType card) {
    switch (card) {
        case CardType::BigWolf:      return "대늑대";
        case CardType::Pacifist:     return "평화주의자";
        case CardType::Citizen:      return "시민";
        case CardType::Helper:       return "조력자";
        case CardType::Psychologist: return "심리학자";
        case CardType::Prophet:      return "예언자";
        case CardType::Copycat:      return "따라쟁이";
        case CardType::Gambler:      return "도박꾼";
        case CardType::Tyrant:       return "폭군";
        case CardType::TaxCollector: return "세무관";
        case CardType::Devil:        return "악마";
        case CardType::Performer:    return "수행자";
        default:                     return "알수없음";
    }
}

// 정수 입력 (범위 체크 포함)
int InputInt(const std::string& prompt, int min, int max) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= min && value <= max)
            return value;
        std::cin.clear();
        std::cin.ignore(1000, '\n');
        std::cout << "  [" << min << "~" << max << " 사이의 숫자를 입력하세요]\n";
    }
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    std::cout << "=============================\n";
    std::cout << "   Be Fools - 콘솔 테스트\n";
    std::cout << "=============================\n\n";

    // 플레이어 수 입력
    int playerCount = InputInt("플레이어 수를 입력하세요 (4~6): ", MIN_PLAYERS, MAX_PLAYERS);

    GameState state;
    std::string names[] = { "Alice", "Bob", "Carol", "Dave", "Eve", "Frank" };
    for (int i = 0; i < playerCount; ++i) {
        Player p;
        p.name = names[i];
        state.players.push_back(p);
    }

    // 5라운드 진행
    while (state.currentRound <= TOTAL_ROUNDS) {
        std::cout << "\n\n=============================\n";
        std::cout << "       " << state.currentRound << "라운드";
        if (state.IsLastRound()) std::cout << "  [마지막 라운드 - 점수 2배!]";
        std::cout << "\n=============================\n";

        BuildAndDealDeck(state);

        // 카드 배정 공개
        std::cout << "\n[카드 배정]\n";
        for (const auto& p : state.players)
            std::cout << "  " << p.name << ": " << CardName(p.card) << "\n";

        // 각 플레이어 선택 입력
        std::cout << "\n[선택 입력]\n";
        for (auto& p : state.players) {
            int choice = InputInt("  " + p.name + " (1=협력, 2=독식): ", 1, 2);
            p.choice = (choice == 2) ? PlayerChoice::Betray : PlayerChoice::Cooperate;
        }

        // 도박꾼이 있으면 예측 입력
        for (auto& p : state.players) {
            if (p.card == CardType::Gambler) {
                std::cout << "\n[도박꾼 " << p.name << "] 배신자 수 예측 (0~" << playerCount << "): ";
                state.gamblersGuess = InputInt("", 0, playerCount);
            }
        }

        CalculateRoundResult(state);

        // 결과 공개
        std::cout << "\n[라운드 결과]\n";
        int betrayCount = 0;
        for (const auto& p : state.players)
            if (p.choice == PlayerChoice::Betray) betrayCount++;

        std::cout << "  배신자 수: " << betrayCount << "명\n";
        for (const auto& p : state.players) {
            std::cout << "  " << p.name
                      << " (" << CardName(p.card) << ", "
                      << (p.choice == PlayerChoice::Betray ? "독식" : "협력") << ")"
                      << "  →  이번 " << (p.roundScore >= 0 ? "+" : "") << p.roundScore
                      << "점  /  누적 " << p.totalScore << "점\n";
        }

        if (state.currentRound < TOTAL_ROUNDS)
            PrepareNextRound(state);
        else
            break;
    }

    // 최종 결과
    std::cout << "\n\n=============================\n";
    std::cout << "         최종 순위\n";
    std::cout << "=============================\n";

    // 점수 순 정렬 (원본 보존을 위해 인덱스 정렬)
    std::vector<int> ranking(state.PlayerCount());
    std::iota(ranking.begin(), ranking.end(), 0);
    std::sort(ranking.begin(), ranking.end(), [&](int a, int b) {
        return state.players[a].totalScore > state.players[b].totalScore;
    });

    for (int i = 0; i < (int)ranking.size(); ++i) {
        const auto& p = state.players[ranking[i]];
        std::cout << "  " << (i + 1) << "위  " << p.name
                  << "  " << p.totalScore << "점\n";
    }

    std::cout << "\n아무 키나 누르면 종료...";
    std::cin.ignore(1000, '\n');
    std::cin.get();
    return 0;
}
