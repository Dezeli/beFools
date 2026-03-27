#include "GameScreen.h"
#include "raylib.h"
#include "KFont.h"
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <numeric>

static const Color BG     = {20,  20,  35,  255};
static const Color PANEL  = {35,  40,  60,  255};
static const Color ACCENT = {220, 170, 30,  255};
static const Color BTN_G  = {50,  180, 80,  255};
static const Color BTN_R  = {200, 60,  60,  255};
static const Color BTN_B  = {60,  120, 220, 255};
static const Color DIMMED = {100, 100, 120, 255};

GameScreen::GameScreen(INetwork& net, GameState& state, GameController* ctrl)
    : net_(net), state_(state), ctrl_(ctrl) {}

void GameScreen::DrawButton(const char* label, int x, int y, int w, int h, Color col) {
    DrawRectangle(x, y, w, h, col);
    int tw = KMeasureText(label, 20);
    KDrawText(label, x + w/2 - tw/2, y + h/2 - 10, 20, WHITE);
}

bool GameScreen::ClickedButton(int x, int y, int w, int h) {
    return IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
           CheckCollisionPointRec(GetMousePosition(), {(float)x,(float)y,(float)w,(float)h});
}

const char* GameScreen::CardName(CardType c) {
    switch(c) {
        case CardType::BigWolf:      return "\xEB\x8C\x80\xEB\x8A\x91\xEB\x8C\x80";
        case CardType::Pacifist:     return "\xED\x8F\x89\xED\x99\x94\xEC\xA3\xBC\xEC\x9D\xB4\xEC\x9E\x90";
        case CardType::Citizen:      return "\xEC\x8B\x9C\xEB\xAF\xBC";
        case CardType::Helper:       return "\xEC\xA1\xB0\xEB\xA0\xA5\xEC\x9E\x90";
        case CardType::Psychologist: return "\xEC\x8B\xAC\xEB\xA6\xAC\xED\x95\x99\xEC\x9E\x90";
        case CardType::Prophet:      return "\xEC\x98\x88\xEC\x96\xB8\xEC\x9E\x90";
        case CardType::Copycat:      return "\xEB\x94\xB0\xEB\x9D\xBC\xEC\x9F\x81\xEC\x9D\xB4";
        case CardType::Gambler:      return "\xEB\x8F\x84\xEB\xB0\x95\xEA\xBE\xBC";
        case CardType::Tyrant:       return "\xED\x8F\xAD\xEA\xB5\xB0";
        case CardType::TaxCollector: return "\xEC\x84\xB8\xEB\xAC\xB4\xEA\xB4\x80";
        case CardType::Devil:        return "\xEC\x95\x85\xEB\xA7\x88";
        case CardType::Performer:    return "\xEC\x88\x98\xED\x96\x89\xEC\x9E\x90";
        default:                     return "???";
    }
}

