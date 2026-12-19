Fair call—that one is 100% on me. CCMenuItemSpriteExtra does not have a setCallback(...) method in Geode (that's why Clang flagged every single one of those calls).
In Geode, the standard way to bind a lambda/callback to a CCMenuItemSpriteExtra is CCMenuItemExt::create or menu_selector on a real member function (with a CCObject* parameter). Since you already know menu_selector works in your earlier build when the syntax around it is valid, using proper CCObject* member handlers—or CCMenuItemSpriteExtra::create(spr, this, menu_selector(...))—fixes all 12 errors cleanly.
Here is the full src/main.cpp with setCallback completely removed and replaced by real member handlers:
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
        auto backBtn = CCMenuItemSpriteExtra::create(backSpr, this, menu_selector(CreateRoomLayer::onBack));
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
        auto leftBtn = CCMenuItemSpriteExtra::create(leftSpr, this, menu_selector(CreateRoomLayer::onPrevLevel));
        leftBtn->setPosition({winSize.width / 2.f - 205.f, winSize.height * 0.62f});
        menu->addChild(leftBtn);

        auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        rightSpr->setFlipX(true);
        auto rightBtn = CCMenuItemSpriteExtra::create(rightSpr, this, menu_selector(CreateRoomLayer::onNextLevel));
        rightBtn->setPosition({winSize.width / 2.f + 205.f, winSize.height * 0.62f});
        menu->addChild(rightBtn);

        auto startSpr = ButtonSprite::create("Create Room", "bigFont.fnt", "GJ_button_01.png", 0.85f);
        auto startBtn = CCMenuItemSpriteExtra::create(startSpr, this, menu_selector(CreateRoomLayer::onConfirmCreate));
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

    void onBack(CCObject*) {
        CCDirector::get()->popScene();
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

        matjson::Value body = matjson::Value::object();
        body["id"] = newRoom.id;
        body["playerName"] = newRoom.playerName;
        body["levelName"] = newRoom.levelName;
        body["levelID"] = newRoom.levelID;
        body["cubeID"] = newRoom.cubeID;
        body["color1"] = newRoom.color1;
        body["color2"] = newRoom.color2;

        auto req = web::WebRequest();
        req.bodyJSON(body);
        int levelIDToOpen = newRoom.levelID;

        m_createListener.spawn(req.post(SERVER_URL + "/create"), [this, levelIDToOpen](web::WebResponse) {
            if (m_loadingOverlay) m_loadingOverlay->setVisible(false);
            if (auto level = GameLevelManager::get()->getMainLevel(levelIDToOpen, false)) {
                GameManager::get()->playMenuMusic();
                CCDirector::get()->replaceScene(LevelInfoLayer::scene(level, false));
            }
        });
    }

public:
    static CreateRoomLayer* create() {
        auto ret = new CreateRoomLayer();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(create());
        return scene;
    }
};

class RoomBrowserLayer : public CCLayer {
protected:
    ScrollLayer* m_scroll = nullptr;
    CCNode* m_emptyStateNode = nullptr;
    CCLayerColor* m_loadingOverlay = nullptr;
    CCLabelBMFont* m_loadingText = nullptr;
    std::vector<RoomInfo> m_rooms;
    TaskHolder<web::WebResponse> m_listener;
    bool m_isJoining = false;

