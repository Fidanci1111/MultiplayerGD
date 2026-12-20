#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

CCSprite* createSafeSprite(const char* sprName, const char* fallbackFrame) {
    auto spr = CCSprite::create(sprName);
    if (!spr || spr->getContentSize().width == 0) {
        spr = CCSprite::createWithSpriteFrameName(fallbackFrame);
    }
    return spr;
}

class EsilaRoomBrowserLayer : public CCLayer {
protected:
    LoadingCircle* m_loadingCircle = nullptr;
    CCNode* m_cardsContainer = nullptr;

    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto bg = createSafeSprite("MultiplayerBG.png"_spr, "GJ_gradientBG.png");
        bg->setPosition(winSize / 2);
        bg->setScaleX(winSize.width / bg->getContentSize().width);
        bg->setScaleY(winSize.height / bg->getContentSize().height);
        bg->setZOrder(-10);
        this->addChild(bg);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr, this, menu_selector(EsilaRoomBrowserLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        m_loadingCircle = LoadingCircle::create();
        m_loadingCircle->setParentLayer(this);
        m_loadingCircle->show();

        m_cardsContainer = CCNode::create();
        m_cardsContainer->setVisible(false);
        this->addChild(m_cardsContainer);

        this->addRoomCard("Player's room", "stereo madness", 1, winSize.height * 0.65f);
        this->addRoomCard("Player's room", "stereo madness", 1, winSize.height * 0.40f);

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

        auto card = CCScale9Sprite::create("GJ_square01.png");
        card->setContentSize({340.f, 65.f});
        card->setColor({255, 255, 255});
        card->setPosition({winSize.width / 2, yPos});
        m_cardsContainer->addChild(card);

        auto playerIcon = SimplePlayer::create(iconID);
        auto gm = GameManager::sharedState();
        playerIcon->setColor(gm->colorForIdx(gm->getPlayerColor()));
        playerIcon->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
        playerIcon->setScale(1.1f);
        playerIcon->setPosition({42.f, 32.5f});
        card->addChild(playerIcon);

        auto titleLabel = CCLabelBMFont::create(roomName.c_str(), "bigFont.fnt");
        titleLabel->setColor({0, 0, 0});
        titleLabel->setScale(0.55f);
        titleLabel->setAnchorPoint({0.f, 0.5f});
        titleLabel->setPosition({85.f, 42.f});
        card->addChild(titleLabel);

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

class EsilaMultiplayerLayer : public CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        FMODAudioEngine::sharedEngine()->playMusic("MultiplayerMusic.mp3"_spr, true, 0.5f, 0);

        auto bg = createSafeSprite("MultiplayerBG.png"_spr, "GJ_gradientBG.png");
        bg->setPosition(winSize / 2);
        bg->setScaleX(winSize.width / bg->getContentSize().width);
        bg->setScaleY(winSize.height / bg->getContentSize().height);
        bg->setZOrder(-10);
        this->addChild(bg);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr, this, menu_selector(EsilaMultiplayerLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        auto playSpr = createSafeSprite("Playbutton.png"_spr, "GJ_playBtn2_001.png");
        auto playBtn = CCMenuItemSpriteExtra::create(
            playSpr, this, menu_selector(EsilaMultiplayerLayer::onPlay)
        );
        playBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.62f});
        menu->addChild(playBtn);

        auto createSpr = createSafeSprite("Createbutton.png"_spr, "GJ_createBtn_001.png");
        auto createBtn = CCMenuItemSpriteExtra::create(
            createSpr, this, menu_selector(EsilaMultiplayerLayer::onCreate)
        );
        createBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.28f});
        menu->addChild(createBtn);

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
            CCTransitionFade::create(0.5f, EsilaCreateRoomLayer::scene())
        );
    }

    void onBack(CCObject*) {
        GameManager::sharedState()->playMenuMusic();
        CCDirector::sharedDirector()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade);
    }

    void keyBackClicked() override {
        this->onBack(nullptr);
    }

public:
    static EsilaMultiplayerLayer* create() {
        auto ret = new EsilaMultiplayerLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(EsilaMultiplayerLayer::create());
        return scene;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto bottomMenu = this->getChildByID("bottom-menu");
        if (bottomMenu) {
            auto btnSpr = createSafeSprite("MainMenuButton.png"_spr, "GJ_versusBtn_001.png");
            float targetSize = 55.f;
            if (btnSpr->getContentSize().height > 0) {
                btnSpr->setScale(targetSize / btnSpr->getContentSize().height);
            }

            auto mpBtn = CCMenuItemSpriteExtra::create(
                btnSpr, this, menu_selector(MyMenuLayer::onMultiplayer)
            );
            mpBtn->setID("multiplayer-button"_spr);

            bottomMenu->addChild(mpBtn);
            bottomMenu->updateLayout();
        }

        return true;
    }

    void onMultiplayer(CCObject*) {
        CCDirector::sharedDirector()->pushScene(
            CCTransitionFade::create(0.5f, EsilaMultiplayerLayer::scene())
        );
    }
};