const char* GameScreen::CardDesc(CardType c) {
    switch(c) {
        case CardType::BigWolf:      return "\xED\x98\xBC\xEC\x9E\x90 \xEB\xB0\xB0\xEC\x8B\xA0\xED\x95\x98\xEB\xA9\xB4 10\xEC\xA0\x90";
        case CardType::Pacifist:     return "\xEC\xA0\x84\xEC\x9B\x90 \xED\x98\x91\xEB\xA0\xA5\xED\x95\x98\xEB\xA9\xB4 10\xEC\xA0\x90";
        case CardType::Citizen:      return "\xEB\x8F\x85\xEC\x8B\x9D \xEC\x84\xB1\xEA\xB3\xB5\xEC\x8B\x9C 6\xEC\xA0\x90, \xED\x98\x91\xEB\xA0\xA5\xEC\x8B\x9C 4\xEC\xA0\x90";
        case CardType::Helper:       return "\xED\x83\x80\xEC\x9D\xB8 \xEB\x8F\x85\xEC\x8B\x9D \xEC\x84\xB1\xEA\xB3\xB5\xEC\x8B\x9C 7\xEC\xA0\x90";
        case CardType::Psychologist: return "\xED\x88\xAC\xED\x91\x9C \xEC\xA0\x84 \xED\x95\x9C \xEB\xAC\xB8 \xEC\xB9\xB4\xEB\x93\x9C \xED\x99\x95\xEC\x9D\xB8";
        case CardType::Prophet:      return "\xEC\xA7\x80\xEA\xB8\x88 \xEB\xB0\x94\xEB\xA1\x9C \xEC\x84\xA0\xED\x83\x9D\xEC\x9D\x84 \xED\x99\x95\xEC\xA0\x95";
        case CardType::Copycat:      return "\xED\x95\x9C \xEB\xAC\xB8\xEC\x9D\x84 \xEC\xA7\x80\xEB\xAA\xA9\xED\x95\xB4 \xEB\x94\xB0\xEB\x9D\xBC\xEA\xB0\x80\xEA\xB8\xB0";
        case CardType::Gambler:      return "\xEB\xB0\xB0\xEC\x8B\xA0\xEC\x9E\x90 \xEC\x88\x98 \xEC\x98\x88\xEC\xB8\xA1 \xEB\xA7\x9E\xEC\xB6\x94\xEB\xA9\xB4 +5";
        case CardType::Tyrant:       return "\xED\x95\x9C \xEB\xAC\xB8\xEC\x9D\x98 \xEB\x8F\x85\xEC\x8B\x9D \xEB\xB2\x84\xEB\x93\xBC \xEC\xB0\xA8\xEB\x8B\xA8";
        case CardType::TaxCollector: return "\xED\x83\x80\xEC\x9D\xB8 \xEC\xA0\x90\xEC\x88\x98 \xED\x95\xA9\xEA\xB3\x84\xEC\x9D\x98 50% \xED\x9A\x8D\xEB\x93\x9D";
        case CardType::Devil:        return "\xED\x98\xBC\xEC\x9E\x90/\xEC\xA0\x84\xEC\x9B\x90 \xEB\xB0\xB0\xEC\x8B\xA0\xEC\x8B\x9C 10\xEC\xA0\x90";
        case CardType::Performer:    return "\xEB\x8B\xA4\xEC\x9D\x8C \xEB\x9D\xBC\xEC\x9A\xB4\xEB\x93\x9C \xEC\xB9\xB4\xEB\x93\x9C \xEC\xA7\x81\xEC\xA0\x91 \xEC\x84\xA0\xED\x83\x9D";
        default:                     return "";
    }
}

void GameScreen::ProcessMessages() {
    int fromId; NetMessage msg;
    while (net_.PollMessage(fromId, msg)) {
        // Forward to controller if host
        if (ctrl_) ctrl_->OnMessage(fromId, msg);

        switch (msg.type) {
        case MsgType::S_PhaseChange:
            phase_    = (GamePhase)msg.ival[0];
            timer_    = (float)msg.ival[1];
            timerMax_ = msg.ival[1];
            cardSeen_       = false;
            choiceMade_     = false;
            hasAbilityRequest_ = false;
            showPeek_       = false;
            myChoice_       = PlayerChoice::None;
            isBlocked_      = false;
            skipVoted_      = false;
            // copiedTargetId_ is NOT reset here — it persists from AbilityPhase into Decision
            if (phase_ == GamePhase::Decision && prophetLocked_)
                choiceMade_ = true;
            break;

        case MsgType::S_RoundStart:
            roundNum_       = msg.ival[0];
            resultsReady_   = false;
            results_.clear();
            prophetLocked_  = false;
            phase_          = GamePhase::CardDeal;
            cardSeen_       = false;
            choiceMade_     = false;
            hasAbilityRequest_ = false;
            myChoice_       = PlayerChoice::None;
            isBlocked_      = false;
            copiedTargetId_ = -1;
            break;

        case MsgType::S_YourCard:
            myCard_  = (CardType)msg.ival[0];
            cardSeen_ = false;
            break;

        case MsgType::S_AbilityRequest:
            pendingAbility_    = (AbilityReqType)msg.ival[0];
            hasAbilityRequest_ = true;
            if (pendingAbility_ == AbilityReqType::ProphetChoice) {
                // Show cooperate/betray
            }
            break;

        case MsgType::S_AbilityResult:
            // Psychologist peek result
            for (auto& p : state_.players)
                if ((int)p.steamId == msg.ival[0]) peekName_ = p.name;
            peekCard_ = (CardType)msg.ival[1];
            showPeek_ = true;
            break;

        case MsgType::S_Blocked:
            isBlocked_ = true;
            break;

        case MsgType::S_CopiedTarget:
            copiedTargetId_ = msg.ival[0];
            break;

        case MsgType::S_PlayerResult: {
            PlayerResult r;
            r.playerId  = msg.ival[0];
            r.card      = (CardType)msg.ival[1];
            r.choice    = (PlayerChoice)msg.ival[2];
            r.roundScore = msg.ival[3];
            // Parse str: "totalScore|name"
            int total = 0; char name[64] = "";
            sscanf(msg.str, "%d|%63s", &total, name);
            r.totalScore = total;
            r.name       = name;
            results_.push_back(r);
            break;
        }

        case MsgType::S_RoundResultDone:
            resultsReady_ = true;
            phase_ = GamePhase::Result;
            break;

        case MsgType::S_GameOver:
            gameOver_     = true;
            resultsReady_ = true;
            phase_        = GamePhase::GameOver;
            break;

        case MsgType::S_PlayerJoined:
            if (msg.ival[0] < 6) playerNames_[msg.ival[0]] = msg.str;
            break;

        default: break;
        }
    }
}

