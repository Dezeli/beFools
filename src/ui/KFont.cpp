#include "KFont.h"
#include <vector>
#include <cstdio>

static Font  gFont;
static bool  gLoaded = false;

void KFontInit() {
    const char* fontPath = "C:/Windows/Fonts/malgun.ttf";

    // 필요한 유니코드 범위 수집
    std::vector<int> cps;
    for (int i = 32;     i <= 126;   i++) cps.push_back(i); // ASCII
    for (int i = 0x2190; i <= 0x21FF; i++) cps.push_back(i); // 화살표 (←↑→↓ 등)
    for (int i = 0x2500; i <= 0x257F; i++) cps.push_back(i); // 박스 드로잉
    for (int i = 0x2600; i <= 0x26FF; i++) cps.push_back(i); // 기타 기호 (★⚠⚑ 등)
    for (int i = 0x3130; i <= 0x318F; i++) cps.push_back(i); // 한글 호환 자모
    for (int i = 0xAC00; i <= 0xD7A3; i++) cps.push_back(i); // 한글 음절 전체

    gFont = LoadFontEx(fontPath, 48, cps.data(), (int)cps.size());

    if (gFont.texture.id == 0) {
        // 폰트 로드 실패 시 기본 폰트 사용
        printf("[KFont] 폰트 로드 실패: %s\n", fontPath);
        gLoaded = false;
        return;
    }

    SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);
    gLoaded = true;
}

void KFontFree() {
    if (gLoaded) {
        UnloadFont(gFont);
        gLoaded = false;
    }
}

void KDrawText(const char* text, int x, int y, int fontSize, Color color) {
    if (!gLoaded) {
        DrawText(text, x, y, fontSize, color);
        return;
    }
    DrawTextEx(gFont, text, {(float)x, (float)y}, (float)fontSize, 0.5f, color);
}

int KMeasureText(const char* text, int fontSize) {
    if (!gLoaded) return MeasureText(text, fontSize);
    Vector2 size = MeasureTextEx(gFont, text, (float)fontSize, 0.5f);
    return (int)size.x;
}