    bool init() override {
        if (!CCLayer::init()) return false;
        auto winSize = CCDirector::get()->getWinSize();
        addStripedBackground(this);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(backSpr, this, menu_selector(RoomBrowserLayer::onBack));
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        m_scroll = ScrollLayer::create({370.f, 195.f});
        m_scroll->setPosition({(winSize.width - 370.f) / 2.f, winSize.height * 0.25f});
        this->addChild(m_scroll, 3);

        m_emptyStateNode = CCNode::create();
        m_emptyStateNode->setVisible(false);
        this->addChild(m_emptyStateNode, 4);

        auto emptyLabel = CCLabelBMFont::create(
            "NO ROOMS WERE CREATED\nOR YOU HAVE NO INTERNET",
            "bigFont.fnt"
        );
        emptyLabel->setAlignment(kCCTextAlignmentCenter);
        emptyLabel->setScale(0.58f);
        emptyLabel->setPosition({winSize.width / 2.f, winSize.height * 0.5f});
        m_emptyStateNode->addChild(emptyLabel);

        if (auto downSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png")) {
            downSpr->setRotation(-90.f);
            downSpr->setColor({0, 215, 255});
            downSpr->setScale(0.85f);

            auto scrollDownBtn = CCMenuItemSpriteExtra::create(downSpr, this, menu_selector(RoomBrowserLayer::onScrollDown));
            scrollDownBtn->setPosition({winSize.width / 2.f, winSize.height * 0.14f});
            menu->addChild(scrollDownBtn);
        }

        auto refreshSpr = CCSprite::createWithSpriteFrameName("GJ_updateBtn_001.png");
        auto refreshBtn = CCMenuItemSpriteExtra::create(refreshSpr, this, menu_selector(RoomBrowserLayer::onRefresh));
        refreshBtn->setPosition({winSize.width - 35.f, winSize.height - 35.f});
        menu->addChild(refreshBtn);

        m_loadingOverlay = CCLayerColor::create({0, 0, 0, 150});
        m_loadingOverlay->setVisible(false);
        this->addChild(m_loadingOverlay, 50);

        auto circle = LoadingCircle::create();
        circle->setParentLayer(m_loadingOverlay);
        circle->show();

        m_loadingText = CCLabelBMFont::create("LOADING...", "bigFont.fnt");
        m_loadingText->setScale(0.6f);
        m_loadingText->setPosition({winSize.width / 2.f, winSize.height / 2.f - 45.f});
        m_loadingOverlay->addChild(m_loadingText, 10);

        this->fetchRooms();
        return true;
    }

    void fetchRooms() {
        if (m_loadingOverlay) {
            m_loadingText->setString("LOADING...");
            m_loadingOverlay->setVisible(true);
        }

        auto req = web::WebRequest();
        m_listener.spawn(req.get(SERVER_URL + "/rooms"), [this](web::WebResponse res) {
            if (m_loadingOverlay) m_loadingOverlay->setVisible(false);

            m_rooms.clear();

            auto getStringField = [](matjson::Value const& obj, char const* key, std::string const& fallback) -> std::string {
                if (!obj.contains(key)) return fallback;
                auto val = obj[key];
                if (val.isString()) {
                    if (auto s = val.asString(); s.isOk()) return s.unwrap();
                }
                return fallback;
            };

            auto getIntField = [](matjson::Value const& obj, char const* key, int fallback) -> int {
                if (!obj.contains(key)) return fallback;
                auto val = obj[key];
                if (val.isNumber()) {
                    if (auto n = val.asInt(); n.isOk()) return static_cast<int>(n.unwrap());
                }
                return fallback;
            };

            if (res.ok()) {
                if (auto jsonRes = res.json(); jsonRes.isOk()) {
                    auto json = jsonRes.unwrap();
                    if (json.isArray()) {
                        if (auto arrRes = json.asArray(); arrRes.isOk()) {
                            for (auto const& item : arrRes.unwrap()) {
                                RoomInfo room;
                                room.id = getStringField(item, "id", "");
                                room.playerName = getStringField(item, "playerName", "Player's room");
                                room.levelName = getStringField(item, "levelName", "Stereo Madness");
                                room.levelID = getIntField(item, "levelID", 1);
                                room.cubeID = getIntField(item, "cubeID", 1);
                                room.color1 = getIntField(item, "color1", 0);
                                room.color2 = getIntField(item, "color2", 3);
                                if (!room.id.empty()) {
                                    m_rooms.push_back(room);
                                }
                            }
                        }
                    }
                }
            }

            for (auto const& localRoom : g_localRooms) {
                auto it = std::find_if(m_rooms.begin(), m_rooms.end(), [&](RoomInfo const& r) {
                    return r.id == localRoom.id;
                });
                if (it == m_rooms.end()) {
                    m_rooms.push_back(localRoom);
                }
            }

            this->rebuildRoomList();
        });
    }