void GameScreen::Update(float dt) {
    net_.Update();
    ProcessMessages();
    if (ctrl_) ctrl_->Update(dt);
    if (timer_ > 0.f) timer_ -= dt;

    const int SW = GetScreenWidth(), SH = GetScreenHeight();

    if (phase_ == GamePhase::Decision && !choiceMade_ && !isBlocked_) {
        if (ClickedButton(SW/2 - 260, SH/2 + 20, 220, 80)) {
            myChoice_ = PlayerChoice::Cooperate; choiceMade_ = true;
            NetMessage m; m.type = MsgType::C_Choice; m.ival[0] = (int)PlayerChoice::Cooperate;
            net_.Send(m);
        }
        if (ClickedButton(SW/2 + 40, SH/2 + 20, 220, 80)) {
            myChoice_ = PlayerChoice::Betray; choiceMade_ = true;
            NetMessage m; m.type = MsgType::C_Choice; m.ival[0] = (int)PlayerChoice::Betray;
            net_.Send(m);
        }
    }
    if (phase_ == GamePhase::Decision && isBlocked_ && !choiceMade_) {
        myChoice_ = PlayerChoice::Cooperate; choiceMade_ = true;
        NetMessage m; m.type = MsgType::C_Choice; m.ival[0] = (int)PlayerChoice::Cooperate;
        net_.Send(m);
    }
    // 따라쟁이: 대상을 선택했으면 자동으로 더미 선택 전송 (호스트가 EndRound에서 실제 선택으로 덮어씀)
    if (phase_ == GamePhase::Decision && copiedTargetId_ >= 0 && !choiceMade_) {
        myChoice_ = PlayerChoice::Cooperate; choiceMade_ = true;
        NetMessage m; m.type = MsgType::C_Choice; m.ival[0] = (int)PlayerChoice::Cooperate;
        net_.Send(m);
    }

    // Ability phase interactions
    if (phase_ == GamePhase::AbilityPhase && hasAbilityRequest_) {
        if (pendingAbility_ == AbilityReqType::ProphetChoice) {
            if (ClickedButton(SW/2 - 260, SH/2 + 60, 220, 70)) {
                prophetLocked_ = true; hasAbilityRequest_ = false;
                NetMessage m; m.type = MsgType::C_ProphetChoice; m.ival[0] = (int)PlayerChoice::Cooperate;
                net_.Send(m);
            }
            if (ClickedButton(SW/2 + 40, SH/2 + 60, 220, 70)) {
                prophetLocked_ = true; hasAbilityRequest_ = false;
                NetMessage m; m.type = MsgType::C_ProphetChoice; m.ival[0] = (int)PlayerChoice::Betray;
                net_.Send(m);
            }
        }
        if (pendingAbility_ == AbilityReqType::GamblerGuess) {
            // Simple: click number buttons 0-6
            for (int i = 0; i <= (int)state_.players.size(); ++i) {
                if (ClickedButton(SW/2 - 200 + i*60, SH/2 + 60, 50, 50)) {
                    hasAbilityRequest_ = false;
                    NetMessage m; m.type = MsgType::C_GamblerGuess; m.ival[0] = i;
                    net_.Send(m);
                }
            }
        }
        // Target selection (Psychologist, Copycat, Tyrant)
        if (pendingAbility_ == AbilityReqType::PsychologistPeek ||
            pendingAbility_ == AbilityReqType::CopycatTarget     ||
            pendingAbility_ == AbilityReqType::TyrantBlock) {
            int idx = 0;
            for (auto& p : state_.players) {
                if ((int)p.steamId == net_.MyPlayerId()) { idx++; continue; }
                int bx = SW/2 - 200 + (idx % 3) * 140;
                int by = SH/2 + 40  + (idx / 3) * 60;
                if (ClickedButton(bx, by, 120, 48)) {
                    hasAbilityRequest_ = false;
                    NetMessage m; m.type = MsgType::C_AbilityTarget; m.ival[0] = (int)p.steamId;
                    net_.Send(m);
                }
                idx++;
            }
        }
        // Performer card selection
        if (pendingAbility_ == AbilityReqType::PerformerCard) {
            static const CardType cards[] = {
                CardType::BigWolf, CardType::Pacifist, CardType::Citizen,
                CardType::Helper, CardType::Psychologist, CardType::Prophet,
                CardType::Copycat, CardType::Gambler, CardType::Tyrant,
                CardType::TaxCollector, CardType::Devil, CardType::Performer
            };
            for (int i = 0; i < 12; ++i) {
                int bx = SW/2 - 340 + (i % 6) * 115;
                int by = SH/2 + 40  + (i / 6) * 60;
                if (ClickedButton(bx, by, 105, 48)) {
                    hasAbilityRequest_ = false;
                    NetMessage m; m.type = MsgType::C_PerformerCard; m.ival[0] = (int)cards[i];
                    net_.Send(m);
                }
            }
        }
    }

    // Result screen: host advances to next round
    if (phase_ == GamePhase::Result && resultsReady_ && ctrl_) {
        if (ClickedButton(SW/2 - 100, SH - 120, 200, 50)) {
            NetMessage m; m.type = MsgType::C_NextRoundReady;
            net_.SendToPlayer(0, m); // to self (host)
        }
    }
    if (phase_ == GamePhase::GameOver && resultsReady_) {
        if (ClickedButton(SW/2 - 100, SH - 120, 200, 50))
            TransitionTo(ScreenId::Lobby);
    }
}

