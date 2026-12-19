#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/web.hpp>
#include <matjson.hpp>
#include <algorithm>
#include <ctime>

using namespace geode::prelude;

static const std::string SERVER_URL = "https://onrender.com";

struct RoomInfo {
    std::string id;
    std::string playerName;
    std::string levelName;
    int levelID = 1;
    int cubeID = 1;
    int color1 = 0;
    int color2 = 3;
};

static std::vector<RoomInfo> g_localRooms;

static void addStripedBackground(CCLayer* layer) {
    auto winSize = CCDirector::get()->getWinSize();
    std::vector<ccColor4B> stripeColors = {
        {0, 225, 255, 255}, {0, 175, 255, 255}, {0, 110, 255, 255},
        {15, 50, 235, 255}, {75, 20, 240, 255}, {120, 15, 245, 255},
        {155, 15, 250, 255}
    };
    float stripeHeight = winSize.height / stripeColors.size();
    for (size_t i = 0; i < stripeColors.size(); ++i) {
        auto stripe = CCLayerColor::create(stripeColors[i], winSize.width, stripeHeight + 1.f);
        stripe->setPosition({0.f, winSize.height - (i + 1) * stripeHeight});
        layer->addChild(stripe, -2);
        if (i > 0) {
            auto line = CCLayerColor::create({180, 220, 255, 90}, winSize.width, 1.f);
            line->setPosition({0.f, winSize.height - i * stripeHeight});
            layer->addChild(line, -1);
        }
    }
}

class CreateRoomLayer : public CCLayer {
protected:
    int m_selectedLevelID = 1;
    std::string m_selectedLevelName = "Stereo Madness";
    CCLabelBMFont* m_levelLabel = nullptr;
    CCLayerColor* m_loadingOverlay = nullptr;
    TaskHolder<web::WebResponse> m_createListener;

    bool init() override {
        if (!CCLayer::init()) return false;
        auto winSize = CCDirector::get()->getWinSize();
        addStripedBackground(this);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(CreateRoomLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        auto title = CCLabelBMFont::create("Create Room", "bigFont.fnt");
        title->setScale(0.8f);
        title->setPosition({winSize.width / 2.f, winSize.height - 35.f});
        this->addChild(title, 5);

        auto gm = GameManager::get();
        std::string myName = GJAccountManager::get()->m_username;
        if (myName.empty()) myName = "EsilaGD";

        auto cardSpr = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        cardSpr->setColor({245, 245, 245});
        cardSpr->setContentSize({350.f, 74.f});
        cardSpr->setPosition({winSize.width / 2.f, winSize.height * 0.62f});
        this->addChild(cardSpr, 4);

        auto playerIcon = SimplePlayer::create(gm->getPlayerFrame());
        playerIcon->setColor(gm->colorForIdx(gm->getPlayerColor()));
        playerIcon->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
        playerIcon->setScale(1.45f);
        playerIcon->setPosition({44.f, 37.f});
        cardSpr->addChild(playerIcon);

        auto nameLabel = CCLabelBMFont::create((myName + "'s room").c_str(), "bigFont.fnt");
        nameLabel->setColor({0, 0, 0});
        nameLabel->setScale(0.65f);
        nameLabel->setAnchorPoint({0.f, 0.5f});
        nameLabel->setPosition({102.f, 47.f});
        cardSpr->addChild(nameLabel);

        m_levelLabel = CCLabelBMFont::create("(Level: Stereo Madness)", "bigFont.fnt");
        m_levelLabel->setColor({20, 20, 20});
        m_levelLabel->setScale(0.38f);
        m_levelLabel->setAnchorPoint({0.f, 0.5f});
        m_levelLabel->setPosition({102.f, 21.f});
        cardSpr->addChild(m_levelLabel);

        auto leftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        auto leftBtn = CCMenuItemSpriteExtra::create(
            leftSpr,
            this,
            menu_selector(CreateRoomLayer::onPrevLevel)
        );
        leftBtn->setPosition({winSize.width / 2.f - 205.f, winSize.height * 0.62f});
        menu->addChild(leftBtn);

        auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        rightSpr->setFlipX(true);
        auto rightBtn = CCMenuItemSpriteExtra::create(
            rightSpr,
            this,
            menu_selector(CreateRoomLayer::onNextLevel)
        );
        rightBtn->setPosition({winSize.width / 2.f + 205.f, winSize.height * 0.62f});
        menu->addChild(rightBtn);

        auto startSpr = ButtonSprite::create("Create Room", "bigFont.fnt", "GJ_button_01.png", 0.85f);
        auto startBtn = CCMenuItemSpriteExtra::create(
            startSpr,
            this,
            menu_selector(CreateRoomLayer::onConfirmCreate)
        );
        startBtn->setPosition({winSize.width / 2.f, winSize.height * 0.26f});
        menu->addChild(startBtn);
        return true;
    }

    void updateLevelDisplay() {
        auto level = GameLevelManager::get()->getMainLevel(m_selectedLevelID, false);
        m_selectedLevelName = level ? std::string(level->m_levelName) : "Stereo Madness";
        if (m_levelLabel) m_levelLabel->setString(("(Level: " + m_selectedLevelName + ")").c_str());
    }

    void onPrevLevel(CCObject*) {
        m_selectedLevelID = (m_selectedLevelID <= 1) ? 21 : (m_selectedLevelID - 1);
        this->updateLevelDisplay();
    }

    void onNextLevel(CCObject*) {
        m_selectedLevelID = (m_selectedLevelID >= 21) ? 1 : (m_selectedLevelID + 1);
        this->updateLevelDisplay();
    }

    void onConfirmCreate(CCObject*) {
        auto winSize = CCDirector::get()->getWinSize();
        if (!m_loadingOverlay) {
            m_loadingOverlay = CCLayerColor::create({0, 0, 0, 175});
            this->addChild(m_loadingOverlay, 50);
            auto circle = LoadingCircle::create();
            circle->setParentLayer(m_loadingOverlay);
            circle->show();
            auto txt = CCLabelBMFont::create("Creating room...", "bigFont.fnt");
            txt->setScale(0.55f);
            txt->setPosition({winSize.width / 2.f, winSize.height / 2.f - 42.f});
            m_loadingOverlay->addChild(txt, 10);
        }
        m_loadingOverlay->setVisible(true);

        auto gm = GameManager::get();
        std::string myName = GJAccountManager::get()->m_username;
        if (myName.empty()) myName = "EsilaGD";

        RoomInfo newRoom{
            "room-" + std::to_string(std::time(nullptr)),
            myName + "'s room", m_selectedLevelName, m_selectedLevelID,
            gm->getPlayerFrame(), gm->getPlayerColor(), gm->getPlayerColor2()
        };
        g_localRooms.push_back(newRoom);

        auto req = web::WebRequest();
        req.bodyJSON(matjson::makeObject({
            {"id", newRoom.id}, {"playerName", newRoom.player
