#include "GameScreen.h"
#include "raylib.h"
#include "KFont.h"
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <numeric>

static const Color BG       = {20,  20,  35,  255};
static const Color PANEL    = {35,  40,  60,  255};
static const Color PANEL2   = {45,  52,  78,  255};
static const Color ACCENT   = {220, 170, 30,  255};
static const Color BTN_G    = {50,  180, 80,  255};
static const Color BTN_R    = {200, 60,  60,  255};
static const Color BTN_B    = {60,  120, 220, 255};
static const Color DIMMED   = {100, 100, 120, 255};
static const Color WARN     = {220, 80,  40,  255};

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
        case CardType::Helper:       return "타인 단독 배신 성공시 7점";
        case CardType::Psychologist: return "능력: 회의 전 한 명의 카드를 몰래 확인";
        case CardType::Prophet:      return "능력: 카드를 받는 즉시 선택을 확정 (변경 불가)";
        case CardType::Copycat:      return "능력: 한 명을 지목해 그 사람의 선택을 자동으로 복사";
        case CardType::Gambler:      return "능력: 이번 배신자 수 예측 — 맞추면 +5점, 틀리면 -2점";
        case CardType::Tyrant:       return "능력: 한 명의 독식 버튼을 비활성화";
        case CardType::TaxCollector: return "능력: 다른 플레이어 점수 합계의 50% 획득";
        case CardType::Devil:        return "혼자 배신 OR 전원 배신 시 10점, 그 외 0점";
        case CardType::Performer:    return "능력: 다음 라운드 카드를 미리 선택 (5라운드 제외)";
        default:                     return "";
    }
}

// 카드 점수 규칙 요약 (2줄)
static void CardScoreLines(CardType c, char* line1, char* line2, int sz) {
    switch(c) {
        case CardType::BigWolf:
            snprintf(line1, sz, "혼자 배신 성공: 10점  |  전원 협력: 2점");
            snprintf(line2, sz, "배신자 2명 이상(협력): 2점  |  타인 단독 배신: -3점");
            break;
        case CardType::Pacifist:
            snprintf(line1, sz, "전원 협력: 10점  |  혼자 배신 성공: 2점");
            snprintf(line2, sz, "배신자 2명 이상(협력): 2점  |  타인 단독 배신: -3점");
            break;
        case CardType::Citizen:
            snprintf(line1, sz, "혼자 배신 성공: 6점  |  전원 협력: 4점");
            snprintf(line2, sz, "배신자 2명 이상(협력): 2점  |  타인/본인 배신 실패: 0점");
            break;
        case CardType::Helper:
            snprintf(line1, sz, "타인 단독 배신 성공: 7점  |  전원 협력: 0점");
            snprintf(line2, sz, "배신자 2명 이상(협력): 2점  |  혼자 배신 성공: 2점");
            break;
        case CardType::Psychologist:
            snprintf(line1, sz, "혼자 배신 성공: 5점  |  전원 협력: 4점");
            snprintf(line2, sz, "배신자 2명 이상(협력): 2점  |  타인 단독 배신: -1점");
            break;
        case CardType::Prophet:
            snprintf(line1, sz, "혼자 배신 성공: 10점  |  전원 협력: 5점");
            snprintf(line2, sz, "배신자 2명 이상(협력): 2점  |  타인 단독 배신: 0점");
            break;
        case CardType::Copycat:
            snprintf(line1, sz, "지목한 사람의 선택을 그대로 복사");
            snprintf(line2, sz, "독식 복사 시(단독 불가): 2점  |  협력 복사: 일반 협력 점수");
            break;
        case CardType::Gambler:
            snprintf(line1, sz, "기본 점수는 시민과 동일");
            snprintf(line2, sz, "배신자 수 예측 정확: +5점  |  틀리면: -2점");
            break;
        case CardType::Tyrant:
            snprintf(line1, sz, "혼자 배신 성공: 6점  |  전원 협력: 0점");
            snprintf(line2, sz, "배신자 2명 이상(협력): 2점  |  타인 단독 배신: -2점");
            break;
        case CardType::TaxCollector:
            snprintf(line1, sz, "본인 선택과 무관하게 타인 점수 합산의 50%");
            snprintf(line2, sz, "타인이 많이 벌수록 유리 — 협력 분위기가 최상");
            break;
        case CardType::Devil:
            snprintf(line1, sz, "혼자 배신: 10점  |  전원 배신: 10점");
            snprintf(line2, sz, "그 외 모든 상황: 0점 (배신자 2명 이상이면 0점)");
            break;
        case CardType::Performer:
            snprintf(line1, sz, "혼자 배신 성공: 4점  |  전원 협력: 2점");
            snprintf(line2, sz, "5라운드에는 시민 카드로 강제 교체됨");
            break;
        default:
            snprintf(line1, sz, ""); snprintf(line2, sz, "");
    }
}