void GameScreen::Draw() {
    ClearBackground(BG);
    switch (phase_) {
        case GamePhase::CardDeal:    DrawCardReveal();  break;
        case GamePhase::Discussion:  DrawDiscussion();  break;
        case GamePhase::AbilityPhase:DrawAbilityPhase();break;
        case GamePhase::Decision:    DrawDecision();    break;
        case GamePhase::Result:      DrawResult();      break;
        case GamePhase::GameOver:    DrawGameOver();    break;
        default: break;
    }
}

void GameScreen::DrawCardReveal() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[64];
    snprintf(buf, sizeof(buf), "\xEB\x9D\xBC\xEC\x9A\xB4\xEB\x93\x9C %d / %d", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, 40, 22, ACCENT);

    const char* cardLabel = "\xEC\x9D\xB4\xEB\xB2\x88 \xEB\x9D\xBC\xEC\x9A\xB4\xEB\x93\x9C \xEB\x8B\xB9\xEC\x8B\xA0\xEC\x9D\x98 \xEC\xB9\xB4\xEB\x93\x9C";
    KDrawText(cardLabel, SW/2 - KMeasureText(cardLabel, 20)/2, 120, 20, LIGHTGRAY);

    // Card box
    DrawRectangle(SW/2 - 140, 180, 280, 180, PANEL);
    DrawRectangleLines(SW/2 - 140, 180, 280, 180, ACCENT);
    const char* cn = CardName(myCard_);
    KDrawText(cn, SW/2 - KMeasureText(cn, 32)/2, 230, 32, ACCENT);
    const char* cd = CardDesc(myCard_);
    KDrawText(cd, SW/2 - KMeasureText(cd, 15)/2, 295, 15, LIGHTGRAY);

    // 예언자는 카드 확인 화면에서 바로 선택 (능력 요청 수신 후)
    if (hasAbilityRequest_ && pendingAbility_ == AbilityReqType::ProphetChoice) {
        KDrawText("지금 바로 선택을 확정하세요. (이후 변경 불가)", SW/2 - KMeasureText("지금 바로 선택을 확정하세요. (이후 변경 불가)", 17)/2, 390, 17, ACCENT);
        DrawButton("협력", SW/2 - 260, 430, 220, 70, BTN_G);
        DrawButton("독식", SW/2 + 40,  430, 220, 70, BTN_R);
        if (ClickedButton(SW/2 - 260, 430, 220, 70)) {
            prophetLocked_ = true; hasAbilityRequest_ = false; cardSeen_ = true;
            NetMessage m; m.type = MsgType::C_ProphetChoice; m.ival[0] = (int)PlayerChoice::Cooperate;
            net_.Send(m);
        }
        if (ClickedButton(SW/2 + 40, 430, 220, 70)) {
            prophetLocked_ = true; hasAbilityRequest_ = false; cardSeen_ = true;
            NetMessage m; m.type = MsgType::C_ProphetChoice; m.ival[0] = (int)PlayerChoice::Betray;
            net_.Send(m);
        }
        return;
    }

    if (!cardSeen_) {
        DrawButton("확인했습니다", SW/2 - 120, 400, 240, 56, BTN_B);
        if (ClickedButton(SW/2 - 120, 400, 240, 56)) {
            cardSeen_ = true;
            NetMessage m; m.type = MsgType::C_Ready;
            net_.Send(m);
        }
    } else {
        KDrawText("대기 중...", SW/2 - KMeasureText("대기 중...", 18)/2, 480, 18, GRAY);
    }
}

