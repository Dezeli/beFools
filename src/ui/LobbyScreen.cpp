#include "LobbyScreen.h"
#include "../core/CardType.h"
#include "raylib.h"
#include "KFont.h"
#include <cstring>
#include <cstdio>

static const Color BG     = {20,  20,  35,  255};
static const Color PANEL  = {35,  40,  60,  255};
static const Color ACCENT = {220, 170, 30,  255};
static const Color BTN_G  = {50,  180, 80,  255};
static const Color BTN_R  = {200, 60,  60,  255};
static const Color BTN_B  = {60,  120, 220, 255};

LobbyScreen::LobbyScreen(INetwork& net, GameState& state) : net_(net), gameState_(state) {
    playerNames_[0] = "Host";
}

void LobbyScreen::DrawButton(const char* label, int x, int y, int w, int h, Color col) {
    DrawRectangle(x, y, w, h, col);
    int tw = KMeasureText(label, 20);
    KDrawText(label, x + w/2 - tw/2, y + h/2 - 10, 20, WHITE);
}

bool LobbyScreen::ClickedButton(int x, int y, int w, int h) {
    return IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
           CheckCollisionPointRec(GetMousePosition(), {(float)x,(float)y,(float)w,(float)h});
}

void LobbyScreen::HandleInput(char* buf, int bufSize, bool& focused) {
    if (focused) {
        int key = GetCharPressed();
        while (key > 0) {
            int len = (int)strlen(buf);
            if (key >= 32 && len < bufSize - 1) {
                buf[len]   = (char)key;
                buf[len+1] = '\0';
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE)) {
            int len = (int)strlen(buf);
            if (len > 0) buf[len-1] = '\0';
        }
    }
}

void LobbyScreen::ProcessMessages() {
    int fromId; NetMessage msg;
    while (net_.PollMessage(fromId, msg)) {
        switch (msg.type) {
        case MsgType::S_SetPlayerId:
            net_.SetMyPlayerId(msg.ival[0]);
            // Send our name to host
            {
                NetMessage nm;
                nm.type = MsgType::C_SetName;
                std::strncpy(nm.str, nameBuf_, sizeof(nm.str));
                net_.Send(nm);
            }
            break;
        case MsgType::S_PlayerJoined:
            if (msg.ival[0] < 6) {
                playerNames_[msg.ival[0]] = msg.str;
                playerCount_ = std::max(playerCount_, msg.ival[0] + 1);
            }
            break;
        case MsgType::S_PlayerLeft:
            if (msg.ival[0] < 6) playerNames_[msg.ival[0]] = "";
            break;
        case MsgType::S_PhaseChange:
            PopulatePlayers();
            TransitionTo(ScreenId::Game);
            break;
        case MsgType::C_SetName:
            if (net_.IsHost() && fromId < 6) {
                // 신규 접속자에게 기존 플레이어 목록 전송 (호스트 포함)
                for (int j = 0; j < playerCount_; ++j) {
                    if (playerNames_[j].empty()) continue;
                    NetMessage sync;
                    sync.type    = MsgType::S_PlayerJoined;
                    sync.ival[0] = j;
                    std::strncpy(sync.str, playerNames_[j].c_str(), sizeof(sync.str));
                    net_.SendToPlayer(fromId, sync);
                }
                // 새 플레이어 등록 후 전체 브로드캐스트
                playerNames_[fromId] = msg.str;
                playerCount_ = std::max(playerCount_, fromId + 1);
                NetMessage bcast;
                bcast.type    = MsgType::S_PlayerJoined;
                bcast.ival[0] = fromId;
                std::strncpy(bcast.str, msg.str, sizeof(bcast.str));
                net_.BroadcastToAll(bcast);
            }
            break;
        default: break;
        }
    }
}

void LobbyScreen::Update(float dt) {
    net_.Update();
    ProcessMessages();

    const int SW = GetScreenWidth(), SH = GetScreenHeight();

    if (state_ == LobbyState::Main) {
        if (ClickedButton(SW/2 - 220, 340, 200, 60)) {
            net_.StartHost(7777);
            playerNames_[0] = nameBuf_;
            playerCount_ = 1;
            state_ = LobbyState::Hosting;
        }
        if (ClickedButton(SW/2 + 20, 340, 200, 60)) {
            state_ = LobbyState::Joining;
        }
    } else if (state_ == LobbyState::Joining) {
        HandleInput(ipBuf_, sizeof(ipBuf_), ipFocused_);
        HandleInput(nameBuf_, sizeof(nameBuf_), nameFocused_);
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            ipFocused_   = CheckCollisionPointRec(GetMousePosition(), {(float)SW/2-150, 340, 300, 40});
            nameFocused_ = CheckCollisionPointRec(GetMousePosition(), {(float)SW/2-150, 400, 300, 40});
        }
        if (ClickedButton(SW/2 - 100, 460, 200, 50)) {
            if (net_.Connect(ipBuf_, 7777))
                state_ = LobbyState::Waiting;
        }
    } else if (state_ == LobbyState::Hosting) {
        // Host can start when 4+ players
        if (playerCount_ >= 4 && ClickedButton(SW/2 - 100, SH - 120, 200, 50)) {
            StartGame();
        }
    }

    // Back button
    if (state_ != LobbyState::Main && ClickedButton(20, 20, 80, 36))
        state_ = LobbyState::Main;
}

