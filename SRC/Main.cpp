#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <random>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

using namespace geode::prelude;

struct DecoPalette {
    std::string name;
    ccColor3B bg;
    ccColor3B ground;
    ccColor3B c1; // Main outline / border
    ccColor3B c2; // Inner fill
    ccColor3B c3; // Glow / accent
    ccColor3B c4; // Secondary detail
};

static const std::vector<DecoPalette> PALETTES = {
    {"Cyber Neon",     {10, 12, 28},   {6, 8, 20},     {0, 245, 255},   {14, 22, 48},   {255, 40, 180},  {120, 255, 240}},
    {"Sunset Synth",   {28, 10, 32},   {18, 6, 22},    {255, 190, 60},  {48, 16, 44},   {255, 65, 110},  {255, 235, 150}},
    {"Emerald Tech",   {8, 24, 20},    {5, 15, 12},    {50, 255, 170},  {12, 38, 30},   {180, 255, 80},  {220, 255, 235}},
    {"Royal Gold",     {18, 14, 10},   {10, 8, 6},     {255, 215, 90},  {34, 26, 18},   {255, 140, 40},  {255, 248, 210}},
    {"Crimson Core",   {24, 6, 10},    {14, 4, 6},     {255, 50, 75},   {42, 10, 16},   {255, 160, 60},  {255, 210, 215}},
    {"Arctic Frost",   {14, 24, 38},   {8, 16, 28},    {180, 235, 255}, {24, 42, 68},   {90, 185, 255},  {245, 252, 255}},
    {"Violet Abyss",   {16, 8, 34},    {10, 4, 22},    {195, 110, 255}, {30, 16, 58},   {90, 220, 255},  {235, 200, 255}},
    {"Solar Flare",    {30, 14, 6},    {18, 8, 4},     {255, 130, 30},  {52, 24, 10},   {255, 230, 70},  {255, 240, 190}},
    {"Toxic Matrix",   {6, 18, 8},     {4, 10, 5},     {110, 255, 50},  {12, 32, 14},   {0, 220, 130},   {210, 255, 190}},
    {"Mono Contrast",  {12, 12, 14},   {6, 6, 8},      {255, 255, 255}, {22, 22, 26},   {190, 195, 210}, {245, 245, 250}}
};

static const std::vector<std::string> STYLE_NAMES = {
    "1. Modern Glow",
    "2. Cyber Grid",
    "3. 3D Isometric",
    "4. Tech Circuit",
    "5. Crystal Facets",
    "6. Neon Frame",
    "7. Royal Ornate",
    "8. Starlight Core",
    "9. Clean 1.0+",
    "10. Glitch Pulse"
};

class $modify(AutoDecoEditorUI, EditorUI) {
    struct Fields {
        int m_lastStyle = -1;
        int m_lastPalette = -1;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->setID("auto-deco-menu"_spr);

        auto spr = ButtonSprite::create("Deco", "goldFont.fnt", "GJ_button_05.png", 0.75f);
        spr->setScale(0.65f);

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(AutoDecoEditorUI::onGenerateRandomDeco)
        );
        btn->setPosition({winSize.width - 42.f, winSize.height - 95.f});
        btn->setID("auto-deco-btn"_spr);

        menu->addChild(btn);
        this->addChild(menu, 100);