void GameScreen::DrawDiscussion() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[64];
    snprintf(buf, sizeof(buf), "\xEB\x9D\xBC\xEC\x9A\xB4\xEB\x93\x9C %d / %d  |  \xED\x9A\x8C\xEC\x9D\x98 \xEC\x8B\x9C\xEA\xB0\x84", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, 40, 22, ACCENT);

    // Timer
    int secs = (int)timer_;
    snprintf(buf, sizeof(buf), "%d:%02d", secs/60, secs%60);
    Color tc = timer_ < 30 ? RED : WHITE;
    KDrawText(buf, SW/2 - KMeasureText(buf, 64)/2, SH/2 - 60, 64, tc);

    const char* chatLabel = "자유롭게 대화하세요";
    KDrawText(chatLabel, SW/2 - KMeasureText(chatLabel, 20)/2, SH/2 + 30, 20, GRAY);

    // 건너뛰기 버튼 (전원 동의 시 즉시 다음 단계)
    if (!skipVoted_) {
        DrawButton("건너뛰기 >>", SW/2 - 90, SH/2 + 70, 180, 44, {80, 80, 100, 255});
        if (ClickedButton(SW/2 - 90, SH/2 + 70, 180, 44)) {
            skipVoted_ = true;
            NetMessage m; m.type = MsgType::C_SkipTimer;
            net_.Send(m);
        }
    } else {
        KDrawText("건너뛰기 요청됨 (전원 동의 시 진행)", SW/2 - KMeasureText("건너뛰기 요청됨 (전원 동의 시 진행)", 15)/2, SH/2 + 82, 15, GRAY);
    }

    // Scoreboard
    int startX = SW/2 - 300;
    for (int i = 0; i < (int)state_.players.size(); ++i) {
        KDrawText(state_.players[i].name.c_str(), startX + i*120, SH - 80, 16, WHITE);
        snprintf(buf, sizeof(buf), "%d\xEC\xA0\x90", state_.players[i].totalScore);
        KDrawText(buf, startX + i*120, SH - 58, 16, ACCENT);
    }
}

