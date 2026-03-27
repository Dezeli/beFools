#include "core/GameState.h"
#include "core/RoundManager.h"
#include <iostream>
#include <string>
#include <numeric>
#include <algorithm>
#include <windows.h>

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

void WaitEnter() {
    std::cin.ignore(1000, '\n');
    std::cin.get();
}

// 다른 플레이어 목록 출력, 입력용 번호(1~N-1) 반환
// 번호와 실제 플레이어 인덱스 혼동을 막기 위해 "입력: 1 → Alice" 형태로 표기
void PrintOtherPlayers(const GameState& state, int selfIndex) {
    int sel = 1;
    for (int i = 0; i < state.PlayerCount(); ++i) {
        if (i == selfIndex) continue;
        std::cout << "  입력 " << sel++ << " → " << state.players[i].name << "\n";
    }
}

// 본인만 보는 화면 시작 (화면 구분선 + 안내)
void BeginPrivateScreen(const std::string& playerName) {
    std::cout << "\n\n";
    std::cout << "vvvvvvvvvvvvvvvvvvvvvvvvvvvvv\n";
    std::cout << "  [" << playerName << " 만 보세요]\n";
    std::cout << "vvvvvvvvvvvvvvvvvvvvvvvvvvvvv\n";
}

void EndPrivateScreen() {
    std::cout << "-----------------------------\n";
    std::cout << "확인 후 Enter를 눌러 화면을 가려주세요...";
    WaitEnter();
    // 빈 줄을 여러 개 출력해서 이전 내용이 스크롤 위로 올라가게 함
    for (int i = 0; i < 30; ++i) std::cout << "\n";
}

// -----------------------------------------------
// 예언자: 카드 배정 직후 선택 선점
// -----------------------------------------------
void HandleProphet(GameState& state) {
    for (int i = 0; i < state.PlayerCount(); ++i) {
        if (state.players[i].card != CardType::Prophet) continue;

        BeginPrivateScreen(state.players[i].name);
        std::cout << "  당신의 카드: 예언자\n";
        std::cout << "  지금 바로 선택을 확정하세요. (이후 변경 불가)\n";
        int choice = InputInt("  선택 (1=협력, 2=독식): ", 1, 2);
        state.players[i].choice = (choice == 2) ? PlayerChoice::Betray : PlayerChoice::Cooperate;
        state.players[i].prophetLocked = true;
        std::cout << "  선택이 확정되었습니다.\n";
        EndPrivateScreen();
    }
}

// -----------------------------------------------
// 능력 사용 단계 (투표 직전): 심리학자, 따라쟁이, 폭군, 수행자
// -----------------------------------------------
void HandleAbilityPhase(GameState& state) {
    bool hasAbility = false;
    for (const auto& p : state.players)
        if (p.card == CardType::Psychologist ||
            p.card == CardType::Copycat ||
            p.card == CardType::Tyrant ||
            p.card == CardType::Performer)
            hasAbility = true;

    if (!hasAbility) return;

    std::cout << "\n[능력 사용 단계]\n";
    std::cout << "  능력 카드 보유자는 순서대로 능력을 사용합니다.\n";

    for (int i = 0; i < state.PlayerCount(); ++i) {
        Player& p = state.players[i];

        // 심리학자: 한 명의 카드를 확인
        if (p.card == CardType::Psychologist) {
            BeginPrivateScreen(p.name);
            std::cout << "  당신의 카드: 심리학자\n";
            std::cout << "  카드를 확인할 플레이어를 선택하세요:\n";
            PrintOtherPlayers(state, i);
            int sel = InputInt("  번호 선택: ", 1, state.PlayerCount() - 1);
            int actualTarget = -1, count = 0;
            for (int j = 0; j < state.PlayerCount(); ++j) {
                if (j == i) continue;
                if (++count == sel) { actualTarget = j; break; }
            }
            state.psychologistRevealTarget = actualTarget;
            std::cout << "  확인 결과: " << state.players[actualTarget].name
                      << "의 카드는 [" << CardName(state.players[actualTarget].card) << "] 입니다.\n";
            EndPrivateScreen();
        }

        // 따라쟁이: 따라할 플레이어 지목
        if (p.card == CardType::Copycat) {
            BeginPrivateScreen(p.name);
            std::cout << "  당신의 카드: 따라쟁이\n";
            std::cout << "  따라할 플레이어를 선택하세요:\n";
            PrintOtherPlayers(state, i);
            int count = 0;
            int actualTarget = -1;
            int sel = InputInt("  번호 선택: ", 1, state.PlayerCount() - 1);
            for (int j = 0; j < state.PlayerCount(); ++j) {
                if (j == i) continue;
                count++;
                if (count == sel) { actualTarget = j; break; }
            }
            p.copiedTargetIndex = actualTarget;
            p.hasCopiedTarget = true;
            std::cout << "  " << state.players[actualTarget].name << "의 선택을 따라갑니다.\n";
            EndPrivateScreen();
        }

        // 폭군: 한 명의 독식 버튼 차단
        if (p.card == CardType::Tyrant) {
            BeginPrivateScreen(p.name);
            std::cout << "  당신의 카드: 폭군\n";
            std::cout << "  독식을 막을 플레이어를 선택하세요:\n";
            PrintOtherPlayers(state, i);
            int count = 0, actualTarget = -1;
            int sel = InputInt("  번호 선택: ", 1, state.PlayerCount() - 1);
            for (int j = 0; j < state.PlayerCount(); ++j) {
                if (j == i) continue;
                if (++count == sel) { actualTarget = j; break; }
            }
            state.players[actualTarget].isBlocked = true;
            state.tyrantBlockTarget = actualTarget;
            std::cout << "  " << state.players[actualTarget].name << "은(는) 이번 라운드 독식 불가입니다.\n";
            EndPrivateScreen();
        }

        // 수행자: 다음 라운드 카드 선택 (마지막 라운드 제외)
        if (p.card == CardType::Performer && !state.IsLastRound()) {
            BeginPrivateScreen(p.name);
            std::cout << "  당신의 카드: 수행자\n";
            std::cout << "  다음 라운드에 사용할 카드를 선택하세요:\n";
            std::cout << "   1. 대늑대    2. 평화주의자  3. 시민\n";
            std::cout << "   4. 조력자   5. 심리학자   6. 예언자\n";
            std::cout << "   7. 따라쟁이 8. 도박꾼     9. 폭군\n";
            std::cout << "  10. 세무관  11. 악마      12. 수행자\n";
            int sel = InputInt("  번호 선택: ", 1, 12);
            static const CardType cardList[] = {
                CardType::BigWolf, CardType::Pacifist, CardType::Citizen,
                CardType::Helper, CardType::Psychologist, CardType::Prophet,
                CardType::Copycat, CardType::Gambler, CardType::Tyrant,
                CardType::TaxCollector, CardType::Devil, CardType::Performer,
            };
            p.nextCard = cardList[sel - 1];
            p.hasNextCard = true;
            std::cout << "  다음 라운드 카드: [" << CardName(p.nextCard) << "] 확정\n";
            EndPrivateScreen();
        }
    }
}

