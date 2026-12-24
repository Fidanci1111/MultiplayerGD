#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <algorithm>
#include <vector>

using namespace geode::prelude;

struct LevelEntry {
    int id;
    std::string name;
};

static std::string resolveModResource(const std::string& filename) {
    auto utils = CCFileUtils::sharedFileUtils();
    std::string nestedPath = fmt::format("{}/esila.multiplayer/{}", Mod::get()->getID(), filename);
    if (utils->fullPathForFilename(nestedPath.c_str(), false) != nestedPath) return nestedPath;
    std::string directPath = fmt::format("{}/{}", Mod::get()->getID(), filename);
    if (utils->fullPathForFilename(directPath.c_str(), false) != directPath) return directPath;
    return directPath;
}

class VersusLayer : public CCLayer {
protected:
    CCNode* m_lobbyContainer = nullptr;
    CCNode* m_roomsContainer = nullptr;
    CCNode* m_emptyContainer = nullptr;
    CCNode* m_createRoomContainer = nullptr;
    CCNode* m_levelPickerContainer = nullptr;
    CCNode* m_roomLobbyContainer = nullptr;

    CCTextInputNode* m_roomNameInput = nullptr;
    CCLabelBMFont* m_chooseLevelLabel = nullptr;
    CCLabelBMFont* m_maxPlayersLabel = nullptr;
    CCLabelBMFont* m_privacyLabel = nullptr;

    bool m_hasCreatedRoom = false;
    std::string m_createdRoomTitle = "";
    int m_selectedLevelID = 1;
    std::string m_selectedLevelName = "Stereo Madness";
    int m_maxPlayers = 100;
    bool m_isPublic = true;
    int m_levelPage = 0;

    std::vector<LevelEntry> m_mainLevels = {
        {1, "Stereo Madness"}, {2, "Back On Track"}, {3, "Polargeist"}, {4, "Dry Out"},
        {5, "Base After Base"}, {6, "Cant Let Go"}, {7, "Jumper"}, {8, "Time Machine"},
        {9, "Cycles"}, {10, "xStep"}, {11, "Clutterfunk"}, {12, "Theory of Everything"},
        {13, "Electrodynamix"}, {14, "Hexagon Force"}, {15, "Blast Processing"}, {16, "Theory of Everything 2"},
        {17, "Geometrical Dominator"}, {18, "Deadlocked"}, {19, "Fingerdash"}, {20, "Dash"}
    };

    CCNode* createCleanStripedBG(CCSize winSize) {
        auto bgNode = CCNode::create();
        ccColor4B stripeColors[7] = {
            {153, 0, 255, 255}, {120, 0, 255, 255}, {75, 0, 255, 255},
            {10, 20, 255, 255}, {0, 110, 255, 255}, {0, 180, 255, 255}, {0, 255, 255, 255}
        };
        float stripeHeight = winSize.height / 7.0f;
        for (int i = 0; i < 7; i++) {
            auto stripe = CCLayerColor::create(stripeColors[i], winSize.width, stripeHeight + 1.f);
            stripe->setPosition({0.f, i * stripeHeight});
            bgNode->addChild(stripe);
        }
        return bgNode;
    }

    void hideAllViews() {
        m_lobbyContainer->setVisible(false);
        m_roomsContainer->setVisible(false);
        m_emptyContainer->setVisible(false);
        m_createRoomContainer->setVisible(false);
        m_levelPickerContainer->setVisible(false);
        m_roomLobbyContainer->setVisible(false);
    }