void GameScreen::DrawAbilityPhase() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[64];
    snprintf(buf, sizeof(buf), "\xEB\x9D\xBC\xEC\x9A\xB4\xEB\x93\x9C %d / %d  |  \xEB\x8A\xA5\xEB\xA0\xA5 \xEC\x82\xAC\xEC\x9A\xA9", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, 40, 22, ACCENT);

    if (!hasAbilityRequest_) {
        const char* waitLabel = "\xEB\x8C\x80\xEA\xB8\xB0 \xEC\xA4\x91...";
        KDrawText(waitLabel, SW/2 - KMeasureText(waitLabel, 22)/2, SH/2 - 20, 22, GRAY);
        return;
    }

    if (showPeek_) {
        char pb[256];
        snprintf(pb, sizeof(pb), "%s \xEC\x9D\x98 \xEC\xB9\xB4\xEB\x93\x9C: %s", peekName_.c_str(), CardName(peekCard_));
        DrawRectangle(SW/2 - 200, SH/2 - 60, 400, 80, PANEL);
        KDrawText(pb, SW/2 - KMeasureText(pb, 20)/2, SH/2 - 30, 20, ACCENT);
        const char* okLabel = "\xED\x99\x95\xEC\x9D\xB8";
        DrawButton(okLabel, SW/2 - 60, SH/2 + 40, 120, 44, BTN_B);
        if (ClickedButton(SW/2 - 60, SH/2 + 40, 120, 44)) showPeek_ = false;
        return;
    }

    const char* abilityLabel = "";
    switch (pendingAbility_) {
        case AbilityReqType::ProphetChoice:    abilityLabel = "\xEC\x98\x88\xEC\x96\xB8\xEC\x9E\x90: \xEC\xA7\x80\xEA\xB8\x88 \xEC\x84\xA0\xED\x83\x9D\xEC\x9D\x84 \xED\x99\x95\xEC\xA0\x95\xED\x95\x98\xEC\x84\xB8\xEC\x9A\x94"; break;
        case AbilityReqType::PsychologistPeek: abilityLabel = "\xEC\x8B\xAC\xEB\xA6\xAC\xED\x95\x99\xEC\x9E\x90: \xEC\xB9\xB4\xEB\x93\x9C\xEB\xA5\xBC \xED\x99\x95\xEC\x9D\xB8\xED\x95\xA0 \xED\x94\x8C\xEB\xA0\x88\xEC\x9D\xB4\xEC\x96\xB4 \xEC\x84\xA0\xED\x83\x9D"; break;
        case AbilityReqType::CopycatTarget:    abilityLabel = "\xEB\x94\xB0\xEB\x9D\xBC\xEC\x9F\x81\xEC\x9D\xB4: \xEB\x94\xB0\xEB\x9D\xBC\xEA\xB0\x88 \xED\x94\x8C\xEB\xA0\x88\xEC\x9D\xB4\xEC\x96\xB4 \xEC\x84\xA0\xED\x83\x9D"; break;
        case AbilityReqType::TyrantBlock:      abilityLabel = "\xED\x8F\xAD\xEA\xB5\xB0: \xEB\x8F\x85\xEC\x8B\x9D\xEC\x9D\x84 \xEB\xA7\x89\xEC\x9D\x84 \xED\x94\x8C\xEB\xA0\x88\xEC\x9D\xB4\xEC\x96\xB4 \xEC\x84\xA0\xED\x83\x9D"; break;
        case AbilityReqType::PerformerCard:    abilityLabel = "\xEC\x88\x98\xED\x96\x89\xEC\x9E\x90: \xEB\x8B\xA4\xEC\x9D\x8C \xEB\x9D\xBC\xEC\x9A\xB4\xEB\x93\x9C \xEC\xB9\xB4\xEB\x93\x9C \xEC\x84\xA0\xED\x83\x9D"; break;
        case AbilityReqType::GamblerGuess:     abilityLabel = "\xEB\x8F\x84\xEB\xB0\x95\xEB\x80\xBD: \xEC\x9D\xB4\xEB\xB2\x88 \xEB\xB0\xB0\xEC\x8B\xA0\xEC\x9E\x90 \xEC\x88\x98\xEB\xA5\xBC \xEC\x98\x88\xEC\xB8\xA1\xED\x95\x98\xEC\x84\xB8\xEC\x9A\x94"; break;
    }
    KDrawText(abilityLabel, SW/2 - KMeasureText(abilityLabel, 20)/2, SH/2 - 60, 20, ACCENT);

    // Prophet: cooperate/betray buttons
    if (pendingAbility_ == AbilityReqType::ProphetChoice) {
        DrawButton("\xED\x98\x91\xEB\xA0\xA5", SW/2 - 260, SH/2 + 60, 220, 70, BTN_G);
        DrawButton("\xEB\x8F\x85\xEC\x8B\x9D", SW/2 + 40,  SH/2 + 60, 220, 70, BTN_R);
    }
    // Gambler: number buttons
    if (pendingAbility_ == AbilityReqType::GamblerGuess) {
        for (int i = 0; i <= (int)state_.players.size(); ++i) {
            char nb[4]; snprintf(nb, sizeof(nb), "%d", i);
            DrawButton(nb, SW/2 - 200 + i*60, SH/2 + 60, 50, 50, BTN_B);
        }
    }
    // Target selection
    if (pendingAbility_ == AbilityReqType::PsychologistPeek ||
        pendingAbility_ == AbilityReqType::CopycatTarget     ||
        pendingAbility_ == AbilityReqType::TyrantBlock) {
        int idx = 0;
        for (auto& p : state_.players) {
            if ((int)p.steamId == net_.MyPlayerId()) { idx++; continue; }
            int bx = SW/2 - 200 + (idx % 3) * 140;
            int by = SH/2 + 40  + (idx / 3) * 60;
            DrawButton(p.name.c_str(), bx, by, 120, 48, BTN_B);
            idx++;
        }
    }
    // Performer: card grid
    if (pendingAbility_ == AbilityReqType::PerformerCard) {
        static const CardType cards[] = {
            CardType::BigWolf, CardType::Pacifist, CardType::Citizen,
            CardType::Helper, CardType::Psychologist, CardType::Prophet,
            CardType::Copycat, CardType::Gambler, CardType::Tyrant,
            CardType::TaxCollector, CardType::Devil, CardType::Performer
        };
        for (int i = 0; i < 12; ++i) {
            int bx = SW/2 - 340 + (i % 6) * 115;
            int by = SH/2 + 40  + (i / 6) * 60;
            DrawButton(CardName(cards[i]), bx, by, 105, 48, PANEL);
        }
    }
}