        return true;
    }

    void applyColorToChannel(LevelEditorLayer* lel, int channelID, ccColor3B col, bool blending = false) {
        if (!lel || !lel->m_levelSettings || !lel->m_levelSettings->m_effectManager) return;
        auto action = lel->m_levelSettings->m_effectManager->getColorAction(channelID);
        if (action) {
            action->m_fromColor = col;
            action->m_toColor = col;
            action->m_blending = blending;
            action->m_fromOpacity = 1.0f;
            action->m_toOpacity = 1.0f;
        }
    }

    void onGenerateRandomDeco(CCObject*) {
        auto lel = LevelEditorLayer::get();
        if (!lel) return;

        auto selected = this->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create(
                "Auto Rate Deco",
                "Сначала выдели блоки или конструкции в редакторе (Swipe / Select), а затем нажми кнопку <cy>Deco</c>!",
                "OK"
            )->show();
            return;
        }

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> styleDist(0, 9);
        std::uniform_int_distribution<> palDist(0, static_cast<int>(PALETTES.size()) - 1);

        int styleIdx = styleDist(gen);
        if (styleIdx == m_fields->m_lastStyle) styleIdx = (styleIdx + 1) % 10;
        m_fields->m_lastStyle = styleIdx;

        int palIdx = palDist(gen);
        if (palIdx == m_fields->m_lastPalette) palIdx = (palIdx + 1) % PALETTES.size();
        m_fields->m_lastPalette = palIdx;

        const auto& pal = PALETTES[palIdx];

        // Apply custom color channels:
        // 1000 = BG, 1001 = Ground, 1 = Outline, 2 = Fill, 3 = Glow (blending), 4 = Accent
        applyColorToChannel(lel, 1000, pal.bg, false);
        applyColorToChannel(lel, 1001, pal.ground, false);
        applyColorToChannel(lel, 1, pal.c1, false);
        applyColorToChannel(lel, 2, pal.c2, false);
        applyColorToChannel(lel, 3, pal.c3, true);
        applyColorToChannel(lel, 4, pal.c4, false);

        std::string objStream;
        auto addObj = [&](int id, float x, float y, float rot, float scale, int zLayer, int zOrder, int c1, int c2) {
            objStream += fmt::format(
                "1,{},2,{:.2f},3,{:.2f},6,{:.1f},32,{:.2f},24,{},25,{},21,{},22,{},155,1;",
                id, x, y, rot, scale, zLayer, zOrder, c1, c2
            );
        };

        int count = 0;
        for (auto* obj : CCArrayExt<GameObject*>(selected)) {
            if (!obj) continue;
            float x = obj->getPositionX();
            float y = obj->getPositionY();
            float r = obj->getRotation();
            int id = obj->m_objectID;

            // Detect spikes vs blocks
            bool isSpike = (id == 8 || id == 39 || id == 103 || id == 135 || id == 216 || id == 217 || id == 218);

            if (isSpike) {
                // Rate-worthy spike layering (inner core + glow aura)
                addObj(8, x, y, r, 0.55f, 3, 10, 4, 3);
                addObj(1888, x, y, r, 0.85f, 1, 5, 3, 3);
                if (styleIdx % 2 == 1) {
                    addObj(1764, x, y, r + 45.f, 0.45f, 3, 12, 1, 3);
                }
                count++;
                continue;
            }

            // Generate 1 of 10 distinct styles on top of block
            switch (styleIdx) {
                case 0: // Modern Glow
                    addObj(5, x, y, 0.f, 1.0f, 1, 2, 2, 2);
                    addObj(4, x, y, 0.f, 1.0f, 2, 5, 1, 2);
                    addObj(1888, x, y, 0.f, 0.95f, 1, 3, 3, 3);
                    addObj(1764, x, y, 0.f, 0.35f, 3, 8, 4, 3);
                    break;

                case 1: // Cyber Grid
                    addObj(5, x, y, 0.f, 1.0f, 1, 2, 2, 2);
                    addObj(2, x, y, 0.f, 1.0f, 2, 4, 1, 2);
                    addObj(1764, x - 9.f, y + 9.f, 0.f, 0.22f, 3, 8, 4, 3);
                    addObj(1764, x + 9.f, y - 9.f, 0.f, 0.22f, 3, 8, 3, 4);
                    break;

                case 2: // 3D Isometric
                    addObj(5, x - 5.f, y - 5.f, 0.f, 1.0f, -1, 1, 2, 2);
                    addObj(4, x - 5.f, y - 5.f, 0.f, 1.0f, -1, 2, 3, 2);
                    addObj(5, x, y, 0.f, 1.0f, 1, 4, 2, 2);
                    addObj(4, x, y, 0.f, 1.0f, 2, 6, 1, 2);
                    break;

                case 3: // Tech Circuit
                    addObj(5, x, y, 0.f, 1.0f, 1, 2, 2, 2);
                    addObj(4, x, y, 0.f, 1.0f, 2, 5, 1, 2);
                    addObj(1764, x, y, 45.f, 0.45f, 2, 7, 3, 4);
                    addObj(1764, x, y, 0.f, 0.20f, 3, 9, 4, 4);
                    break;

                case 4: // Crystal Facets
                    addObj(5, x, y, 0.f, 1.0f, 1, 2, 2, 2);
                    addObj(693, x, y, 0.f, 0.90f, 2, 5, 3, 2);
                    addObj(693, x, y, 180.f, 0.65f, 2, 6, 4, 3);
                    addObj(4, x, y, 0.f, 1.0f, 3, 8, 1, 2);
                    break;

                case 5: // Neon Frame
                    addObj(5, x, y, 0.f, 1.0f, 1, 2, 2, 2);
                    addObj(4, x, y, 0.f, 1.0f, 2, 5, 1, 2);
                    addObj(4, x, y, 0.f, 0.72f, 2, 6, 3, 2);
                    addObj(4, x, y, 0.f, 0.42f, 3, 7, 4, 3);
                    break;

                case 6: // Royal Ornate
                    addObj(5, x, y, 0.f, 1.0f, 1, 2, 2, 2);
                    addObj(4, x, y, 0.f, 1.0f, 2, 5, 1, 2);
                    addObj(1764, x, y, 45.f, 0.55f, 2, 6, 4, 3);
                    addObj(1764, x, y, 0.f, 0.55f, 2, 7, 1, 3);
                    break;

                case 7: // Starlight Core
                    addObj(5, x, y, 0.f, 1.0f, 1, 2, 2, 2);
                    addObj(1888, x, y, 0.f, 1.1f, 1, 3, 3, 3);
                    addObj(1764, x, y, 45.f, 0.38f, 3, 8, 4, 3);
                    addObj(4, x, y, 0.f, 1.0f, 2, 5, 1, 2);
                    break;

                case 8: // Clean 1.0+
                    addObj(5, x, y, 0.f, 1.0f, 1, 2, 2, 2);
                    addObj(4, x, y, 0.f, 1.0f, 2, 5, 1, 2);
                    addObj(7, x, y + 6.f, 0.f, 0.85f, 2, 6, 4, 4);
                    break;

                case 9: // Glitch Pulse
                    addObj(5, x + 3.f, y - 2.f, 0.f, 1.0f, 1, 2, 3, 3);
                    addObj(5, x - 2.f, y + 2.f, 0.f, 1.0f, 1, 3, 4, 4);
                    addObj(5, x, y, 0.f, 1.0f, 2, 4, 2, 2);
                    addObj(4, x, y, 0.f, 1.0f, 2, 6, 1, 2);
                    break;
            }
            count++;
        }

        if (!objStream.empty()) {
            auto created = lel->createObjectsFromString(objStream.c_str(), true, true);
            this->updateButtons();
            this->updateObjectInfoLabel();

            Notification::create(
                fmt::format("{} | {} ({} шт.)", STYLE_NAMES[styleIdx], pal.name, count),
                NotificationIcon::Success,
                2.5f
            )->show();
        }
    }
};