// 우상단 내 카드 미니 패널
void GameScreen::DrawMyCardPanel() {
    const int SW = GetScreenWidth();
    const int px = SW - 210, py = 8, pw = 200, ph = 72;
    DrawRectangle(px, py, pw, ph, PANEL2);
    DrawRectangleLines(px, py, pw, ph, ACCENT);

    const char* myLabel = "내 카드";
    KDrawText(myLabel, px + 8, py + 6, 13, DIMMED);
    KDrawText(CardName(myCard_), px + 8, py + 22, 22, ACCENT);
    KDrawText(CardDesc(myCard_), px + 8, py + 48, 12, LIGHTGRAY);

    if (prophetLocked_) {
        const char* pLabel = (myChoice_ == PlayerChoice::Betray) ? "[예언: 독식]" : "[예언: 협력]";
        Color pc = (myChoice_ == PlayerChoice::Betray) ? BTN_R : BTN_G;
        KDrawText(pLabel, px + 8, py + 48, 13, pc);
    }
}

// 하단 점수판
void GameScreen::DrawScoreboard() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    int n = (int)state_.players.size();
    if (n == 0) return;

    int barH = 48;
    DrawRectangle(0, SH - barH, SW, barH, {15, 15, 28, 220});
    DrawLine(0, SH - barH, SW, SH - barH, DIMMED);

    int slotW = SW / n;
    for (int i = 0; i < n; ++i) {
        auto& p = state_.players[i];
        bool isMe = ((int)p.steamId == net_.MyPlayerId());
        int sx = i * slotW;

        if (isMe) DrawRectangle(sx, SH - barH, slotW, barH, {50, 50, 80, 180});

        char scoreBuf[32];
        snprintf(scoreBuf, sizeof(scoreBuf), "%d점", p.totalScore);
        Color nameCol = isMe ? ACCENT : WHITE;
        KDrawText(p.name.c_str(), sx + 8, SH - barH + 6, 14, nameCol);
        KDrawText(scoreBuf, sx + 8, SH - barH + 26, 14, ACCENT);
    }
}