void GameScreen::DrawDecision() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[64];
    snprintf(buf, sizeof(buf), "\xEB\x9D\xBC\xEC\x9A\xB4\xEB\x93\x9C %d / %d  |  \xEA\xB2\xB0\xEC\xA0\x95", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, 40, 22, ACCENT);

    const char* silentLabel = "\xEB\xA7\x90\xED\x95\x98\xEC\xA7\x80 \xEB\xA7\x88\xEC\xA0\x84.";
    KDrawText(silentLabel, SW/2 - KMeasureText(silentLabel, 18)/2, 90, 18, BTN_R);

    int secs = (int)timer_;
    snprintf(buf, sizeof(buf), "%d", secs);
    Color tc = timer_ < 10 ? RED : WHITE;
    KDrawText(buf, SW/2 - KMeasureText(buf, 80)/2, SH/2 - 100, 80, tc);

    if (isBlocked_) {
        const char* blockedLabel = "\xED\x8F\xAD\xEA\xB5\xB0\xEC\x97\x90\xEA\xB2\x8C \xEB\x8F\x85\xEC\x8B\x9D\xEC\x9D\xB4 \xEC\xB0\xA8\xEB\x8B\xA8\xEB\x90\x98\xEC\x97\x88\xEC\x8A\xB5\xEB\x8B\x88\xEB\x8B\xA4.";
        KDrawText(blockedLabel, SW/2 - KMeasureText(blockedLabel, 18)/2, SH/2 + 10, 18, BTN_R);
        const char* autoLabel = "\xEC\x9E\x90\xEB\x8F\x99\xEC\x9C\xBC\xEB\xA1\x9C \xED\x98\x91\xEB\xA0\xA5\xEC\x9D\xB4 \xEC\x84\xA0\xED\x83\x9D\xEB\x90\xA9\xEB\x8B\x88\xEB\x8B\xA4.";
        KDrawText(autoLabel, SW/2 - KMeasureText(autoLabel, 18)/2, SH/2 + 36, 18, GRAY);
    } else if (copiedTargetId_ >= 0) {
        char cb[256];
        const char* tname = (copiedTargetId_ < 6) ? playerNames_[copiedTargetId_].c_str() : "?";
        snprintf(cb, sizeof(cb), "\xEB\x94\xB0\xEB\x9D\xBC\xEC\x9F\x81\xEC\x9D\xB4: %s \xEC\x9D\x98 \xEC\x84\xA0\xED\x83\x9D\xEC\x9D\x84 \xEB\x94\xB0\xEB\x9D\xBC\xEA\xB0\x91\xEB\x8B\x88\xEB\x8B\xA4.", tname);
        KDrawText(cb, SW/2 - KMeasureText(cb, 18)/2, SH/2 + 10, 18, ACCENT);
    } else if (!choiceMade_) {
        DrawButton("\xED\x98\x91\xEB\xA0\xA5", SW/2 - 260, SH/2 + 20, 220, 80, BTN_G);
        DrawButton("\xEB\x8F\x85\xEC\x8B\x9D", SW/2 + 40,  SH/2 + 20, 220, 80, BTN_R);
    } else {
        const char* chosen = (myChoice_ == PlayerChoice::Betray)
            ? "\xEB\x8F\x85\xEC\x8B\x9D \xEC\x84\xA0\xED\x83\x9D\xEB\x90\xA8"
            : "\xED\x98\x91\xEB\xA0\xA5 \xEC\x84\xA0\xED\x83\x9D\xEB\x90\xA8";
        Color cc = (myChoice_ == PlayerChoice::Betray) ? BTN_R : BTN_G;
        KDrawText(chosen, SW/2 - KMeasureText(chosen, 24)/2, SH/2 + 40, 24, cc);
    }
}

