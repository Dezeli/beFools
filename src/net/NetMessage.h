#pragma once
#include <cstdint>

enum class MsgType : uint8_t {
    // Host → All clients
    S_SetPlayerId,    // ival[0]: assigned playerId (0=host)
    S_PlayerJoined,   // ival[0]: playerId, str: name
    S_PlayerLeft,     // ival[0]: playerId
    S_PhaseChange,    // ival[0]: GamePhase, ival[1]: timerSecs
    S_RoundStart,     // ival[0]: roundNumber
    S_PlayerResult,   // per-player result: ival[0]=playerId, ival[1]=cardType, ival[2]=choice, ival[3]=roundScore, str=name+totalScore
    S_RoundResultDone,// all S_PlayerResult sent, round over
    S_GameOver,       // game finished

    // Host → Specific client (private)
    S_YourCard,       // ival[0]: CardType
    S_AbilityRequest, // ival[0]: AbilityRequestType (see below)
    S_AbilityResult,  // ival[0]: targetPlayerId, ival[1]: CardType (psychologist peek)
    S_Blocked,        // you are blocked by tyrant this round
    S_CopiedTarget,   // ival[0]: targetPlayerId (copycat must follow this player)
    S_BeingWatched,   // 심리학자가 당신의 카드를 확인함 (대상에게 알림)

    // Client → Host
    C_SetName,        // str: player name
    C_Ready,
    C_ProphetChoice,  // ival[0]: PlayerChoice (0=Cooperate, 1=Betray)
    C_AbilityTarget,  // ival[0]: targetPlayerId
    C_GamblerGuess,   // ival[0]: guess count
    C_PerformerCard,  // ival[0]: CardType chosen for next round
    C_Choice,         // ival[0]: PlayerChoice (0=Cooperate, 1=Betray)
    C_NextRoundReady, // host-only: advance to next round
    C_SkipTimer,      // 시간 건너뛰기 투표
};

// Sub-types for S_AbilityRequest
enum class AbilityReqType : int {
    ProphetChoice  = 0,
    PsychologistPeek = 1,
    CopycatTarget  = 2,
    TyrantBlock    = 3,
    PerformerCard  = 4,
    GamblerGuess   = 5,
};

struct NetMessage {
    MsgType type     = MsgType::C_Ready;
    uint8_t _pad[3]  = {};
    int32_t ival[4]  = {};
    char    str[128] = {};
};