void GameScreen::ProcessMessages() {
    int fromId; NetMessage msg;
    while (net_.PollMessage(fromId, msg)) {
        if (ctrl_) ctrl_->OnMessage(fromId, msg);

        switch (msg.type) {
        case MsgType::S_PhaseChange:
            phase_    = (GamePhase)msg.ival[0];
            timer_    = (float)msg.ival[1];
            timerMax_ = msg.ival[1];
            cardSeen_          = false;
            choiceMade_        = false;
            hasAbilityRequest_ = false;
            showPeek_          = false;
            skipVoted_         = false;
            // isBlocked_ / copiedTargetId_ / myChoice_(예언자) 는 AbilityPhase → Decision 사이에 유지
            if (!prophetLocked_)
                myChoice_ = PlayerChoice::None;
            if (phase_ == GamePhase::Decision && prophetLocked_) {
                // 예언자: 확정된 선택으로 즉시 C_Choice 전송 (GameController choicesIn_ 카운팅용)
                choiceMade_ = true;
                NetMessage m; m.type = MsgType::C_Choice; m.ival[0] = (int)myChoice_;
                net_.Send(m);
            }
            break;

        case MsgType::S_RoundStart:
            roundNum_          = msg.ival[0];
            resultsReady_      = false;
            results_.clear();
            prophetLocked_     = false;
            phase_             = GamePhase::CardDeal;
            cardSeen_          = false;
            choiceMade_        = false;
            hasAbilityRequest_ = false;
            myChoice_          = PlayerChoice::None;
            isBlocked_         = false;
            copiedTargetId_    = -1;
            beingWatched_      = false;
            break;

        case MsgType::S_YourCard:
            myCard_   = (CardType)msg.ival[0];
            cardSeen_ = false;
            break;

        case MsgType::S_AbilityRequest:
            pendingAbility_    = (AbilityReqType)msg.ival[0];
            hasAbilityRequest_ = true;
            break;

        case MsgType::S_AbilityResult:
            for (auto& p : state_.players)
                if ((int)p.steamId == msg.ival[0]) peekName_ = p.name;
            peekCard_ = (CardType)msg.ival[1];
            showPeek_ = true;
            break;

        case MsgType::S_Blocked:
            isBlocked_ = true;
            break;

        case MsgType::S_BeingWatched:
            beingWatched_ = true;
            break;

        case MsgType::S_CopiedTarget:
            copiedTargetId_ = msg.ival[0];
            break;

        case MsgType::S_PlayerResult: {
            PlayerResult r;
            r.playerId   = msg.ival[0];
            r.card       = (CardType)msg.ival[1];
            r.choice     = (PlayerChoice)msg.ival[2];
            r.roundScore = msg.ival[3];
            int total = 0; char name[64] = ""; int gGuess = -1;
            sscanf(msg.str, "%d|%63[^|]|%d", &total, name, &gGuess);
            r.totalScore    = total;
            r.name          = name;
            r.gamblerGuess  = gGuess;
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

    // 결정: 일반 선택 (차단/따라쟁이가 아닐 때만 버튼 클릭 처리)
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
    // 폭군에 의해 차단: 자동 협력
    if (phase_ == GamePhase::Decision && isBlocked_ && !choiceMade_) {
        myChoice_ = PlayerChoice::Cooperate; choiceMade_ = true;
        NetMessage m; m.type = MsgType::C_Choice; m.ival[0] = (int)PlayerChoice::Cooperate;
        net_.Send(m);
    }
    // 따라쟁이: 자동 더미 선택 전송 (호스트가 EndRound에서 실제 선택으로 덮어씀)
    if (phase_ == GamePhase::Decision && copiedTargetId_ >= 0 && !choiceMade_) {
        myChoice_ = PlayerChoice::Cooperate; choiceMade_ = true;
        NetMessage m; m.type = MsgType::C_Choice; m.ival[0] = (int)PlayerChoice::Cooperate;
        net_.Send(m);
    }

    // 능력 단계 인터랙션 — Draw 함수와 좌표를 반드시 일치시켜야 함
    if (phase_ == GamePhase::AbilityPhase && hasAbilityRequest_) {
        if (pendingAbility_ == AbilityReqType::ProphetChoice) {
            // Draw: (SW/2-260, SH/2+20, 220, 70)
            if (ClickedButton(SW/2 - 260, SH/2 + 20, 220, 70)) {
                prophetLocked_ = true; hasAbilityRequest_ = false;
                myChoice_ = PlayerChoice::Cooperate;
                NetMessage m; m.type = MsgType::C_ProphetChoice; m.ival[0] = (int)PlayerChoice::Cooperate;
                net_.Send(m);
            }
            if (ClickedButton(SW/2 + 40, SH/2 + 20, 220, 70)) {
                prophetLocked_ = true; hasAbilityRequest_ = false;
                myChoice_ = PlayerChoice::Betray;
                NetMessage m; m.type = MsgType::C_ProphetChoice; m.ival[0] = (int)PlayerChoice::Betray;
                net_.Send(m);
            }
        }
        if (pendingAbility_ == AbilityReqType::GamblerGuess) {
            // Draw: SW/2-(n+1)*30+i*60, SH/2+60, 50, 50
            int n = (int)state_.players.size();
            for (int i = 0; i <= n; ++i) {
                if (ClickedButton(SW/2 - (n+1)*30 + i*60, SH/2 + 60, 50, 50)) {
                    hasAbilityRequest_ = false;
                    NetMessage m; m.type = MsgType::C_GamblerGuess; m.ival[0] = i;
                    net_.Send(m);
                }
            }
        }
        // Target selection — Draw: bx=SW/2-200+(idx%3)*150, by=SH/2+34+(idx/3)*60, 130x48
        if (pendingAbility_ == AbilityReqType::PsychologistPeek ||
            pendingAbility_ == AbilityReqType::CopycatTarget     ||
            pendingAbility_ == AbilityReqType::TyrantBlock) {
            int idx = 0;
            for (auto& p : state_.players) {
                if ((int)p.steamId == net_.MyPlayerId()) { idx++; continue; }
                int bx = SW/2 - 200 + (idx % 3) * 150;
                int by = SH/2 + 34  + (idx / 3) * 60;
                if (ClickedButton(bx, by, 130, 48)) {
                    hasAbilityRequest_ = false;
                    NetMessage m; m.type = MsgType::C_AbilityTarget; m.ival[0] = (int)p.steamId;
                    net_.Send(m);
                }
                idx++;
            }
        }
        // Performer — Draw: SW/2-345+(i%6)*115, SH/2+26+(i/6)*60, 105x48
        if (pendingAbility_ == AbilityReqType::PerformerCard) {
            static const CardType cards[] = {
                CardType::BigWolf, CardType::Pacifist, CardType::Citizen,
                CardType::Helper, CardType::Psychologist, CardType::Prophet,
                CardType::Copycat, CardType::Gambler, CardType::Tyrant,
                CardType::TaxCollector, CardType::Devil, CardType::Performer
            };
            for (int i = 0; i < 12; ++i) {
                int bx = SW/2 - 345 + (i % 6) * 115;
                int by = SH/2 + 26  + (i / 6) * 60;
                if (ClickedButton(bx, by, 105, 48)) {
                    hasAbilityRequest_ = false;
                    NetMessage m; m.type = MsgType::C_PerformerCard; m.ival[0] = (int)cards[i];
                    net_.Send(m);
                }
            }
        }
    }

    // 결과 화면: 호스트가 다음 라운드 버튼
    if (phase_ == GamePhase::Result && resultsReady_ && ctrl_) {
        if (ClickedButton(SW/2 - 110, SH - 64, 220, 46)) {
            NetMessage m; m.type = MsgType::C_NextRoundReady;
            net_.SendToPlayer(0, m);
        }
    }
    if (phase_ == GamePhase::GameOver && resultsReady_) {
        if (ClickedButton(SW/2 - 120, SH - 66, 240, 46))
            TransitionTo(ScreenId::Lobby);
    }
}

void GameScreen::Draw() {
    ClearBackground(BG);
    switch (phase_) {
        case GamePhase::CardDeal:     DrawCardReveal();   break;
        case GamePhase::Discussion:   DrawDiscussion();   break;
        case GamePhase::AbilityPhase: DrawAbilityPhase(); break;
        case GamePhase::Decision:     DrawDecision();     break;
        case GamePhase::Result:       DrawResult();       break;
        case GamePhase::GameOver:     DrawGameOver();     break;
        default: break;
    }
}

// ─────────────────────────────────────────────
//  카드 확인 화면
// ─────────────────────────────────────────────
void GameScreen::DrawCardReveal() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[128];

    // 라운드 헤더
    snprintf(buf, sizeof(buf), "라운드 %d / %d", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 22)/2, 18, 22, ACCENT);
    if (roundNum_ == TOTAL_ROUNDS) {
        const char* last = "★ 마지막 라운드 — 이번 라운드 점수 2배!";
        KDrawText(last, SW/2 - KMeasureText(last, 15)/2, 46, 15, WARN);
    }

    const char* sub = "이번 라운드 당신의 카드입니다";
    KDrawText(sub, SW/2 - KMeasureText(sub, 16)/2, 76, 16, LIGHTGRAY);

    // 카드 박스
    int bx = SW/2 - 200, by = 105, bw = 400, bh = 210;
    DrawRectangle(bx, by, bw, bh, PANEL2);
    DrawRectangleLines(bx, by, bw, bh, ACCENT);

    // 카드 이름
    const char* cn = CardName(myCard_);
    KDrawText(cn, SW/2 - KMeasureText(cn, 36)/2, by + 20, 36, ACCENT);

    // 능력 설명
    const char* cd = CardDesc(myCard_);
    KDrawText(cd, SW/2 - KMeasureText(cd, 14)/2, by + 70, 14, LIGHTGRAY);

    // 구분선
    DrawLine(bx + 20, by + 100, bx + bw - 20, by + 100, DIMMED);

    // 점수 규칙 2줄
    char l1[128], l2[128];
    CardScoreLines(myCard_, l1, l2, sizeof(l1));
    KDrawText(l1, SW/2 - KMeasureText(l1, 13)/2, by + 112, 13, {180, 200, 180, 255});
    KDrawText(l2, SW/2 - KMeasureText(l2, 13)/2, by + 134, 13, {180, 200, 180, 255});

    // 세무관 특별 안내
    if (myCard_ == CardType::TaxCollector) {
        const char* tax = "※ 본인의 협력/독식 선택은 점수에 영향 없음";
        KDrawText(tax, SW/2 - KMeasureText(tax, 13)/2, by + 158, 13, ACCENT);
    }
    // 악마 특별 안내
    if (myCard_ == CardType::Devil) {
        const char* dev = "※ 배신자가 2명 이상이고 전원은 아닐 때 → 0점";
        KDrawText(dev, SW/2 - KMeasureText(dev, 13)/2, by + 158, 13, WARN);
    }

    // 예언자: 즉시 선택 UI
    if (hasAbilityRequest_ && pendingAbility_ == AbilityReqType::ProphetChoice) {
        DrawRectangle(bx, by + bh + 12, bw, 30, {60, 40, 20, 200});
        const char* warn = "⚠  선택 즉시 확정됩니다. 회의 후에도 변경할 수 없습니다!";
        KDrawText(warn, SW/2 - KMeasureText(warn, 13)/2, by + bh + 18, 13, WARN);

        DrawButton("협력 선택", SW/2 - 260, by + bh + 52, 220, 64, BTN_G);
        DrawButton("독식 선택", SW/2 + 40,  by + bh + 52, 220, 64, BTN_R);
        if (ClickedButton(SW/2 - 260, by + bh + 52, 220, 64)) {
            prophetLocked_ = true; hasAbilityRequest_ = false; cardSeen_ = true;
            myChoice_ = PlayerChoice::Cooperate;
            NetMessage m; m.type = MsgType::C_ProphetChoice; m.ival[0] = (int)PlayerChoice::Cooperate;
            net_.Send(m);
        }
        if (ClickedButton(SW/2 + 40, by + bh + 52, 220, 64)) {
            prophetLocked_ = true; hasAbilityRequest_ = false; cardSeen_ = true;
            myChoice_ = PlayerChoice::Betray;
            NetMessage m; m.type = MsgType::C_ProphetChoice; m.ival[0] = (int)PlayerChoice::Betray;
            net_.Send(m);
        }
        return;
    }

    if (!cardSeen_) {
        DrawButton("확인했습니다", SW/2 - 130, by + bh + 24, 260, 52, BTN_B);
        if (ClickedButton(SW/2 - 130, by + bh + 24, 260, 52)) {
            cardSeen_ = true;
            NetMessage m; m.type = MsgType::C_Ready;
            net_.Send(m);
        }
    } else {
        const char* wait = "다른 플레이어를 기다리는 중...";
        KDrawText(wait, SW/2 - KMeasureText(wait, 16)/2, by + bh + 36, 16, GRAY);
    }
}

// ─────────────────────────────────────────────
//  회의 시간
// ─────────────────────────────────────────────
void GameScreen::DrawDiscussion() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[128];

    snprintf(buf, sizeof(buf), "라운드 %d / %d  —  회의 시간", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 20)/2, 18, 20, ACCENT);

    // 타이머
    int secs = (int)timer_;
    snprintf(buf, sizeof(buf), "%d:%02d", secs/60, secs%60);
    Color tc = timer_ < 30.f ? BTN_R : WHITE;
    KDrawText(buf, SW/2 - KMeasureText(buf, 72)/2, SH/2 - 80, 72, tc);
    if (timer_ < 30.f) {
        const char* hurry = "곧 투표 단계로 넘어갑니다!";
        KDrawText(hurry, SW/2 - KMeasureText(hurry, 15)/2, SH/2 + 2, 15, BTN_R);
    } else {
        const char* hint = "자유롭게 대화하세요. 협력할지, 배신할지 결정하세요.";
        KDrawText(hint, SW/2 - KMeasureText(hint, 15)/2, SH/2 + 2, 15, GRAY);
    }

    // 건너뛰기 버튼
    if (!skipVoted_) {
        DrawButton("건너뛰기 >>", SW/2 - 90, SH/2 + 30, 180, 42, DIMMED);
        if (ClickedButton(SW/2 - 90, SH/2 + 30, 180, 42)) {
            skipVoted_ = true;
            NetMessage m; m.type = MsgType::C_SkipTimer;
            net_.Send(m);
        }
        const char* skipHint = "(전원 동의 시 즉시 다음 단계)";
        KDrawText(skipHint, SW/2 - KMeasureText(skipHint, 13)/2, SH/2 + 76, 13, DIMMED);
    } else {
        const char* voted = "건너뛰기 요청 완료 — 전원 동의 대기 중...";
        KDrawText(voted, SW/2 - KMeasureText(voted, 14)/2, SH/2 + 42, 14, DIMMED);
    }

    DrawMyCardPanel();
    DrawScoreboard();
}

