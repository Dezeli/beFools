#pragma once
#include "Screen.h"
#include "../net/INetwork.h"
#include "../core/GameState.h"
#include "../GameController.h"
#include <string>
#include <vector>
#include <memory>

// Forward declaration to avoid pulling in raylib.h (winsock2 conflict)
struct Color;

struct PlayerResult {
    int         playerId;
    std::string name;
    CardType    card;
    PlayerChoice choice;
    int         roundScore;
    int         totalScore;
    int         gamblerGuess = -1;  // 도박꾼 예측값 (-1이면 해당 없음)
};

class GameScreen : public Screen {
public:
    GameScreen(INetwork& net, GameState& state, GameController* ctrl);
    void Update(float dt) override;
    void Draw()           override;

private:
    INetwork&        net_;
    GameState&       state_;
    GameController*  ctrl_;   // non-null only on host

    GamePhase        phase_     = GamePhase::CardDeal;
    float            timer_     = 0.f;
    int              timerMax_  = 0;

    // Local player info
    CardType         myCard_    = CardType::Citizen;
    bool             cardSeen_  = false;
    bool             isBlocked_ = false;
    bool             prophetLocked_ = false;
    int              copiedTargetId_ = -1;

    // Ability request
    AbilityReqType   pendingAbility_   = AbilityReqType::ProphetChoice;
    bool             hasAbilityRequest_ = false;

    // Psychologist result
    std::string      peekName_;
    CardType         peekCard_ = CardType::Citizen;
    bool             showPeek_ = false;

    // Choice
    PlayerChoice     myChoice_ = PlayerChoice::None;
    bool             choiceMade_ = false;

    // 건너뛰기 투표
    bool             skipVoted_   = false;

    // 심리학자에게 감시당함 알림
    bool             beingWatched_ = false;

    // Round results
    std::vector<PlayerResult> results_;
    bool             resultsReady_ = false;
    bool             gameOver_     = false;
    int              roundNum_     = 1;

    // Player names (indexed by playerId)
    std::string playerNames_[6];

    void ProcessMessages();
    void DrawCardReveal();
    void DrawDiscussion();
    void DrawAbilityPhase();
    void DrawDecision();
    void DrawResult();
    void DrawGameOver();
    void DrawMyCardPanel();
    void DrawScoreboard();

    void DrawButton(const char* label, int x, int y, int w, int h, Color col);
    bool ClickedButton(int x, int y, int w, int h);
    const char* CardName(CardType c);
    const char* CardDesc(CardType c);
};