void LobbyScreen::PopulatePlayers() {
    gameState_.players.clear();
    for (int i = 0; i < playerCount_; ++i) {
        if (playerNames_[i].empty()) continue;
        Player p;
        p.steamId = (uint64_t)i;
        p.name    = playerNames_[i];
        gameState_.players.push_back(p);
    }
}

void LobbyScreen::StartGame() {
    PopulatePlayers();
    NetMessage msg;
    msg.type    = MsgType::S_PhaseChange;
    msg.ival[0] = (int)GamePhase::CardDeal;
    msg.ival[1] = 0;
    net_.BroadcastToAll(msg);
    TransitionTo(ScreenId::Game);
}

void LobbyScreen::Draw() {
    const int SW = GetScreenWidth(), SH = GetScreenHeight();
    ClearBackground(BG);

    // Title
    const char* title = "Be Fools";
    KDrawText(title, SW/2 - KMeasureText(title, 52)/2, 80, 52, ACCENT);

    if (state_ == LobbyState::Main) {
        KDrawText("멀티플레이어", SW/2 - KMeasureText("멀티플레이어", 22)/2, 220, 22, GRAY);
        // Name input
        KDrawText("이름:", SW/2 - 200, 290, 18, LIGHTGRAY);
        DrawRectangle(SW/2 - 150, 285, 300, 36, PANEL);
        DrawRectangleLines(SW/2 - 150, 285, 300, 36, DARKGRAY);
        KDrawText(nameBuf_, SW/2 - 140, 294, 18, WHITE);
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            nameFocused_ = CheckCollisionPointRec(GetMousePosition(), {(float)SW/2-150, 285, 300, 36});
        HandleInput(nameBuf_, sizeof(nameBuf_), nameFocused_);

        DrawButton("방 만들기",  SW/2 - 220, 340, 200, 60, BTN_B);
        DrawButton("참가하기",   SW/2 + 20,  340, 200, 60, BTN_G);

    } else if (state_ == LobbyState::Joining) {
        KDrawText("IP 주소", SW/2 - KMeasureText("IP 주소", 20)/2, 300, 20, LIGHTGRAY);
        Color ipCol = ipFocused_ ? ACCENT : DARKGRAY;
        DrawRectangle(SW/2 - 150, 340, 300, 40, PANEL);
        DrawRectangleLines(SW/2 - 150, 340, 300, 40, ipCol);
        KDrawText(ipBuf_, SW/2 - 140, 351, 18, WHITE);

        KDrawText("이름", SW/2 - KMeasureText("이름", 20)/2, 393, 20, LIGHTGRAY);
        Color nmCol = nameFocused_ ? ACCENT : DARKGRAY;
        DrawRectangle(SW/2 - 150, 400, 300, 40, PANEL);
        DrawRectangleLines(SW/2 - 150, 400, 300, 40, nmCol);
        KDrawText(nameBuf_, SW/2 - 140, 411, 18, WHITE);

        DrawButton("접속",  SW/2 - 100, 460, 200, 50, BTN_B);
        DrawButton("뒤로",  20, 20, 80, 36, DARKGRAY);

    } else if (state_ == LobbyState::Hosting || state_ == LobbyState::Waiting) {
        const char* sub = (state_ == LobbyState::Hosting)
            ? "플레이어 대기 중..."
            : "호스트 연결 대기 중...";
        KDrawText(sub, SW/2 - KMeasureText(sub, 20)/2, 220, 20, GRAY);

        KDrawText("IP: 127.0.0.1", SW/2 - KMeasureText("IP: 127.0.0.1", 18)/2, 255, 18, LIGHTGRAY);

        // Player list
        for (int i = 0; i < playerCount_; ++i) {
            if (playerNames_[i].empty()) continue;
            int py = 300 + i * 48;
            DrawRectangle(SW/2 - 200, py, 400, 40, PANEL);
            char buf[64];
            snprintf(buf, sizeof(buf), "%d.  %s", i + 1, playerNames_[i].c_str());
            KDrawText(buf, SW/2 - 180, py + 10, 18, WHITE);
            if (i == net_.MyPlayerId())
                KDrawText("(나)", SW/2 + 160, py + 10, 16, ACCENT);
        }

        char cntBuf[32];
        snprintf(cntBuf, sizeof(cntBuf), "%d / 6 명", playerCount_);
        KDrawText(cntBuf, SW/2 - KMeasureText(cntBuf, 18)/2, 620, 18, LIGHTGRAY);

        if (state_ == LobbyState::Hosting) {
            if (playerCount_ >= 4)
                DrawButton("게임 시작", SW/2 - 100, SH - 120, 200, 50, BTN_G);
            else {
                const char* wait = "4명 이상이어야 시작 가능";
                KDrawText(wait, SW/2 - KMeasureText(wait, 16)/2, SH - 100, 16, GRAY);
            }
        }
        DrawButton("뒤로", 20, 20, 80, 36, DARKGRAY);
    }
}