// ─────────────────────────────────────────────
//  능력 사용 단계
// ─────────────────────────────────────────────
void GameScreen::DrawAbilityPhase() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[128];

    snprintf(buf, sizeof(buf), "라운드 %d / %d  —  능력 사용 단계", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 20)/2, 18, 20, ACCENT);

    const char* phaseHint = "능력 카드 소지자가 순서대로 능력을 사용합니다.";
    KDrawText(phaseHint, SW/2 - KMeasureText(phaseHint, 14)/2, 46, 14, GRAY);

    // 심리학자에게 감시당한 경우 알림 배너 (능력 단계 내내 표시)
    if (beingWatched_) {
        DrawRectangle(0, 70, SW, 28, {40, 20, 60, 200});
        const char* wLabel = "누군가 당신의 카드를 확인했습니다!";
        KDrawText(wLabel, SW/2 - KMeasureText(wLabel, 14)/2, 77, 14, {200, 150, 255, 255});
    }

    if (!hasAbilityRequest_) {
        const char* waitLabel = "다른 플레이어의 능력 사용을 기다리는 중...";
        KDrawText(waitLabel, SW/2 - KMeasureText(waitLabel, 18)/2, SH/2 - 20, 18, GRAY);
        DrawMyCardPanel();
        DrawScoreboard();
        return;
    }

    // 심리학자 결과 팝업
    if (showPeek_) {
        int px = SW/2 - 240, py = SH/2 - 80, pw = 480, ph = 130;
        DrawRectangle(px, py, pw, ph, PANEL2);
        DrawRectangleLines(px, py, pw, ph, ACCENT);
        const char* peekTitle = "카드 확인 결과";
        KDrawText(peekTitle, SW/2 - KMeasureText(peekTitle, 16)/2, py + 12, 16, ACCENT);
        snprintf(buf, sizeof(buf), "%s 의 카드는...", peekName_.c_str());
        KDrawText(buf, SW/2 - KMeasureText(buf, 16)/2, py + 38, 16, LIGHTGRAY);
        KDrawText(CardName(peekCard_), SW/2 - KMeasureText(CardName(peekCard_), 28)/2, py + 62, 28, ACCENT);
        DrawButton("확인", SW/2 - 60, py + ph - 46, 120, 36, BTN_B);
        if (ClickedButton(SW/2 - 60, py + ph - 46, 120, 36)) showPeek_ = false;
        DrawMyCardPanel();
        DrawScoreboard();
        return;
    }

    // 능력 제목 및 설명
    const char* abilityTitle = "";
    const char* abilityHint  = "";
    switch (pendingAbility_) {
        case AbilityReqType::ProphetChoice:
            abilityTitle = "예언자 — 선택을 지금 확정하세요";
            abilityHint  = "선택한 내용은 결정 단계에서도 변경할 수 없습니다.";
            break;
        case AbilityReqType::PsychologistPeek:
            abilityTitle = "심리학자 — 카드를 확인할 플레이어를 선택하세요";
            abilityHint  = "선택한 플레이어의 카드를 본인만 비밀리에 확인합니다.";
            break;
        case AbilityReqType::CopycatTarget:
            abilityTitle = "따라쟁이 — 따라갈 플레이어를 선택하세요";
            abilityHint  = "결정 단계에서 선택한 플레이어의 선택을 자동으로 복사합니다.";
            break;
        case AbilityReqType::TyrantBlock:
            abilityTitle = "폭군 — 독식을 막을 플레이어를 선택하세요";
            abilityHint  = "선택한 플레이어는 결정 단계에서 독식 버튼이 비활성화됩니다.";
            break;
        case AbilityReqType::PerformerCard:
            abilityTitle = "수행자 — 다음 라운드에 사용할 카드를 선택하세요";
            abilityHint  = "선택한 카드가 다음 라운드에 배정됩니다. (5라운드 제외)";
            break;
        case AbilityReqType::GamblerGuess:
            abilityTitle = "도박꾼 — 이번 라운드 배신자 수를 예측하세요";
            abilityHint  = "정확히 맞추면 +5점, 틀리면 -2점 (본인 포함 전체 인원 중)";
            break;
    }
    KDrawText(abilityTitle, SW/2 - KMeasureText(abilityTitle, 20)/2, SH/2 - 80, 20, ACCENT);
    KDrawText(abilityHint,  SW/2 - KMeasureText(abilityHint,  14)/2, SH/2 - 52, 14, GRAY);

    // 예언자 버튼
    if (pendingAbility_ == AbilityReqType::ProphetChoice) {
        DrawButton("협력 선택", SW/2 - 260, SH/2 + 20, 220, 70, BTN_G);
        DrawButton("독식 선택", SW/2 + 40,  SH/2 + 20, 220, 70, BTN_R);
    }
    // 도박꾼 숫자 버튼
    if (pendingAbility_ == AbilityReqType::GamblerGuess) {
        int n = (int)state_.players.size();
        const char* numHint = "배신자 수 선택:";
        KDrawText(numHint, SW/2 - KMeasureText(numHint, 15)/2, SH/2 + 14, 15, LIGHTGRAY);
        for (int i = 0; i <= n; ++i) {
            char nb[4]; snprintf(nb, sizeof(nb), "%d", i);
            DrawButton(nb, SW/2 - (n+1)*30 + i*60, SH/2 + 40, 50, 50, BTN_B);
        }
    }
    // 대상 선택 (심리학자 / 따라쟁이 / 폭군)
    if (pendingAbility_ == AbilityReqType::PsychologistPeek ||
        pendingAbility_ == AbilityReqType::CopycatTarget     ||
        pendingAbility_ == AbilityReqType::TyrantBlock) {
        const char* selectHint = "클릭하여 플레이어 선택:";
        KDrawText(selectHint, SW/2 - KMeasureText(selectHint, 14)/2, SH/2 + 8, 14, LIGHTGRAY);
        int idx = 0;
        for (auto& p : state_.players) {
            if ((int)p.steamId == net_.MyPlayerId()) { idx++; continue; }
            int bx = SW/2 - 200 + (idx % 3) * 150;
            int by = SH/2 + 34  + (idx / 3) * 60;
            DrawButton(p.name.c_str(), bx, by, 130, 48, BTN_B);
            idx++;
        }
    }
    // 수행자 카드 그리드
    if (pendingAbility_ == AbilityReqType::PerformerCard) {
        static const CardType cards[] = {
            CardType::BigWolf, CardType::Pacifist, CardType::Citizen,
            CardType::Helper, CardType::Psychologist, CardType::Prophet,
            CardType::Copycat, CardType::Gambler, CardType::Tyrant,
            CardType::TaxCollector, CardType::Devil, CardType::Performer
        };
        for (int i = 0; i < 12; ++i) {
            int bx = SW/2 - 345 + (i % 6) * 115;
            int by = SH/2 + 26  + (i / 6) * 60;
            DrawButton(CardName(cards[i]), bx, by, 105, 48, PANEL2);
        }
    }

    DrawMyCardPanel();
    DrawScoreboard();
}

