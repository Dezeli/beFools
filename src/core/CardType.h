#pragma once

enum class CardType {
    BigWolf,        // 대늑대
    Pacifist,       // 평화주의자
    Citizen,        // 시민
    Helper,         // 조력자
    Psychologist,   // 심리학자
    Prophet,        // 예언자
    Copycat,        // 따라쟁이
    Gambler,        // 도박꾼
    Tyrant,         // 폭군
    TaxCollector,   // 세무관
    Devil,          // 악마
    Performer,      // 수행자
};

enum class RoundOutcome {
    SoloBetrayal,       // 독식 성공 (단 1명만 독식)
    AllCooperate,       // 전원 협력
    OtherBetrayal,      // 타인 독식 성공 (내가 협력, 1명만 배신)
    MultiBetrayal,      // 다수 배신 (2명 이상 독식, 공멸)
    AllBetrayal,        // 전원 배신 (악마 전용 특수)
};

enum class PlayerChoice {
    None,
    Cooperate,   // 협력
    Betray,      // 독식
};

enum class GamePhase {
    Lobby,
    CardDeal,
    Discussion,     // 회의 (3분)
    AbilityPhase,   // 능력 사용 (투표 직전)
    Decision,       // 결정 (30초, 음성 채팅 불가)
    Result,         // 결과 공개
    GameOver,
};