    // ==========================================
    // VIEW: CREATE ROOM PANEL (Mockup Images 1 & 2)
    // ==========================================
    void buildCreateRoomView(CCSize winSize) {
        m_createRoomContainer = CCNode::create();
        m_createRoomContainer->setVisible(false);
        this->addChild(m_createRoomContainer, 4);
        m_createRoomContainer->addChild(createCleanStripedBG(winSize), -1);

        auto panel = CCScale9Sprite::create("GJ_square01.png");
        panel->setContentSize({440.f, 255.f});
        panel->setPosition(winSize / 2);
        m_createRoomContainer->addChild(panel);

        // Top Input Box: Room Name
        auto nameBox = CCScale9Sprite::create("square02b_001.png");
        nameBox->setColor({130, 60, 15});
        nameBox->setContentSize({390.f, 40.f});
        nameBox->setPosition({220.f, 210.f});
        panel->addChild(nameBox);

        m_roomNameInput = CCTextInputNode::create(370.f, 35.f, "ENTER OF YOU ROOM NAME", "goldFont.fnt");
        m_roomNameInput->setLabelPlaceholderColor({255, 200, 100});
        m_roomNameInput->setLabelPlaceholderScale(0.62f);
        m_roomNameInput->setMaxLabelScale(0.65f);
        m_roomNameInput->setAllowedChars("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-!");
        m_roomNameInput->setPosition({220.f, 210.f});
        panel->addChild(m_roomNameInput, 5);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        panel->addChild(menu, 5);

        // Middle Button: CHOOSE LEVEL
        auto lvlBox = CCScale9Sprite::create("square02b_001.png");
        lvlBox->setColor({130, 60, 15});
        lvlBox->setContentSize({310.f, 42.f});
        m_chooseLevelLabel = CCLabelBMFont::create("CHOOSE LEVEL", "goldFont.fnt");
        m_chooseLevelLabel->setScale(0.75f);
        m_chooseLevelLabel->setPosition({155.f, 21.f});
        lvlBox->addChild(m_chooseLevelLabel);

        auto chooseLvlBtn = CCMenuItemSpriteExtra::create(lvlBox, this, menu_selector(VersusLayer::onOpenLevelPicker));
        chooseLvlBtn->setPosition({220.f, 132.f});
        menu->addChild(chooseLvlBtn);

        // Bottom-Left: Max Players ("100")
        auto countBox = CCScale9Sprite::create("square02b_001.png");
        countBox->setColor({130, 60, 15});
        countBox->setContentSize({85.f, 38.f});
        m_maxPlayersLabel = CCLabelBMFont::create("100", "goldFont.fnt");
        m_maxPlayersLabel->setScale(0.7f);
        m_maxPlayersLabel->setPosition({42.5f, 19.f});
        countBox->addChild(m_maxPlayersLabel);

        auto countBtn = CCMenuItemSpriteExtra::create(countBox, this, menu_selector(VersusLayer::onToggleMaxPlayers));
        countBtn->setPosition({65.f, 48.f});
        menu->addChild(countBtn);

        // Bottom-Right: "PUBLIC" / "PRIVATE"
        auto pubBox = CCScale9Sprite::create("square02b_001.png");
        pubBox->setColor({130, 60, 15});
        pubBox->setContentSize({135.f, 38.f});
        m_privacyLabel = CCLabelBMFont::create("PUBLIC", "goldFont.fnt");
        m_privacyLabel->setScale(0.7f);
        m_privacyLabel->setPosition({67.5f, 19.f});
        pubBox->addChild(m_privacyLabel);

        auto pubBtn = CCMenuItemSpriteExtra::create(pubBox, this, menu_selector(VersusLayer::onTogglePrivacy));
        pubBtn->setPosition({355.f, 48.f});
        menu->addChild(pubBtn);

        // Bottom-Center: White "CREATE" Button
        auto createCard = CCLayerColor::create({245, 245, 245, 255}, 135.f, 40.f);
        auto createTxt = CCLabelBMFont::create("CREATE", "bigFont.fnt");
        createTxt->setColor({255, 255, 255});
        createTxt->setScale(0.68f);
        createTxt->setPosition({67.5f, 20.f});
        createCard->addChild(createTxt);

        auto confirmBtn = CCMenuItemSpriteExtra::create(createCard, this, menu_selector(VersusLayer::onConfirmCreate));
        confirmBtn->setPosition({220.f, 32.f});
        menu->addChild(confirmBtn);
    }

    // ==========================================
    // VIEW: CHOOSE LEVEL PICKER (Mockup Images 4-9)
    // ==========================================
    void rebuildLevelPickerPage() {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        m_levelPickerContainer->removeAllChildren();

        // Full-screen brown panel matching your screenshots
        auto brownBG = CCLayerColor::create({150, 52, 0, 255}, winSize.width, winSize.height);
        m_levelPickerContainer->addChild(brownBG, -1);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_levelPickerContainer->addChild(menu, 5);

        int startIdx = m_levelPage * 4;
        for (int i = 0; i < 4; i++) {
            int idx = startIdx + i;
            if (idx >= (int)m_mainLevels.size()) break;

            auto& lvl = m_mainLevels[idx];
            auto lbl = CCLabelBMFont::create(lvl.name.c_str(), "bigFont.fnt");
            lbl->setScale(0.72f);

            auto btn = CCMenuItemSpriteExtra::create(lbl, this, menu_selector(VersusLayer::onSelectLevel));
            btn->setTag(lvl.id);
            btn->setAnchorPoint({0.f, 0.5f});
            btn->setPosition({28.f, winSize.height - 42.f - (i * 56.f)});
            menu->addChild(btn);
        }

        // Last page ("Dash") shows "Coming soon..." at the bottom (Mockup Image 9)
        if (m_levelPage == 4) {
            auto soonLbl = CCLabelBMFont::create("Coming soon...", "bigFont.fnt");
            soonLbl->setScale(0.85f);
            soonLbl->setPosition({winSize.width / 2, 42.f});
            m_levelPickerContainer->addChild(soonLbl, 5);
        }

        // Down arrow at the bottom to cycle pages (0 -> 1 -> 2 -> 3 -> 4 -> 0)
        auto downSpr = CCSprite::createWithSpriteFrameName("edit_downBtn_001.png");
        downSpr->setColor({110, 38, 0});
        downSpr->setScale(1.7f);
        auto nextBtn = CCMenuItemSpriteExtra::create(downSpr, this, menu_selector(VersusLayer::onNextLevelPage));
        nextBtn->setPosition({winSize.width / 2, 26.f});
        menu->addChild(nextBtn);
    }

    // ==========================================
    // VIEW: ACTIVE MULTIPLAYER ROOM LOBBY (Mockup Image 3)
    // ==========================================
    void rebuildActiveRoomLobby() {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        m_roomLobbyContainer->removeAllChildren();
        m_roomLobbyContainer->addChild(createCleanStripedBG(winSize), -1);

        // White "Multiplayer" Title at Top
        auto titleLbl = CCLabelBMFont::create("Multiplayer", "bigFont.fnt");
        titleLbl->setScale(0.85f);
        titleLbl->setPosition({winSize.width / 2, winSize.height - 24.f});
        m_roomLobbyContainer->addChild(titleLbl, 5);

        // Large Brown Room Box
        auto roomBox = CCScale9Sprite::create("GJ_square01.png");
        roomBox->setContentSize({420.f, 235.f});
        roomBox->setPosition({winSize.width * 0.46f, winSize.height * 0.46f});
        m_roomLobbyContainer->addChild(roomBox, 1);

        // Player Row inside Room Box (Cube Icon + Player Name)
