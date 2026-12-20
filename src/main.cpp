#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// Helper to create a clean fallback if a custom PNG fails to load
CCSprite* createSafeSprite(const char* sprName, const char* fallbackFrame) {
    auto spr = CCSprite::create(sprName);
    if (!spr || spr->getContentSize().width == 0) {
        spr = CCSprite::createWithSpriteFrameName(fallbackFrame);
    }
    return spr;
}

// ============================================================================
// 1. ROOM BROWSER LAYER (Matches your Room Card & Loading Mockup)
// ============================================================================
class EsilaRoomBrowserLayer : public CCLayer {
protected:
    LoadingCircle* m_loadingCircle = nullptr;
    CCNode* m_cardsContainer = nullptr;

    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Background (Uses your MultiplayerBG.png, scaled to fill screen)
        auto bg = createSafeSprite("MultiplayerBG.png"_spr, "GJ_gradientBG.png");
        bg->setPosition(winSize / 2);
        bg->setScaleX(winSize.width / bg->getContentSize().width);
        bg->setScaleY(winSize.height / bg->getContentSize().height);
        bg->setZOrder(-10);
        this->addChild(bg);

        // Top-Left Back Arrow
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr, this, menu_selector(EsilaRoomBrowserLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // Loading Circle (Shown briefly while loading rooms)
        m_loadingCircle = LoadingCircle::create();
        m_loadingCircle->setParentLayer(this);
        m_loadingCircle->show();

        // Container for room cards
        m_cardsContainer = CCNode::create();
        m_cardsContainer->setVisible(false);
        this->addChild(m_cardsContainer);

        // Build sample room cards matching your mockup
        this->addRoomCard("Player's room", "stereo madness", 1, winSize.height * 0.65f);
        this->addRoomCard("Player's room", "stereo madness", 1, winSize.height * 0.40f);

        // Simulate loading delay of 0.8s before showing rooms
        this->runAction(CCSequence::create(
            CCDelayTime::create(0.8f),
            CCCallFunc::create(this, callfunc_selector(EsilaRoomBrowserLayer::onRoomsLoaded)),
            nullptr
        ));

        this->setKeypadEnabled(true);
        return true;
    }

    void addRoomCard(const std::string& roomName, const std::string& levelName, int iconID, float yPos) {
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // White rounded card background
        auto card = CCScale9Sprite::create("GJ_square01.png");
        card->setContentSize({340.f, 65.f});
        card->setColor({255, 255, 255});
        card->setPosition({winSize.width / 2, yPos});
        m_cardsContainer->addChild(card);

        // Player Cube Icon on the left
        auto playerIcon = SimplePlayer::create(iconID);
        auto gm = GameManager::sharedState();
        playerIcon->setColor(gm->colorForIdx(gm->getPlayerColor()));
        playerIcon->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
        playerIcon->setScale(1.1f);
        playerIcon->setPosition({42.f, 32.5f});
        card->addChild(playerIcon);

        // Room Title ("Player's room")
        auto titleLabel = CCLabelBMFont::create(roomName.c_str(), "bigFont.fnt");
        titleLabel->setColor({0, 0, 0});
        titleLabel->setScale(0.55f);
        titleLabel->setAnchorPoint({0.f, 0.5f});
        titleLabel->setPosition({85.f, 42.f});
        card->addChild(titleLabel);

        // Level Subtitle ("(Level: stereo madness)")
        std::string subText = "(Level: " + levelName + ")";
        auto levelLabel = CCLabelBMFont::create(subText.c_str(), "chatFont.fnt");
        levelLabel->setColor({30, 30, 30});
        levelLabel->setScale(0.75f);
        levelLabel->setAnchorPoint({0.f, 0.5f});
        levelLabel->setPosition({85.f, 20.f});
        card->addChild(levelLabel);
    }

    void onRoomsLoaded() {
        if (m_loadingCircle) {
            m_loadingCircle->fadeAndRemove();
            m_loadingCircle = nullptr;
        }
        m_cardsContainer->setVisible(true);
    }

