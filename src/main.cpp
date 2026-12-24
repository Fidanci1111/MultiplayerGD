#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <algorithm>
#include <vector>

using namespace geode::prelude;

struct LevelEntry { int id; std::string name; };

static std::string resolveModResource(const std::string& filename) {
    auto utils = CCFileUtils::sharedFileUtils();
    std::string nested = fmt::format("{}/esila.multiplayer/{}", Mod::get()->getID(), filename);
    if (utils->fullPathForFilename(nested.c_str(), false) != nested) return nested;
    std::string direct = fmt::format("{}/{}", Mod::get()->getID(), filename);
    if (utils->fullPathForFilename(direct.c_str(), false) != direct) return direct;
    return direct;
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
        {1,"Stereo Madness"}, {2,"Back On Track"}, {3,"Polargeist"}, {4,"Dry Out"},
        {5,"Base After Base"}, {6,"Cant Let Go"}, {7,"Jumper"}, {8,"Time Machine"},
        {9,"Cycles"}, {10,"xStep"}, {11,"Clutterfunk"}, {12,"Theory of Everything"},
        {13,"Electrodynamix"}, {14,"Hexagon Force"}, {15,"Blast Processing"}, {16,"Theory of Everything 2"},
        {17,"Geometrical Dominator"}, {18,"Deadlocked"}, {19,"Fingerdash"}, {20,"Dash"}
    };

    CCNode* createCleanStripedBG(CCSize s) {
        auto n = CCNode::create();
        ccColor4B c[7] = {{153,0,255,255},{120,0,255,255},{75,0,255,255},{10,20,255,255},{0,110,255,255},{0,180,255,255},{0,255,255,255}};
        float h = s.height / 7.0f;
        for (int i = 0; i < 7; i++) {
            auto st = CCLayerColor::create(c[i], s.width, h + 1.f);
            st->setPosition({0.f, i * h});
            n->addChild(st);
        }
        return n;
    }

    void hideAllViews() {
        m_lobbyContainer->setVisible(false); m_roomsContainer->setVisible(false);
        m_emptyContainer->setVisible(false); m_createRoomContainer->setVisible(false);
        m_levelPickerContainer->setVisible(false); m_roomLobbyContainer->setVisible(false);
    }

    void buildCreateRoomView(CCSize s) {
        m_createRoomContainer = CCNode::create(); m_createRoomContainer->setVisible(false);
        this->addChild(m_createRoomContainer, 4);
        m_createRoomContainer->addChild(createCleanStripedBG(s), -1);

        auto panel = CCScale9Sprite::create("GJ_square01.png");
        panel->setContentSize({440.f, 255.f}); panel->setPosition(s / 2);
        m_createRoomContainer->addChild(panel);

        auto nameBox = CCScale9Sprite::create("square02b_001.png");
        nameBox->setColor({130, 60, 15}); nameBox->setContentSize({390.f, 40.f}); nameBox->setPosition({220.f, 210.f});
        panel->addChild(nameBox);

        m_roomNameInput = CCTextInputNode::create(370.f, 35.f, "ENTER OF YOU ROOM NAME", "goldFont.fnt");
        m_roomNameInput->setLabelPlaceholderColor({255, 200, 100}); m_roomNameInput->setLabelPlaceholderScale(0.62f);
        m_roomNameInput->setMaxLabelScale(0.65f); m_roomNameInput->setPosition({220.f, 210.f});
        m_roomNameInput->setAllowedChars("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-!");
        panel->addChild(m_roomNameInput, 5);

        auto menu = CCMenu::create(); menu->setPosition({0, 0}); panel->addChild(menu, 5);

        auto lvlBox = CCScale9Sprite::create("square02b_001.png");
        lvlBox->setColor({130, 60, 15}); lvlBox->setContentSize({310.f, 42.f});
        m_chooseLevelLabel = CCLabelBMFont::create("CHOOSE LEVEL", "goldFont.fnt");
        m_chooseLevelLabel->setScale(0.75f); m_chooseLevelLabel->setPosition({155.f, 21.f});
        lvlBox->addChild(m_chooseLevelLabel);
        auto chooseBtn = CCMenuItemSpriteExtra::create(lvlBox, this, menu_selector(VersusLayer::onOpenLevelPicker));
        chooseBtn->setPosition({220.f, 132.f}); menu->addChild(chooseBtn);

        auto cntBox = CCScale9Sprite::create("square02b_001.png");
        cntBox->setColor({130, 60, 15}); cntBox->setContentSize({85.f, 38.f});
        m_maxPlayersLabel = CCLabelBMFont::create("100", "goldFont.fnt");
        m_maxPlayersLabel->setScale(0.7f); m_maxPlayersLabel->setPosition({42.5f, 19.f});
        cntBox->addChild(m_maxPlayersLabel);
        auto cntBtn = CCMenuItemSpriteExtra::create(cntBox, this, menu_selector(VersusLayer::onToggleMaxPlayers));
        cntBtn->setPosition({65.f, 48.f}); menu->addChild(cntBtn);

        auto pubBox = CCScale9Sprite::create("square02b_001.png");
        pubBox->setColor({130, 60, 15}); pubBox->setContentSize({135.f, 38.f});
        m_privacyLabel = CCLabelBMFont::create("PUBLIC", "goldFont.fnt");
        m_privacyLabel->setScale(0.7f); m_privacyLabel->setPosition({67.5f, 19.f});
        pubBox->addChild(m_privacyLabel);
        auto pubBtn = CCMenuItemSpriteExtra::create(pubBox, this, menu_selector(VersusLayer::onTogglePrivacy));
        pubBtn->setPosition({355.f, 48.f}); menu->addChild(pubBtn);

        auto cCard = CCLayerColor::create({245, 245, 245, 255}, 135.f, 40.f);
        auto cTxt = CCLabelBMFont::create("CREATE", "bigFont.fnt");
        cTxt->setScale(0.68f); cTxt->setPosition({67.5f, 20.f}); cCard->addChild(cTxt);
        auto confirmBtn = CCMenuItemSpriteExtra::create(cCard, this, menu_selector(VersusLayer::onConfirmCreate));
        confirmBtn->setPosition({220.f, 32.f}); menu->addChild(confirmBtn);
    }

    void rebuildLevelPickerPage() {
        auto s = CCDirector::sharedDirector()->getWinSize();
        m_levelPickerContainer->removeAllChildren();
        m_levelPickerContainer->addChild(CCLayerColor::create({150, 52, 0, 255}, s.width, s.height), -1);

        auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_levelPickerContainer->addChild(menu, 5);
        for (int i = 0; i < 4; i++) {
            int idx = m_levelPage * 4 + i;
            if (idx >= (int)m_mainLevels.size()) break;
            auto& lvl = m_mainLevels[idx];
            auto lbl = CCLabelBMFont::create(lvl.name.c_str(), "bigFont.fnt"); lbl->setScale(0.72f);
            auto btn = CCMenuItemSpriteExtra::create(lbl, this, menu_selector(VersusLayer::onSelectLevel));
            btn->setTag(lvl.id); btn->setAnchorPoint({0.f, 0.5f}); btn->setPosition({28.f, s.height - 42.f - (i * 56.f)});
            menu->addChild(btn);
        }
        if (m_levelPage == 4) {
            auto soon = CCLabelBMFont::create("Coming soon...", "bigFont.fnt");
            soon->setScale(0.85f); soon->setPosition({s.width / 2, 48.f}); m_levelPickerContainer->addChild(soon, 5);
        }
        auto down = CCSprite::createWithSpriteFrameName("edit_downBtn_001.png");
        down->setColor({110, 38, 0}); down->setScale(1.7f);
        auto nextBtn = CCMenuItemSpriteExtra::create(down, this, menu_selector(VersusLayer::onNextLevelPage));
        nextBtn->setPosition({s.width / 2, 24.f}); menu->addChild(nextBtn);
    }

    void rebuildActiveRoomLobby() {
        auto s = CCDirector::sharedDirector()->getWinSize();
        m_roomLobbyContainer->removeAllChildren();
        m_roomLobbyContainer->addChild(createCleanStripedBG(s), -1);

        auto title = CCLabelBMFont::create("Multiplayer", "bigFont.fnt");
        title->setScale(0.85f); title->setPosition({s.width / 2, s.height - 24.f});
        m_roomLobbyContainer->addChild(title, 5);

        auto box = CCScale9Sprite::create("GJ_square01.png");
        box->setContentSize({420.f, 235.f}); box->setPosition({s.width * 0.46f, s.height * 0.46f});
        m_roomLobbyContainer->addChild(box, 1);

        auto row = CCScale9Sprite::create("square02b_001.png");
        row->setColor({195, 75, 0}); row->setContentSize({255.f, 52.f}); row->setPosition({135.f, 202.f});
        box->addChild(row);

        auto gm = GameManager::sharedState();
        std::string pName = gm->m_playerName.empty() ? "EsilaGD" : gm->m_playerName;
        auto icon = SimplePlayer::create(gm->getPlayerFrame());
        icon->setColor(gm->colorForIdx(gm->getPlayerColor())); icon->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
        icon->setPosition({30.f, 26.f}); icon->setScale(1.05f); row->addChild(icon);

        auto nLbl = CCLabelBMFont::create(pName.c_str(), "bigFont.fnt");
        nLbl->setAnchorPoint({0.f, 0.5f}); nLbl->setScale(0.75f); nLbl->setPosition({62.f, 26.f}); row->addChild(nLbl);

        auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_roomLobbyContainer->addChild(menu, 10);
        auto startSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png"); startSpr->setScale(0.42f);
        auto startBtn = CCMenuItemSpriteExtra::create(startSpr, this, menu_selector(VersusLayer::onStartMatch));
        startBtn->setPosition({s.width - 30.f, s.height * 0.56f}); menu->addChild(startBtn);

        auto gearSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png"); gearSpr->setScale(0.68f);
        auto gearBtn = CCMenuItemSpriteExtra::create(gearSpr, this, menu_selector(VersusLayer::onRoomSettings));
        gearBtn->setPosition({s.width - 30.f, s.height * 0.36f}); menu->addChild(gearBtn);
    }

    void rebuildRoomList() {
        auto s = CCDirector::sharedDirector()->getWinSize();
        m_roomsContainer->removeAllChildren();
        m_roomsContainer->addChild(createCleanStripedBG(s), -1);

        auto gm = GameManager::sharedState();
        std::string pName = gm->m_playerName.empty() ? "Player" : gm->m_playerName;