// -----------------------------------------------
// 결정 단계: 선택 입력 (능력 제약 반영)
// -----------------------------------------------
void HandleDecisionPhase(GameState& state) {
    std::cout << "\n[결정 단계 - 각자 선택]\n";

    for (auto& p : state.players) {
        // 예언자는 이미 선택 확정
        if (p.prophetLocked) {
            std::cout << "  " << p.name << " (예언자): 선택 확정됨\n";
            continue;
        }

        BeginPrivateScreen(p.name);
        std::cout << "  당신의 카드: " << CardName(p.card) << "\n";

        if (p.isBlocked) {
            std::cout << "  [폭군의 능력으로 이번 라운드 독식 불가]\n";
            std::cout << "  자동으로 협력이 선택됩니다.\n";
            p.choice = PlayerChoice::Cooperate;
            EndPrivateScreen();
            continue;
        }

        // 따라쟁이는 선택권 없음 - 지목한 플레이어의 선택을 자동으로 따라감
        if (p.card == CardType::Copycat && p.hasCopiedTarget) {
            std::cout << "  " << p.name << " (따라쟁이): "
                      << state.players[p.copiedTargetIndex].name << "의 선택을 자동으로 따라갑니다.\n";
            continue;
        }

        int choice = InputInt("  선택 (1=협력, 2=독식): ", 1, 2);
        p.choice = (choice == 2) ? PlayerChoice::Betray : PlayerChoice::Cooperate;
        EndPrivateScreen();
    }

    // 따라쟁이 선택 강제 적용 (전원 선택 완료 후)
    for (auto& p : state.players) {
        if (p.card != CardType::Copycat || !p.hasCopiedTarget) continue;
        p.choice = state.players[p.copiedTargetIndex].choice;
    }
}

// -----------------------------------------------
// 도박꾼: 결과 공개 전 예측 입력
// -----------------------------------------------
void HandleGambler(GameState& state) {
    for (int i = 0; i < state.PlayerCount(); ++i) {
        if (state.players[i].card != CardType::Gambler) continue;

        BeginPrivateScreen(state.players[i].name);
        std::cout << "  당신의 카드: 도박꾼\n";
        std::cout << "  이번 라운드 배신자(독식 선택) 수를 예측하세요.\n";
        state.gamblersGuess = InputInt("  예측 (0~" + std::to_string(state.PlayerCount()) + "): ",
                                       0, state.PlayerCount());
        EndPrivateScreen();
    }
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    std::cout << "=============================\n";
    std::cout << "   Be Fools - 콘솔 테스트\n";
    std::cout << "=============================\n\n";

    int playerCount = InputInt("플레이어 수를 입력하세요 (4~6): ", MIN_PLAYERS, MAX_PLAYERS);

    GameState state;
    std::string names[] = { "Alice", "Bob", "Carol", "Dave", "Eve", "Frank" };
    for (int i = 0; i < playerCount; ++i) {
        Player p;
        p.name = names[i];
        state.players.push_back(p);
    }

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

        HandleProphet(state);       // 예언자 선점
        HandleAbilityPhase(state);  // 심리학자 / 따라쟁이 / 폭군
        HandleGambler(state);       // 도박꾼 예측
        HandleDecisionPhase(state); // 전원 선택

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