    void rebuildRoomList() {
        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();

        if (m_rooms.empty()) {
            if (m_scroll) m_scroll->setVisible(false);
            if (m_emptyStateNode) m_emptyStateNode->setVisible(true);
            content->setContentSize({370.f, 195.f});
            return;
        }

        if (m_scroll) m_scroll->setVisible(true);
        if (m_emptyStateNode) m_emptyStateNode->setVisible(false);

        const float cardHeight = 76.f;
        const float spacing = 8.f;
        float totalHeight = std::max(195.f, m_rooms.size() * (cardHeight + spacing));
        content->setContentSize({370.f, totalHeight});

        auto gm = GameManager::get();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        content->addChild(menu, 5);

        for (size_t i = 0; i < m_rooms.size(); ++i) {
            auto const& room = m_rooms[i];
            float y = totalHeight - (i + 0.5f) * (cardHeight + spacing);

            auto card = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
            card->setColor({235, 240, 255});
            card->setContentSize({350.f, cardHeight});
            card->setPosition({185.f, y});
            content->addChild(card, 1);

            auto icon = SimplePlayer::create(room.cubeID);
            icon->setColor(gm->colorForIdx(room.color1));
            icon->setSecondColor(gm->colorForIdx(room.color2));
            icon->setScale(1.15f);
            icon->setPosition({38.f, y});
            content->addChild(icon, 2);

            auto title = CCLabelBMFont::create(room.playerName.c_str(), "bigFont.fnt");
            title->setColor({0, 0, 0});
            title->setScale(0.55f);
            title->setAnchorPoint({0.f, 0.5f});
            title->setPosition({78.f, y + 12.f});
            content->addChild(title, 2);

            auto sub = CCLabelBMFont::create(("(Level: " + room.levelName + ")").c_str(), "bigFont.fnt");
            sub->setColor({35, 35, 35});
            sub->setScale(0.35f);
            sub->setAnchorPoint({0.f, 0.5f});
            sub->setPosition({78.f, y - 12.f});
            content->addChild(sub, 2);

            auto joinSpr = ButtonSprite::create("Join", "bigFont.fnt", "GJ_button_01.png", 0.7f);
            auto joinBtn = CCMenuItemSpriteExtra::create(joinSpr, this, menu_selector(RoomBrowserLayer::onJoinRoom));
            joinBtn->setTag(static_cast<int>(i));
            joinBtn->setPosition({315.f, y});
            menu->addChild(joinBtn);
        }

        m_scroll->moveToTop();
    }

    void onJoinRoom(CCObject* sender) {
        if (m_isJoining) return;
        auto btn = static_cast<CCMenuItemSpriteExtra*>(sender);
        size_t idx = static_cast<size_t>(btn->getTag());
        if (idx >= m_rooms.size()) return;

        m_isJoining = true;
        int levelID = m_rooms[idx].levelID;

        if (auto level = GameLevelManager::get()->getMainLevel(levelID, false)) {
            GameManager::get()->playMenuMusic();
            CCDirector::get()->replaceScene(LevelInfoLayer::scene(level, false));
        }
        m_isJoining = false;
    }

    void onScrollDown(CCObject*) {
        if (!m_scroll) return;
        float curY = m_scroll->m_contentLayer->getPositionY();
        m_scroll->m_contentLayer->setPositionY(curY - 84.f);
    }

    void onRefresh(CCObject*) {
        this->fetchRooms();
    }

    void onBack(CCObject*) {
        CCDirector::get()->popScene();
    }

public:
    static RoomBrowserLayer* create() {
        auto ret = new RoomBrowserLayer();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(create());
        return scene;
    }
};

class MultiplayerHubLayer : public CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;
        auto winSize = CCDirector::get()->getWinSize();
        addStripedBackground(this);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(backSpr, this, menu_selector(MultiplayerHubLayer::onBack));
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        auto playSpr = ButtonSprite::create("Play", "bigFont.fnt", "GJ_button_01.png", 1.0f);
        auto playBtn = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(MultiplayerHubLayer::onPlay));
        playBtn->setPosition({winSize.width * 0.32f, winSize.height * 0.52f});
        menu->addChild(playBtn);

        auto createSpr = ButtonSprite::create("Create", "bigFont.fnt", "GJ_button_02.png", 1.0f);
        auto createBtn = CCMenuItemSpriteExtra::create(createSpr, this, menu_selector(MultiplayerHubLayer::onCreate));
        createBtn->setPosition({winSize.width * 0.68f, winSize.height * 0.52f});
        menu->addChild(createBtn);

        return true;
    }

    void onPlay(CCObject*) {
        CCDirector::get()->pushScene(CCTransitionFade::create(0.35f, RoomBrowserLayer::scene()));
    }

    void onCreate(CCObject*) {
        CCDirector::get()->pushScene(CCTransitionFade::create(0.35f, CreateRoomLayer::scene()));
    }

    void onBack(CCObject*) {
        CCDirector::get()->popScene();
    }

public:
    static MultiplayerHubLayer* create() {
        auto ret = new MultiplayerHubLayer();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(create());
        return scene;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto spr = ButtonSprite::create("MULTIPLAYER", "bigFont.fnt", "GJ_button_01.png", 0.65f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MyMenuLayer::onMultiplayer));
        btn->setID("multiplayer-btn"_spr);

        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onMultiplayer(CCObject*) {
        CCDirector::get()->pushScene(CCTransitionFade::create(0.35f, MultiplayerHubLayer::scene()));
    }
};

