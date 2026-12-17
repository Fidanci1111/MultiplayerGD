#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/web.hpp>
#include <matjson.hpp>

using namespace geode::prelude;

// Replace with your Render/Railway URL once deployed!
static const std::string SERVER_URL = "https://onrender.com";

struct RoomInfo {
    std::string id;
    std::string playerName;
    std::string levelName;
    int levelID;
    int cubeID;
    int color1;
    int color2;
};

static std::vector<RoomInfo> g_localRooms;

static void addStripedBackground(cocos2d::CCLayer* layer) {
    auto winSize = cocos2d::CCDirector::get()->getWinSize();
    std::vector<cocos2d::ccColor4B> stripeColors = {
        {0, 225, 255, 255},
        {0, 175, 255, 255},
        {0, 110, 255, 255},
        {15, 50, 235, 255},
        {75, 20, 240, 255},
        {120, 15, 245, 255},
        {155, 15, 250, 255}
    };
    float stripeHeight = winSize.height / stripeColors.size();
    for (size_t i = 0; i < stripeColors.size(); ++i) {
        auto stripe = cocos2d::CCLayerColor::create(
            stripeColors[i],
            winSize.width,
            stripeHeight + 1.f
        );
        stripe->setPosition({0.f, winSize.height - (i + 1) * stripeHeight});
        layer->addChild(stripe, -2);

        if (i > 0) {
            auto line = cocos2d::CCLayerColor::create({180, 220, 255, 90}, winSize.width, 1.f);
            line->setPosition({0.f, winSize.height - i * stripeHeight});
            layer->addChild(line, -1);
        }
    }
}

// ==========================================
// 1. CREATE ROOM LAYER (Opens when tapping Create)
// ==========================================
class CreateRoomLayer : public cocos2d::CCLayer {
protected:
    int m_selectedLevelID = 1;
    std::string m_selectedLevelName = "Stereo Madness";
    cocos2d::CCLabelBMFont* m_levelLabel = nullptr;
    cocos2d::CCLayerColor* m_loadingOverlay = nullptr;
    TaskHolder<web::WebResponse> m_createListener;

    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = cocos2d::CCDirector::get()->getWinSize();
        addStripedBackground(this);

        auto menu = cocos2d::CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(CreateRoomLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        auto title = cocos2d::CCLabelBMFont::create("Create Room", "bigFont.fnt");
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

        std::string roomTitle = myName + "'s room";
        auto nameLabel = cocos2d::CCLabelBMFont::create(roomTitle.c_str(), "bigFont.fnt");
        nameLabel->setColor({0, 0, 0});
        nameLabel->setScale(0.65f);
        nameLabel->setAnchorPoint({0.f, 0.5f});
        nameLabel->setPosition({102.f, 47.f});
        cardSpr->addChild(nameLabel);

        m_levelLabel = cocos2d::CCLabelBMFont::create("(Level: Stereo Madness)", "bigFont.fnt");
        m_levelLabel->setColor({20, 20, 20});
        m_levelLabel->setScale(0.38f);
        m_levelLabel->setAnchorPoint({0.f, 0.5f});
        m_levelLabel->setPosition({102.f, 21.f});
        cardSpr->addChild(m_levelLabel);

        auto leftSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        auto leftBtn = CCMenuItemSpriteExtra::create(
            leftSpr,
            this,
            menu_selector(CreateRoomLayer::onPrevLevel)
        );
        leftBtn->setPosition({winSize.width / 2.f - 205.f, winSize.height * 0.62f});
        menu->addChild(leftBtn);

        auto rightSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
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
        auto glm = GameLevelManager::get();
        auto level = glm->getMainLevel(m_selectedLevelID, false);
        m_selectedLevelName = level ? std::string(level->m_levelName) : "Stereo Madness";
        if (m_levelLabel) {
            std::string str = "(Level: " + m_selectedLevelName + ")";
            m_levelLabel->setString(str.c_str());
        }
    }