// ─────────────────────────────────────────────
//  결정 단계
// ─────────────────────────────────────────────
void GameScreen::DrawDecision() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[128];

    snprintf(buf, sizeof(buf), "라운드 %d / %d  —  결정!", roundNum_, TOTAL_ROUNDS);
    KDrawText(buf, SW/2 - KMeasureText(buf, 20)/2, 18, 20, ACCENT);

    // 심리학자 감시 알림
    if (beingWatched_) {
        DrawRectangle(0, 70, SW, 28, {40, 20, 60, 200});
        const char* wLabel = "누군가 당신의 카드를 확인했습니다!";
        KDrawText(wLabel, SW/2 - KMeasureText(wLabel, 14)/2, 77, 14, {200, 150, 255, 255});
    }

    // 침묵 경고
    const char* silentLabel = "[주의] 결정 단계에서는 말하지 마세요!";
    KDrawText(silentLabel, SW/2 - KMeasureText(silentLabel, 15)/2, 46, 15, BTN_R);

    // 타이머 (크게)
    int secs = (int)timer_;
    snprintf(buf, sizeof(buf), "%d", secs);
    Color tc = timer_ < 10.f ? BTN_R : WHITE;
    KDrawText(buf, SW/2 - KMeasureText(buf, 90)/2, SH/2 - 130, 90, tc);
    if (timer_ < 10.f) {
        const char* hurry = "시간 초과 시 협력로 자동 처리됩니다";
        KDrawText(hurry, SW/2 - KMeasureText(hurry, 14)/2, SH/2 - 30, 14, BTN_R);
    }

    // 상태별 메인 UI
    if (isBlocked_) {
        // 폭군 차단 안내 (배너)
        DrawRectangle(SW/2 - 310, SH/2 + 0, 620, 80, {80, 20, 20, 200});
        DrawRectangleLines(SW/2 - 310, SH/2 + 0, 620, 80, BTN_R);
        const char* blockedTitle = "폭군에 의해 독식이 차단되었습니다!";
        const char* blockedSub   = "협력이 자동으로 선택됩니다. 아무것도 하지 않아도 됩니다.";
        KDrawText(blockedTitle, SW/2 - KMeasureText(blockedTitle, 18)/2, SH/2 + 10, 18, BTN_R);
        KDrawText(blockedSub,   SW/2 - KMeasureText(blockedSub,   13)/2, SH/2 + 36, 13, LIGHTGRAY);

    } else if (copiedTargetId_ >= 0) {
        // 따라쟁이 안내 (배너)
        DrawRectangle(SW/2 - 310, SH/2 + 0, 620, 80, {20, 40, 80, 200});
        DrawRectangleLines(SW/2 - 310, SH/2 + 0, 620, 80, BTN_B);
        const char* tname = (copiedTargetId_ < 6) ? playerNames_[copiedTargetId_].c_str() : "?";
        snprintf(buf, sizeof(buf), "%s 의 선택을 자동으로 따라갑니다.", tname);
        const char* copySub = "본인이 별도로 선택할 필요가 없습니다.";
        KDrawText(buf,     SW/2 - KMeasureText(buf,     18)/2, SH/2 + 10, 18, BTN_B);
        KDrawText(copySub, SW/2 - KMeasureText(copySub, 13)/2, SH/2 + 36, 13, LIGHTGRAY);

    } else if (prophetLocked_) {
        // 예언자 — 이미 선택 확정
        const char* pChoice = (myChoice_ == PlayerChoice::Betray) ? "독식" : "협력";
        Color       pColor  = (myChoice_ == PlayerChoice::Betray) ? BTN_R : BTN_G;
        DrawRectangle(SW/2 - 310, SH/2 + 0, 620, 80, {20, 20, 60, 200});
        DrawRectangleLines(SW/2 - 310, SH/2 + 0, 620, 80, pColor);
        snprintf(buf, sizeof(buf), "예언자: 이미 [ %s ] 을 선택했습니다.", pChoice);
        const char* prophSub = "카드를 받을 때 확정된 선택으로, 변경 불가합니다.";
        KDrawText(buf,     SW/2 - KMeasureText(buf,     18)/2, SH/2 + 10, 18, pColor);
        KDrawText(prophSub, SW/2 - KMeasureText(prophSub, 13)/2, SH/2 + 36, 13, LIGHTGRAY);

    } else if (!choiceMade_) {
        // 일반 선택 버튼
        DrawButton("협력", SW/2 - 260, SH/2 + 4, 220, 80, BTN_G);
        DrawButton("독식", SW/2 + 40,  SH/2 + 4, 220, 80, BTN_R);
        const char* coop = "협력: 전원 협력 시 안정적인 점수";
        const char* bet  = "독식: 혼자 성공 시 고득점, 실패 시 0점";
        KDrawText(coop, SW/2 - 260, SH/2 + 90, 12, LIGHTGRAY);
        KDrawText(bet,  SW/2 + 40,  SH/2 + 90, 12, LIGHTGRAY);

    } else {
        // 선택 완료
        const char* chosen = (myChoice_ == PlayerChoice::Betray) ? "독식 선택 완료" : "협력 선택 완료";
        Color cc = (myChoice_ == PlayerChoice::Betray) ? BTN_R : BTN_G;
        DrawRectangle(SW/2 - 180, SH/2 + 14, 360, 56, PANEL2);
        DrawRectangleLines(SW/2 - 180, SH/2 + 14, 360, 56, cc);
        KDrawText(chosen, SW/2 - KMeasureText(chosen, 22)/2, SH/2 + 28, 22, cc);
        const char* waitOther = "다른 플레이어의 결정을 기다리는 중...";
        KDrawText(waitOther, SW/2 - KMeasureText(waitOther, 13)/2, SH/2 + 78, 13, GRAY);
    }

    DrawMyCardPanel();
    DrawScoreboard();
}

