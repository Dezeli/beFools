#include "ScoreCalculator.h"

int GetBaseScore(CardType card, RoundOutcome outcome) {
    switch (card) {
        case CardType::BigWolf:
            switch (outcome) {
                case RoundOutcome::SoloBetrayal:  return 10;
                case RoundOutcome::AllCooperate:  return 2;
                case RoundOutcome::OtherBetrayal: return -3;
                case RoundOutcome::MultiBetrayal: return 2;
                default: return 0;
            }
        case CardType::Pacifist:
            switch (outcome) {
                case RoundOutcome::SoloBetrayal:  return 2;
                case RoundOutcome::AllCooperate:  return 10;
                case RoundOutcome::OtherBetrayal: return -3;
                case RoundOutcome::MultiBetrayal: return 2;
                default: return 0;
            }
        case CardType::Citizen:
            switch (outcome) {
                case RoundOutcome::SoloBetrayal:  return 6;
                case RoundOutcome::AllCooperate:  return 4;
                case RoundOutcome::OtherBetrayal: return 0;
                case RoundOutcome::MultiBetrayal: return 2;
                default: return 0;
            }
        case CardType::Helper:
            switch (outcome) {
                case RoundOutcome::SoloBetrayal:  return 2;
                case RoundOutcome::AllCooperate:  return 0;
                case RoundOutcome::OtherBetrayal: return 7;
                case RoundOutcome::MultiBetrayal: return 2;
                default: return 0;
            }
        case CardType::Psychologist:
            switch (outcome) {
                case RoundOutcome::SoloBetrayal:  return 5;
                case RoundOutcome::AllCooperate:  return 4;
                case RoundOutcome::OtherBetrayal: return -1;
                case RoundOutcome::MultiBetrayal: return 2;
                default: return 0;
            }
        case CardType::Prophet:
            switch (outcome) {
                case RoundOutcome::SoloBetrayal:  return 10;
                case RoundOutcome::AllCooperate:  return 5;
                case RoundOutcome::OtherBetrayal: return 0;
                case RoundOutcome::MultiBetrayal: return 2;
                default: return 0;
            }
        case CardType::Tyrant:
            switch (outcome) {
                case RoundOutcome::SoloBetrayal:  return 6;
                case RoundOutcome::AllCooperate:  return 0;
                case RoundOutcome::OtherBetrayal: return -2;
                case RoundOutcome::MultiBetrayal: return 2;
                default: return 0;
            }
        case CardType::Performer:
            switch (outcome) {
                case RoundOutcome::SoloBetrayal:  return 4;
                case RoundOutcome::AllCooperate:  return 2;
                case RoundOutcome::OtherBetrayal: return 0;
                case RoundOutcome::MultiBetrayal: return 1;
                default: return 0;
            }
        // 따라쟁이, 도박꾼, 세무관, 악마는 별도 처리
        default:
            return 0;
    }
}

int GetCopycatFailScore() {
    return 2;
}
