#include "GameController.h"
#include "core/RoundManager.h"
#include "net/NetMessage.h"
#include <cstring>
#include <cstdio>

GameController::GameController(GameState& state, INetwork& net)
    : state_(state), net_(net) {}

void GameController::SendPhase(GamePhase phase, int timerSecs) {
    state_.phase = phase;
    NetMessage m;
    m.type    = MsgType::S_PhaseChange;
    m.ival[0] = (int)phase;
    m.ival[1] = timerSecs;
    net_.BroadcastToAll(m);
}

void GameController::SendToPlayer(int pid, MsgType type, int v0, int v1, const char* s) {
    NetMessage m;
    m.type    = type;
    m.ival[0] = v0;
    m.ival[1] = v1;
    if (s) std::strncpy(m.str, s, sizeof(m.str));
    net_.SendToPlayer(pid, m);
}

void GameController::Update(float dt) {
    if (!running_) return;
    if (waitingForAbility_) return;

    timer_ -= dt;

    if (state_.phase == GamePhase::Discussion && timer_ <= 0.f)
        BeginAbilityPhase();
    else if (state_.phase == GamePhase::Decision && timer_ <= 0.f)
        EndRound();
}

void GameController::OnMessage(int fromId, const NetMessage& msg) {
    switch (msg.type) {

    case MsgType::C_Ready:
        readyCount_++;
        if (readyCount_ >= state_.PlayerCount())
            BeginDiscussion();
        break;

    case MsgType::C_ProphetChoice:
        for (auto& p : state_.players)
            if (p.steamId == (uint64_t)fromId) {
                p.choice        = (PlayerChoice)msg.ival[0];
                p.prophetLocked = true;
            }
        // 예언자도 카드 확인 완료로 간주
        readyCount_++;
        if (readyCount_ >= state_.PlayerCount())
            BeginDiscussion();
        break;

    case MsgType::C_AbilityTarget: {
        int targetPid = msg.ival[0];
        // Find who sent this
        for (auto& p : state_.players) {
            if (p.steamId != (uint64_t)fromId) continue;
            if (p.card == CardType::Psychologist) {
                // Reveal target's card to sender only; notify target they were watched
                for (auto& tp : state_.players)
                    if (tp.steamId == (uint64_t)targetPid) {
                        state_.psychologistRevealTarget = targetPid;
                        SendToPlayer(fromId, MsgType::S_AbilityResult, targetPid, (int)tp.card);
                        SendToPlayer(targetPid, MsgType::S_BeingWatched);
                    }
            } else if (p.card == CardType::Tyrant) {
                for (auto& tp : state_.players)
                    if (tp.steamId == (uint64_t)targetPid) {
                        tp.isBlocked = true;
                        state_.tyrantBlockTarget = targetPid;
                        SendToPlayer(targetPid, MsgType::S_Blocked);
                    }
            } else if (p.card == CardType::Copycat) {
                p.copiedTargetIndex = targetPid;
                p.hasCopiedTarget   = true;
                SendToPlayer(fromId, MsgType::S_CopiedTarget, targetPid);
            }
        }
        AdvanceAbilityQueue();
        break;
    }

    case MsgType::C_GamblerGuess:
        state_.gamblersGuess = msg.ival[0];
        AdvanceAbilityQueue();
        break;

    case MsgType::C_PerformerCard:
        for (auto& p : state_.players)
            if (p.steamId == (uint64_t)fromId) {
                p.nextCard    = (CardType)msg.ival[0];
                p.hasNextCard = true;
            }
        AdvanceAbilityQueue();
        break;

    case MsgType::C_Choice:
        for (auto& p : state_.players)
            if (p.steamId == (uint64_t)fromId && !p.prophetLocked)
                p.choice = (PlayerChoice)msg.ival[0];
        choicesIn_++;
        if (choicesIn_ >= (int)state_.players.size())
            EndRound();
        break;

    case MsgType::C_SkipTimer:
        skipVotes_++;
        if (skipVotes_ >= state_.PlayerCount())
            timer_ = 0.f;
        break;

    case MsgType::C_NextRoundReady:
        if (state_.currentRound <= TOTAL_ROUNDS)
            StartRound();
        else
            EndGame();
        break;

    default: break;
    }
}

void GameController::StartRound() {
    running_           = true;
    choicesIn_         = 0;
    readyCount_        = 0;
    abilityIdx_        = 0;
    abilityQueue_.clear();
    waitingForAbility_ = false;

    BuildAndDealDeck(state_);

    // 라운드 시작 알림 (CardDeal 페이즈)
    NetMessage rm;
    rm.type    = MsgType::S_RoundStart;
    rm.ival[0] = state_.currentRound;
    net_.BroadcastToAll(rm);

    SendCards();
}