// ─────────────────────────────────────────────
//  결과 화면
// ─────────────────────────────────────────────
void GameScreen::DrawResult() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    char buf[128];

    snprintf(buf, sizeof(buf), "라운드 %d 결과", roundNum_);
    KDrawText(buf, SW/2 - KMeasureText(buf, 26)/2, 14, 26, ACCENT);

    if (!resultsReady_) {
        const char* calcLabel = "결과 집계 중...";
        KDrawText(calcLabel, SW/2 - KMeasureText(calcLabel, 20)/2, SH/2, 20, GRAY);
        return;
    }

    // 라운드 결과 요약 (배신자 수 + 결과 유형)
    int betrayCount = 0;
    for (auto& r : results_) if (r.choice == PlayerChoice::Betray) betrayCount++;
    int totalPlayers = (int)results_.size();

    const char* outcomeLabel = "";
    Color outcomeColor = WHITE;
    if (betrayCount == 0) {
        outcomeLabel = "전원 협력!";        outcomeColor = BTN_G;
    } else if (betrayCount == totalPlayers) {
        outcomeLabel = "전원 배신! (공멸)"; outcomeColor = WARN;
    } else if (betrayCount == 1) {
        outcomeLabel = "단독 배신 성공!";   outcomeColor = BTN_R;
    } else {
        outcomeLabel = "배신자 다수 — 공멸!"; outcomeColor = WARN;
    }
    snprintf(buf, sizeof(buf), "%s  (배신자 %d명 / %d명)", outcomeLabel, betrayCount, totalPlayers);
    KDrawText(buf, SW/2 - KMeasureText(buf, 17)/2, 48, 17, outcomeColor);

    if (roundNum_ == TOTAL_ROUNDS) {
        const char* x2 = "★ 마지막 라운드 — 점수 2배 적용됨";
        KDrawText(x2, SW/2 - KMeasureText(x2, 14)/2, 72, 14, ACCENT);
    }

    // 순위 정렬
    std::vector<int> order(results_.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b){
        return results_[a].totalScore > results_[b].totalScore;
    });

    int startY = (roundNum_ == TOTAL_ROUNDS) ? 96 : 80;
    for (int i = 0; i < (int)order.size(); ++i) {
        auto& r = results_[order[i]];
        int ry = startY + i * 64;
        bool isMe = (r.playerId == net_.MyPlayerId());

        Color rowBg = isMe ? Color{50, 50, 80, 220} : PANEL;
        DrawRectangle(SW/2 - 340, ry, 680, 56, rowBg);
        if (isMe) DrawRectangleLines(SW/2 - 340, ry, 680, 56, ACCENT);

        // 순위
        snprintf(buf, sizeof(buf), "%d.", i+1);
        Color rankCol = (i == 0) ? ACCENT : LIGHTGRAY;
        KDrawText(buf, SW/2 - 328, ry + 18, 16, rankCol);

        // 이름
        KDrawText(r.name.c_str(), SW/2 - 295, ry + 18, 17, isMe ? ACCENT : WHITE);

        // 카드
        DrawRectangle(SW/2 - 130, ry + 10, 90, 36, PANEL2);
        KDrawText(CardName(r.card), SW/2 - 128, ry + 20, 14, {200, 200, 120, 255});

        // 선택
        const char* ch = (r.choice == PlayerChoice::Betray) ? "독 식" : "협 력";
        Color cc = (r.choice == PlayerChoice::Betray) ? BTN_R : BTN_G;
        DrawRectangle(SW/2 - 32, ry + 10, 68, 36, PANEL2);
        KDrawText(ch, SW/2 - 30, ry + 20, 14, cc);

        // 이번 라운드 점수
        snprintf(buf, sizeof(buf), "%+d", r.roundScore);
        Color sc = r.roundScore > 0 ? BTN_G : (r.roundScore < 0 ? BTN_R : GRAY);
        KDrawText(buf, SW/2 + 50, ry + 16, 20, sc);

        // 누적 점수
        snprintf(buf, sizeof(buf), "누적 %d점", r.totalScore);
        KDrawText(buf, SW/2 + 110, ry + 18, 15, WHITE);

        // 도박꾼 예측 결과 표시
        if (r.card == CardType::Gambler && r.gamblerGuess >= 0) {
            bool correct = (r.gamblerGuess == betrayCount);
            snprintf(buf, sizeof(buf), "예측:%d명 %s", r.gamblerGuess, correct ? "(성공!)" : "(실패)");
            Color gc = correct ? BTN_G : BTN_R;
            KDrawText(buf, SW/2 + 260, ry + 18, 13, gc);
        }
    }

    // 버튼 — 마지막 라운드면 "최종 결과 보기"
    if (ctrl_) {
        const char* btnLabel = (roundNum_ == TOTAL_ROUNDS) ? "최종 결과 보기" : "다음 라운드";
        DrawButton(btnLabel, SW/2 - 110, SH - 64, 220, 46, BTN_B);
    } else {
        const char* waitLabel = (roundNum_ == TOTAL_ROUNDS)
            ? "호스트의 최종 결과 진행을 기다리는 중..."
            : "호스트의 다음 라운드 진행을 기다리는 중...";
        KDrawText(waitLabel, SW/2 - KMeasureText(waitLabel, 14)/2, SH - 52, 14, GRAY);
    }
}

