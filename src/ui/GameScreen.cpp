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
        default:                     return "???";
    }
}

const char* GameScreen::CardDesc(CardType c) {
    switch(c) {
        case CardType::BigWolf:      return "혼자 배신하면 10점";
        case CardType::Pacifist:     return "전원 협력하면 10점";
        case CardType::Citizen:      return "독식 성공시 6점, 협력시 4점";
        case CardType::Helper:       return "타인 독식 성공시 7점";
        case CardType::Psychologist: return "투표 전 한 명 카드 확인";
        case CardType::Prophet:      return "지금 바로 선택을 확정";
        case CardType::Copycat:      return "한 명을 지목해 따라가기";
        case CardType::Gambler:      return "배신자 수 예측 맞추면 +5";
        case CardType::Tyrant:       return "한 명의 독식 버튼 차단";
        case CardType::TaxCollector: return "타인 점수 합계의 50% 획득";
        case CardType::Devil:        return "혼자/전원 배신시 10점";
        case CardType::Performer:    return "다음 라운드 카드 직접 선택";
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
            // copiedTargetId_ 는 여기서 초기화하지 않음 — AbilityPhase에서 설정된 값이 Decision까지 유지돼야 함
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

    if (phase_ == GamePhase::Decision && !choiceMade_ && !isBlocked_ && copiedTargetId_ < 0) {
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
    snprintf(buf, sizeof(buf), "라운드 %d / %d", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, 40, 22, ACCENT);

    const char* cardLabel = "이번 라운드 당신의 카드";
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
    snprintf(buf, sizeof(buf), "라운드 %d / %d  |  회의 시간", roundNum_, TOTAL_ROUNDS);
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
        snprintf(buf, sizeof(buf), "%d점", state_.players[i].totalScore);
        KDrawText(buf, startX + i*120, SH - 58, 16, ACCENT);
    }
}

void GameScreen::DrawAbilityPhase() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[64];
    snprintf(buf, sizeof(buf), "라운드 %d / %d  |  능력 사용", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, 40, 22, ACCENT);

    if (!hasAbilityRequest_) {
        const char* waitLabel = "대기 중...";
        KDrawText(waitLabel, SW/2 - KMeasureText(waitLabel, 22)/2, SH/2 - 20, 22, GRAY);
        return;
    }

    if (showPeek_) {
        char pb[256];
        snprintf(pb, sizeof(pb), "%s 의 카드: %s", peekName_.c_str(), CardName(peekCard_));
        DrawRectangle(SW/2 - 200, SH/2 - 60, 400, 80, PANEL);
        KDrawText(pb, SW/2 - KMeasureText(pb, 20)/2, SH/2 - 30, 20, ACCENT);
        const char* okLabel = "확인";
        DrawButton(okLabel, SW/2 - 60, SH/2 + 40, 120, 44, BTN_B);
        if (ClickedButton(SW/2 - 60, SH/2 + 40, 120, 44)) showPeek_ = false;
        return;
    }

    const char* abilityLabel = "";
    switch (pendingAbility_) {
        case AbilityReqType::ProphetChoice:    abilityLabel = "예언자: 지금 선택을 확정하세요"; break;
        case AbilityReqType::PsychologistPeek: abilityLabel = "심리학자: 카드를 확인할 플레이어 선택"; break;
        case AbilityReqType::CopycatTarget:    abilityLabel = "따라쟁이: 따라갈 플레이어 선택"; break;
        case AbilityReqType::TyrantBlock:      abilityLabel = "폭군: 독식을 막을 플레이어 선택"; break;
        case AbilityReqType::PerformerCard:    abilityLabel = "수행자: 다음 라운드 카드 선택"; break;
        case AbilityReqType::GamblerGuess:     abilityLabel = "도박꾼: 이번 배신자 수를 예측하세요"; break;
    }
    KDrawText(abilityLabel, SW/2 - KMeasureText(abilityLabel, 20)/2, SH/2 - 60, 20, ACCENT);

    // Prophet: cooperate/betray buttons
    if (pendingAbility_ == AbilityReqType::ProphetChoice) {
        DrawButton("협력", SW/2 - 260, SH/2 + 60, 220, 70, BTN_G);
        DrawButton("독식", SW/2 + 40,  SH/2 + 60, 220, 70, BTN_R);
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
    snprintf(buf, sizeof(buf), "라운드 %d / %d  |  결정", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, 40, 22, ACCENT);

    const char* silentLabel = "말하지 마세요.";
    KDrawText(silentLabel, SW/2 - KMeasureText(silentLabel, 18)/2, 90, 18, BTN_R);

    int secs = (int)timer_;
    snprintf(buf, sizeof(buf), "%d", secs);
    Color tc = timer_ < 10 ? RED : WHITE;
    KDrawText(buf, SW/2 - KMeasureText(buf, 80)/2, SH/2 - 100, 80, tc);

    if (isBlocked_) {
        const char* blockedLabel = "폭군에게 독식이 차단되었습니다.";
        KDrawText(blockedLabel, SW/2 - KMeasureText(blockedLabel, 18)/2, SH/2 + 10, 18, BTN_R);
        const char* autoLabel = "자동으로 협력이 선택됩니다.";
        KDrawText(autoLabel, SW/2 - KMeasureText(autoLabel, 18)/2, SH/2 + 36, 18, GRAY);
    } else if (copiedTargetId_ >= 0) {
        char cb[256];
        const char* tname = (copiedTargetId_ < 6) ? playerNames_[copiedTargetId_].c_str() : "?";
        snprintf(cb, sizeof(cb), "따라쟁이: %s 의 선택을 따라갑니다.", tname);
        KDrawText(cb, SW/2 - KMeasureText(cb, 18)/2, SH/2 + 10, 18, ACCENT);
    } else if (!choiceMade_) {
        DrawButton("협력", SW/2 - 260, SH/2 + 20, 220, 80, BTN_G);
        DrawButton("독식", SW/2 + 40,  SH/2 + 20, 220, 80, BTN_R);
    } else {
        const char* chosen = (myChoice_ == PlayerChoice::Betray) ? "독식 선택됨" : "협력 선택됨";
        Color cc = (myChoice_ == PlayerChoice::Betray) ? BTN_R : BTN_G;
        KDrawText(chosen, SW/2 - KMeasureText(chosen, 24)/2, SH/2 + 40, 24, cc);
    }
}

void GameScreen::DrawResult() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[64];
    snprintf(buf, sizeof(buf), "라운드 %d  결과", roundNum_);
    KDrawText(buf, SW/2 - KMeasureText(buf, 28)/2, 40, 28, ACCENT);

    if (!resultsReady_) {
        const char* calcLabel = "결과 작성 중...";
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

    char bc[64]; snprintf(bc, sizeof(bc), "배신자: %d명", betrayCount);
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
        const char* ch = (r.choice == PlayerChoice::Betray) ? "독식" : "협력";
        Color cc = (r.choice == PlayerChoice::Betray) ? BTN_R : BTN_G;
        KDrawText(ch, SW/2 + 60, ry + 18, 16, cc);

        // Round score
        snprintf(buf, sizeof(buf), "%+d", r.roundScore);
        Color sc = r.roundScore > 0 ? BTN_G : (r.roundScore < 0 ? BTN_R : GRAY);
        KDrawText(buf, SW/2 + 130, ry + 18, 18, sc);

        // Total
        snprintf(buf, sizeof(buf), "누적 %d", r.totalScore);
        KDrawText(buf, SW/2 + 200, ry + 18, 16, WHITE);
    }

    if (ctrl_) {
        const char* nextLabel = "다음 라운드";
        DrawButton(nextLabel, SW/2 - 100, SH - 120, 200, 50, BTN_B);
    } else {
        const char* waitLabel = "호스트의 진행을 기다리세요...";
        KDrawText(waitLabel, SW/2 - KMeasureText(waitLabel, 16)/2, SH - 100, 16, GRAY);
    }
}

void GameScreen::DrawGameOver() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    const char* gameOverLabel = "게임 종료";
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
        snprintf(buf, sizeof(buf), "%d위  %s  %d점", i+1, r.name.c_str(), r.totalScore);
        Color tc = (i == 0) ? ACCENT : WHITE;
        KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, ry + 16, 22, tc);
    }
    const char* lobbyLabel = "로비로";
    DrawButton(lobbyLabel, SW/2 - 100, SH - 120, 200, 50, BTN_B);
}