void GameController::SendCards() {
    // 각 플레이어에게 카드 전송
    for (auto& p : state_.players)
        SendToPlayer((int)p.steamId, MsgType::S_YourCard, (int)p.card);

    // 예언자에게는 카드와 함께 즉시 선택 요청
    for (auto& p : state_.players)
        if (p.card == CardType::Prophet)
            SendToPlayer((int)p.steamId, MsgType::S_AbilityRequest, (int)AbilityReqType::ProphetChoice);

    // 전원이 C_Ready 또는 C_ProphetChoice를 보내면 BeginDiscussion() 호출
    // (readyCount_ 카운팅으로 처리)
}

void GameController::BeginDiscussion() {
    skipVotes_ = 0;
    timer_ = DISCUSSION_SECONDS;
    SendPhase(GamePhase::Discussion, DISCUSSION_SECONDS);
}

void GameController::BeginAbilityPhase() {
    SendPhase(GamePhase::AbilityPhase, 0);
    abilityQueue_.clear();
    abilityIdx_ = 0;

    // Queue: Psychologist, Copycat, Tyrant, Performer, Gambler
    static const CardType order[] = {
        CardType::Psychologist, CardType::Copycat,
        CardType::Tyrant, CardType::Performer, CardType::Gambler
    };
    for (auto ct : order)
        for (auto& p : state_.players)
            if (p.card == ct)
                abilityQueue_.push_back((int)p.steamId);

    if (abilityQueue_.empty()) {
        BeginDecision();
        return;
    }
    waitingForAbility_ = true;
    RequestNextAbility();
}

void GameController::RequestNextAbility() {
    if (abilityIdx_ >= (int)abilityQueue_.size()) {
        waitingForAbility_ = false;
        BeginDecision();
        return;
    }
    int pid = abilityQueue_[abilityIdx_];
    for (auto& p : state_.players) {
        if ((int)p.steamId != pid) continue;
        AbilityReqType req;
        switch (p.card) {
            case CardType::Psychologist: req = AbilityReqType::PsychologistPeek; break;
            case CardType::Copycat:      req = AbilityReqType::CopycatTarget;    break;
            case CardType::Tyrant:       req = AbilityReqType::TyrantBlock;      break;
            case CardType::Performer:    req = AbilityReqType::PerformerCard;    break;
            case CardType::Gambler:      req = AbilityReqType::GamblerGuess;     break;
            default: AdvanceAbilityQueue(); return;
        }
        SendToPlayer(pid, MsgType::S_AbilityRequest, (int)req);
        break;
    }
}

void GameController::AdvanceAbilityQueue() {
    abilityIdx_++;
    if (abilityIdx_ >= (int)abilityQueue_.size()) {
        waitingForAbility_ = false;
        if (state_.phase == GamePhase::AbilityPhase)
            BeginDecision();
        else
            BeginDiscussion(); // after prophet during card deal
    } else {
        RequestNextAbility();
    }
}

void GameController::BeginDecision() {
    choicesIn_ = 0;
    // Copycat choices will be resolved by host at end
    timer_ = DECISION_SECONDS;
    SendPhase(GamePhase::Decision, DECISION_SECONDS);
}

void GameController::EndRound() {
    // Apply copycat choices
    for (auto& p : state_.players) {
        if (p.card != CardType::Copycat || !p.hasCopiedTarget) continue;
        int targetPid = p.copiedTargetIndex;
        for (auto& tp : state_.players)
            if ((int)tp.steamId == targetPid)
                p.choice = tp.choice;
    }

    CalculateRoundResult(state_);

    // Send results to all
    // str 형식: "totalScore|name|gamblersGuess" (gamblersGuess는 이 라운드 도박꾼 예측값, 없으면 -1)
    SendPhase(GamePhase::Result, 0);
    for (auto& p : state_.players) {
        NetMessage rm;
        rm.type    = MsgType::S_PlayerResult;
        rm.ival[0] = (int)p.steamId;
        rm.ival[1] = (int)p.card;
        rm.ival[2] = (int)p.choice;
        rm.ival[3] = p.roundScore;
        snprintf(rm.str, sizeof(rm.str), "%d|%s|%d",
                 p.totalScore, p.name.c_str(), state_.gamblersGuess);
        net_.BroadcastToAll(rm);
    }
    NetMessage done;
    done.type = MsgType::S_RoundResultDone;
    net_.BroadcastToAll(done);

    // 마지막 라운드여도 Result 화면을 먼저 보여준 뒤 호스트가 버튼으로 EndGame 호출
    PrepareNextRound(state_);
}

void GameController::EndGame() {
    NetMessage m;
    m.type = MsgType::S_GameOver;
    net_.BroadcastToAll(m);
    running_ = false;
}