// ─────────────────────────────────────────────
//  게임 오버
// ─────────────────────────────────────────────
void GameScreen::DrawGameOver() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    const char* gameOverLabel = "게임 종료!";
    KDrawText(gameOverLabel, SW/2 - KMeasureText(gameOverLabel, 44)/2, 30, 44, ACCENT);

    if (!resultsReady_) return;

    std::vector<int> order(results_.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b){
        return results_[a].totalScore > results_[b].totalScore;
    });

    const char* sub = "최종 순위";
    KDrawText(sub, SW/2 - KMeasureText(sub, 16)/2, 84, 16, LIGHTGRAY);

    char buf[128];
    for (int i = 0; i < (int)order.size(); ++i) {
        auto& r = results_[order[i]];
        int ry = 114 + i * 66;
        bool isWinner = (i == 0);
        bool isMe     = (r.playerId == net_.MyPlayerId());

        Color rowBg = isWinner ? Color{60, 50, 10, 220} : (isMe ? Color{40, 40, 70, 220} : PANEL);
        DrawRectangle(SW/2 - 300, ry, 600, 54, rowBg);
        if (isWinner || isMe)
            DrawRectangleLines(SW/2 - 300, ry, 600, 54, isWinner ? ACCENT : BTN_B);

        snprintf(buf, sizeof(buf), "%d위", i+1);
        KDrawText(buf, SW/2 - 285, ry + 16, 18, isWinner ? ACCENT : LIGHTGRAY);

        KDrawText(r.name.c_str(), SW/2 - 230, ry + 16, 20, isWinner ? ACCENT : WHITE);

        snprintf(buf, sizeof(buf), "%d점", r.totalScore);
        KDrawText(buf, SW/2 + 180, ry + 16, 20, isWinner ? ACCENT : LIGHTGRAY);

        if (isMe) {
            KDrawText("← 나", SW/2 + 240, ry + 18, 14, BTN_B);
        }
        if (isWinner && !isMe) {
            KDrawText("우승!", SW/2 + 240, ry + 18, 14, ACCENT);
        }
        if (isWinner && isMe) {
            KDrawText("우승! ← 나", SW/2 + 240, ry + 18, 14, ACCENT);
        }
    }

    DrawButton("로비로 돌아가기", SW/2 - 120, SH - 66, 240, 46, BTN_B);
}
