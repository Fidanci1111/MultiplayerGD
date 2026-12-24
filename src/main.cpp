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
        std::string titleText = m_createdRoomTitle.empty() ? fmt::format("{}'s room", pName) : m_createdRoomTitle;

        auto card = CCLayerColor::create({255, 255, 255, 255}, 360.f, 68.f);
        auto icon = SimplePlayer::create(gm->getPlayerFrame());
        icon->setColor(gm->colorForIdx(gm->getPlayerColor())); icon->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
        icon->setPosition({42.f, 34.f}); icon->setScale(1.1f); card->addChild(icon);

        auto nLbl = CCLabelBMFont::create(titleText.c_str(), "bigFont.fnt");
        nLbl->setColor({0,0,0}); nLbl->setAnchorPoint({0.f,0.5f}); nLbl->setScale(0.65f); nLbl->setPosition({95.f,44.f}); card->addChild(nLbl);

        auto lLbl = CCLabelBMFont::create(fmt::format("(Level: {})", m_selectedLevelName).c_str(), "chatFont.fnt");
        lLbl->setColor({0,0,0}); lLbl->setAnchorPoint({0.f,0.5f}); lLbl->setScale(0.85f); lLbl->setPosition({95.f,20.f}); card->addChild(lLbl);

        auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_roomsContainer->addChild(menu);
        auto cardBtn = CCMenuItemSpriteExtra::create(card, this, menu_selector(VersusLayer::onJoinRoom));
        cardBtn->setPosition({s.width / 2, s.height * 0.72f}); menu->addChild(cardBtn);

        auto down = CCSprite::createWithSpriteFrameName("edit_downBtn_001.png"); down->setColor({0,220,255}); down->setScale(1.5f);
        auto downBtn = CCMenuItemSpriteExtra::create(down, this, menu_selector(VersusLayer::onScrollDown));
        downBtn->setPosition({s.width / 2, 32.f}); menu->addChild(downBtn);
    }

    bool init() override {
        if (!CCLayer::init()) return false;
        auto s = CCDirector::sharedDirector()->getWinSize();

        auto bMenu = CCMenu::create(); bMenu->setPosition({0, 0});
        auto bBtn = CCMenuItemSpriteExtra::create(CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), this, menu_selector(VersusLayer::onBack));
        bBtn->setPosition({25.f, s.height - 25.f}); bMenu->addChild(bBtn); this->addChild(bMenu, 30);

        m_lobbyContainer = CCNode::create(); this->addChild(m_lobbyContainer, 1);
        if (auto bg = CCSprite::create(resolveModResource("MultiplayerBG.png").c_str())) {
            bg->setPosition(s / 2); bg->setScaleX(s.width / bg->getContentWidth()); bg->setScaleY(s.height / bg->getContentHeight());
            m_lobbyContainer->addChild(bg, -1);
        }
        auto lMenu = CCMenu::create(); lMenu->setPosition({0, 0}); m_lobbyContainer->addChild(lMenu);
        if (auto pSpr = CCSprite::create(resolveModResource("Playbutton.png").c_str())) {
            auto pBtn = CCMenuItemSpriteExtra::create(pSpr, this, menu_selector(VersusLayer::onPlay));
            pBtn->setPosition({s.width * 0.28f, s.height * 0.65f}); lMenu->addChild(pBtn);
        }
        if (auto cSpr = CCSprite::create(resolveModResource("Createbutton.png").c_str())) {
            auto cBtn = CCMenuItemSpriteExtra::create(cSpr, this, menu_selector(VersusLayer::onCreate));
            cBtn->setPosition({s.width * 0.28f, s.height * 0.28f}); lMenu->addChild(cBtn);
        }

        m_roomsContainer = CCNode::create(); m_roomsContainer->setVisible(false); this->addChild(m_roomsContainer, 2);
        m_emptyContainer = CCNode::create(); m_emptyContainer->setVisible(false); this->addChild(m_emptyContainer, 3);
        m_emptyContainer->addChild(createCleanStripedBG(s), -1);
        auto eLbl = CCLabelBMFont::create("NO ROOMS WERE CREATED\nOR YOU HAVE NO INTERNET", "bigFont.fnt");
        eLbl->setAlignment(kCCTextAlignmentCenter); eLbl->setScale(0.65f); eLbl->setPosition(s / 2); m_emptyContainer->addChild(eLbl);

        this->buildCreateRoomView(s);
        m_levelPickerContainer = CCNode::create(); m_levelPickerContainer->setVisible(false); this->addChild(m_levelPickerContainer, 5);
        m_roomLobbyContainer = CCNode::create(); m_roomLobbyContainer->setVisible(false); this->addChild(m_roomLobbyContainer, 6);
        this->setKeypadEnabled(true);
        return true;
    }

    void onPlay(CCObject*) { this->hideAllViews(); if (!m_hasCreatedRoom) m_emptyContainer->setVisible(true); else { this->rebuildRoomList(); m_roomsContainer->setVisible(true); } }
    void onCreate(CCObject*) { this->hideAllViews(); m_createRoomContainer->setVisible(true); }
    void onOpenLevelPicker(CCObject*) { this->hideAllViews(); m_levelPage = 0; this->rebuildLevelPickerPage(); m_levelPickerContainer->setVisible(true); }
    void onNextLevelPage(CCObject*) { m_levelPage = (m_levelPage + 1) % 5; this->rebuildLevelPickerPage(); }
    void onSelectLevel(CCObject* sender) {
        m_selectedLevelID = sender->getTag();
        for (auto& lvl : m_mainLevels) if (lvl.id == m_selectedLevelID) { m_selectedLevelName = lvl.name; break; }
        m_chooseLevelLabel->setString(m_selectedLevelName.c_str());
        this->hideAllViews(); m_createRoomContainer->setVisible(true);
    }
    void onToggleMaxPlayers(CCObject*) {
        m_maxPlayers = (m_maxPlayers == 100) ? 50 : (m_maxPlayers == 50) ? 10 : (m_maxPlayers == 10) ? 2 : 100;
        m_maxPlayersLabel->setString(fmt::format("{}", m_maxPlayers).c_str());
    }
    void onTogglePrivacy(CCObject*) { m_isPublic = !m_isPublic; m_privacyLabel->setString(m_isPublic ? "PUBLIC" : "PRIVATE"); }
    void onConfirmCreate(CCObject*) {
        m_hasCreatedRoom = true;
        if (m_roomNameInput) m_createdRoomTitle = m_roomNameInput->getString();
        this->hideAllViews(); this->rebuildActiveRoomLobby(); m_roomLobbyContainer->setVisible(true);
    }
    void onJoinRoom(CCObject*) { this->hideAllViews(); this->rebuildActiveRoomLobby(); m_roomLobbyContainer->setVisible(true); }
    void onStartMatch(CCObject*) {
        auto lvl = GameLevelManager::sharedState()->getMainLevel(m_selectedLevelID, false);
        CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.5f, PlayLayer::scene(lvl, false, false)));
    }
    void onRoomSettings(CCObject*) { this->hideAllViews(); m_createRoomContainer->setVisible(true); }
    void onScrollDown(CCObject*) {}
    void onBack(CCObject*) {
        if (m_levelPickerContainer->isVisible()) { this->hideAllViews(); m_createRoomContainer->setVisible(true); }
        else if (!m_lobbyContainer->isVisible()) { this->hideAllViews(); m_lobbyContainer->setVisible(true); }
        else { GameManager::sharedState()->fadeInMenuMusic(); CCDirector::sharedDirector()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade); }
    }
    void keyBackClicked() override { this->onBack(nullptr); }

public:
    static VersusLayer* create() {
        auto ret = new VersusLayer();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init()) return false;
        auto btnSpr = CCSprite::create(resolveModResource("MainMenuButton.png").c_str());
        if (!btnSpr || btnSpr->getContentSize().width <= 2.f) {
            btnSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png"); btnSpr->setScale(0.45f);
        } else {
            btnSpr->setScale(48.f / std::max(btnSpr->getContentWidth(), btnSpr->getContentHeight()));
        }
        auto mpBtn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(MyMenuLayer::onMultiplayerBtn));
        mpBtn->setID("multiplayer-button"_spr);
        if (auto bottomMenu = this->getChildByID("bottom-menu")) { bottomMenu->addChild(mpBtn); bottomMenu->updateLayout(); }
        return true;
    }
    void onMultiplayerBtn(CCObject*) {
        FMODAudioEngine::sharedEngine()->playMusic(resolveModResource("MultiplayerMusic.mp3").c_str(), true, 0.5f, 0);
        auto scene = CCScene::create(); scene->addChild(VersusLayer::create());
        CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.5f, PlayLayer::scene(lvl, false)));

    }
};
// END_OF_FILE