    void onBack(CCObject*) {
        CCDirector::sharedDirector()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade);
    }

    void keyBackClicked() override {
        this->onBack(nullptr);
    }

public:
    static EsilaRoomBrowserLayer* create() {
        auto ret = new EsilaRoomBrowserLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(EsilaRoomBrowserLayer::create());
        return scene;
    }
};

// ============================================================================
// 2. CREATE ROOM LAYER
// ============================================================================
class EsilaCreateRoomLayer : public CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto bg = createSafeSprite("MultiplayerBG.png"_spr, "GJ_gradientBG.png");
        bg->setPosition(winSize / 2);
        bg->setScaleX(winSize.width / bg->getContentSize().width);
        bg->setScaleY(winSize.height / bg->getContentSize().height);
        bg->setZOrder(-10);
        this->addChild(bg);

        auto title = CCLabelBMFont::create("CREATE ROOM", "goldFont.fnt");
        title->setPosition({winSize.width / 2, winSize.height - 40.f});
        this->addChild(title);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        auto backBtnSpr = ButtonSprite::create("BACK", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto backBtn = CCMenuItemSpriteExtra::create(
            backBtnSpr, this, menu_selector(EsilaCreateRoomLayer::onBack)
        );
        backBtn->setPosition({winSize.width / 2, 45.f});
        menu->addChild(backBtn);

        this->setKeypadEnabled(true);
        return true;
    }

    void onBack(CCObject*) {
        CCDirector::sharedDirector()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade);
    }

    void keyBackClicked() override {
        this->onBack(nullptr);
    }

public:
    static EsilaCreateRoomLayer* create() {
        auto ret = new EsilaCreateRoomLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(EsilaCreateRoomLayer::create());
        return scene;
    }
};

// ============================================================================
// 3. MAIN MULTIPLAYER LAYER (Matches your Play / Create + Globe Mockup)
// ============================================================================
class EsilaMultiplayerLayer : public CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Play your custom MultiplayerMusic.mp3
        FMODAudioEngine::sharedEngine()->playMusic("MultiplayerMusic.mp3"_spr, true, 0.5f, 0);

        // Background (Uses your MultiplayerBG.png)
        auto bg = createSafeSprite("MultiplayerBG.png"_spr, "GJ_gradientBG.png");
        bg->setPosition(winSize / 2);
        bg->setScaleX(winSize.width / bg->getContentSize().width);
        bg->setScaleY(winSize.height / bg->getContentSize().height);
        bg->setZOrder(-10);
        this->addChild(bg);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        // Top-Left Green Back Arrow
        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr, this, menu_selector(EsilaMultiplayerLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // Left Side: "Play" Custom Button
        auto playSpr = createSafeSprite("Playbutton.png"_spr, "GJ_playBtn2_001.png");
        auto playBtn = CCMenuItemSpriteExtra::create(
            playSpr, this, menu_selector(EsilaMultiplayerLayer::onPlay)
        );
        playBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.62f});
        menu->addChild(playBtn);

        // Left Side: "Create" Custom Button
        auto createSpr = createSafeSprite("Createbutton.png"_spr, "GJ_createBtn_001.png");
        auto createBtn = CCMenuItemSpriteExtra::create(
            createSpr, this, menu_selector(EsilaMultiplayerLayer::onCreate)
        );
        createBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.28f});
        menu->addChild(createBtn);

        // Right Side: Large Versus/Globe Icon
        auto globeSpr = CCSprite::createWithSpriteFrameName("GJ_versusBtn_001.png");
        if (globeSpr) {
            globeSpr->setScale(1.8f);
            globeSpr->setPosition({winSize.width * 0.76f, winSize.height * 0.5f});
            this->addChild(globeSpr);
        }

        this->setKeypadEnabled(true);
        return true;
    }

    void onPlay(CCObject*) {
        CCDirector::sharedDirector()->pushScene(
            CCTransitionFade::create(0.5f, EsilaRoomBrowserLayer::scene())
        );
    }

    void onCreate(CCObject*) {
        CCDirector::sharedDirector()->pushScene(