    void onPrevLevel(cocos2d::CCObject* sender) {
        m_selectedLevelID = (m_selectedLevelID <= 1) ? 21 : (m_selectedLevelID - 1);
        this->updateLevelDisplay();
    }

    void onNextLevel(cocos2d::CCObject* sender) {
        m_selectedLevelID = (m_selectedLevelID >= 21) ? 1 : (m_selectedLevelID + 1);
        this->updateLevelDisplay();
    }

    void onConfirmCreate(cocos2d::CCObject* sender) {
        auto winSize = cocos2d::CCDirector::get()->getWinSize();

        if (!m_loadingOverlay) {
            m_loadingOverlay = cocos2d::CCLayerColor::create({0, 0, 0, 175});
            this->addChild(m_loadingOverlay, 50);

            auto circle = LoadingCircle::create();
            circle->setParentLayer(m_loadingOverlay);
            circle->show();

            auto txt = cocos2d::CCLabelBMFont::create("Creating room...", "bigFont.fnt");
            txt->setScale(0.55f);
            txt->setPosition({winSize.width / 2.f, winSize.height / 2.f - 42.f});
            m_loadingOverlay->addChild(txt, 10);
        }
        m_loadingOverlay->setVisible(true);

        auto gm = GameManager::get();
        std::string myName = GJAccountManager::get()->m_username;
        if (myName.empty()) myName = "EsilaGD";

        RoomInfo newRoom;
        newRoom.id = "room-" + std::to_string(std::time(nullptr));
        newRoom.playerName = myName + "'s room";
        newRoom.levelName = m_selectedLevelName;
        newRoom.levelID = m_selectedLevelID;
        newRoom.cubeID = gm->getPlayerFrame();
        newRoom.color1 = gm->getPlayerColor();
        newRoom.color2 = gm->getPlayerColor2();

        g_localRooms.push_back(newRoom);

        matjson::Value body = matjson::makeObject({
            {"id", newRoom.id},
            {"playerName", newRoom.playerName},
            {"levelName", newRoom.levelName},
            {"levelID", newRoom.levelID},
            {"cubeID", newRoom.cubeID},
            {"color1", newRoom.color1},
            {"color2", newRoom.color2}
        });

        auto req = web::WebRequest();
        req.bodyJSON(body);
        int levelIDToOpen = newRoom.levelID;

        m_createListener.spawn(
            req.post(SERVER_URL + "/create"),
            [this, levelIDToOpen](web::WebResponse res) {
                if (m_loadingOverlay) m_loadingOverlay->setVisible(false);

                auto level = GameLevelManager::get()->getMainLevel(levelIDToOpen, false);
                if (level) {
                    GameManager::get()->playMenuMusic();
                    auto scene = LevelInfoLayer::scene(level, false);
                    cocos2d::CCDirector::get()->replaceScene(scene);
                }
            }
        );
    }

    void onBack(cocos2d::CCObject* sender) {
        cocos2d::CCDirector::get()->popScene();
    }

public:
    static CreateRoomLayer* create() {
        auto ret = new CreateRoomLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// ==========================================
// 2. ROOM BROWSER LAYER (Opens when tapping Play)
// ==========================================
class RoomBrowserLayer : public cocos2d::CCLayer {
protected:
    geode::ScrollLayer* m_scroll = nullptr;
    cocos2d::CCNode* m_emptyStateNode = nullptr;
    cocos2d::CCLayerColor* m_loadingOverlay = nullptr;
    cocos2d::CCLabelBMFont* m_loadingText = nullptr;
    LoadingCircle* m_loadingCircle = nullptr;
    std::vector<RoomInfo> m_rooms;
    TaskHolder<web::WebResponse> m_listener;
    TaskHolder<web::WebResponse> m_joinListener;
    bool m_isJoining = false;

    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = cocos2d::CCDirector::get()->getWinSize();
        addStripedBackground(this);

        auto menu = cocos2d::CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu, 10);

        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
