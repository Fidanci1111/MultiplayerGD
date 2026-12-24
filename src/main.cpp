        auto gearBtn = CCMenuItemSpriteExtra::create(gearSpr, this, menu_selector(VersusLayer::onRoomSettings));
        gearBtn->setPosition({s.width - 30.f, s.height * 0.38f}); menu->addChild(gearBtn);

        auto cancelSpr = ButtonSprite::create("Cancel Room", 110, true, "bigFont.fnt", "GJ_button_06.png", 28.f, 0.55f);
        auto cancelBtn = CCMenuItemSpriteExtra::create(cancelSpr, this, menu_selector(VersusLayer::onCancelRoom));
        cancelBtn->setPosition({s.width * 0.46f, s.height * 0.16f}); menu->addChild(cancelBtn);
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
    void onCreate(CCObject*) { m_createErrorLabel->setVisible(false); this->hideAllViews(); m_createRoomContainer->setVisible(true); }
    void onOpenLevelPicker(CCObject*) { m_createErrorLabel->setVisible(false); this->hideAllViews(); m_levelPage = 0; this->rebuildLevelPickerPage(); m_levelPickerContainer->setVisible(true); }
    void onNextLevelPage(CCObject*) { m_levelPage = (m_levelPage + 1) % 5; this->rebuildLevelPickerPage(); }
    void onSelectLevel(CCObject* sender) {
        m_selectedLevelID = sender->getTag();
        m_hasChosenLevel = true;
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
        std::string enteredName = m_roomNameInput ? m_roomNameInput->getString() : "";
        bool nameEmpty = enteredName.empty();

        if (nameEmpty && !m_hasChosenLevel) {
            m_createErrorLabel->setString("Error: You din't enter room name and choosed level.");
            m_createErrorLabel->setVisible(true);
            return;
        }
        if (nameEmpty) {
            m_createErrorLabel->setString("Error: You din't enter room name.");
            m_createErrorLabel->setVisible(true);
            return;
        }
        if (!m_hasChosenLevel) {
            m_createErrorLabel->setString("Error: You din't choose level.");
            m_createErrorLabel->setVisible(true);
            return;
        }

        m_createErrorLabel->setVisible(false);
        m_hasCreatedRoom = true;
        m_createdRoomTitle = enteredName;
        this->hideAllViews(); this->rebuildActiveRoomLobby(); m_roomLobbyContainer->setVisible(true);
    }

    void onCancelRoom(CCObject*) {
        m_hasCreatedRoom = false;
        m_hasChosenLevel = false;
        m_createdRoomTitle = "";
        if (m_roomNameInput) m_roomNameInput->setString("");
        if (m_chooseLevelLabel) m_chooseLevelLabel->setString("CHOOSE LEVEL");
        this->hideAllViews();
        m_lobbyContainer->setVisible(true);
    }

    void onJoinRoom(CCObject*) { this->hideAllViews(); this->rebuildActiveRoomLobby(); m_roomLobbyContainer->setVisible(true); }
    void onStartMatch(CCObject*) {
        auto lvl = GameLevelManager::sharedState()->getMainLevel(m_selectedLevelID, false);
        CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.5f, PlayLayer::scene(lvl, false)));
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
        CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.5f, scene));
    }
};
// END_OF_FILE