void GameScreen::DrawResult() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[64];
    snprintf(buf, sizeof(buf), "\xEB\x9D\xBC\xEC\x9A\xB4\xEB\x93\x9C %d  \xEA\xB2\xB0\xEA\xB3\xBC", roundNum_);
    KDrawText(buf, SW/2 - KMeasureText(buf, 28)/2, 40, 28, ACCENT);

    if (!resultsReady_) {
        const char* calcLabel = "\xEA\xB2\xB0\xEA\xB3\xBC \xEC\x9E\x91\xEC\x84\xB1 \xEC\xA4\x91...";
        KDrawText(calcLabel, SW/2 - KMeasureText(calcLabel, 22)/2, SH/2, 22, GRAY);
        return;
    }

    // Sort by totalScore desc
    std::vector<int> order(results_.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b){
        return results_[a].totalScore > results_[b].totalScore;
    });

    int betrayCount = 0;
    for (auto& r : results_) if (r.choice == PlayerChoice::Betray) betrayCount++;

    char bc[64]; snprintf(bc, sizeof(bc), "\xEB\xB0\xB0\xEC\x8B\xA0\xEC\x9E\x90: %d\xEB\xAA\x85", betrayCount);
    KDrawText(bc, SW/2 - KMeasureText(bc, 18)/2, 90, 18, betrayCount == 1 ? BTN_R : GRAY);

    for (int i = 0; i < (int)order.size(); ++i) {
        auto& r = results_[order[i]];
        int ry = 140 + i * 70;
        DrawRectangle(SW/2 - 320, ry, 640, 58, PANEL);

        // Rank
        snprintf(buf, sizeof(buf), "%d.", i+1);
        KDrawText(buf, SW/2 - 305, ry + 18, 18, LIGHTGRAY);

        // Name
        KDrawText(r.name.c_str(), SW/2 - 270, ry + 18, 18, WHITE);

        // Card
        KDrawText(CardName(r.card), SW/2 - 100, ry + 18, 16, ACCENT);

        // Choice
        const char* ch = (r.choice == PlayerChoice::Betray)
            ? "\xEB\x8F\x85\xEC\x8B\x9D"
            : "\xED\x98\x91\xEB\xA0\xA5";
        Color cc = (r.choice == PlayerChoice::Betray) ? BTN_R : BTN_G;
        KDrawText(ch, SW/2 + 60, ry + 18, 16, cc);

        // Round score
        snprintf(buf, sizeof(buf), "%+d", r.roundScore);
        Color sc = r.roundScore > 0 ? BTN_G : (r.roundScore < 0 ? BTN_R : GRAY);
        KDrawText(buf, SW/2 + 130, ry + 18, 18, sc);

        // Total
        snprintf(buf, sizeof(buf), "\xEB\x88\x84\xEC\xA0\x81 %d", r.totalScore);
        KDrawText(buf, SW/2 + 200, ry + 18, 16, WHITE);
    }

    if (ctrl_) {
        const char* nextLabel = "\xEB\x8B\xA4\xEC\x9D\x8C \xEB\x9D\xBC\xEC\x9A\xB4\xEB\x93\x9C";
        DrawButton(nextLabel, SW/2 - 100, SH - 120, 200, 50, BTN_B);
    } else {
        const char* waitLabel = "\xED\x98\xB8\xEC\x8A\xA4\xED\x8A\xB8\xEC\x9D\x98 \xEC\xA7\x84\xED\x96\x89\xEC\x9D\x84 \xEA\xB8\xB0\xEB\x8B\xA4\xEB\xA6\xAC\xEC\x84\xB8\xEC\x9A\x94...";
        KDrawText(waitLabel, SW/2 - KMeasureText(waitLabel, 16)/2, SH - 100, 16, GRAY);
    }
}

void GameScreen::DrawGameOver() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    const char* gameOverLabel = "\xEA\xB2\x8C\xEC\x9E\x84 \xEC\xA2\x85\xEB\xA3\x8C";
    KDrawText(gameOverLabel, SW/2 - KMeasureText(gameOverLabel, 40)/2, 60, 40, ACCENT);

    if (!resultsReady_) return;

    std::vector<int> order(results_.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b){
        return results_[a].totalScore > results_[b].totalScore;
    });

    char buf[64];
    for (int i = 0; i < (int)order.size(); ++i) {
        auto& r = results_[order[i]];
        int ry = 160 + i * 72;
        DrawRectangle(SW/2 - 280, ry, 560, 58, PANEL);
        snprintf(buf, sizeof(buf), "%d\xEC\x9C\x84  %s  %d\xEC\xA0\x90", i+1, r.name.c_str(), r.totalScore);
        Color tc = (i == 0) ? ACCENT : WHITE;
        KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, ry + 16, 22, tc);
    }
    const char* lobbyLabel = "\xEB\xA1\x9C\xEB\xB9\x84\xEB\xA1\x9C";
    DrawButton(lobbyLabel, SW/2 - 100, SH - 120, 200, 50, BTN_B);
}
