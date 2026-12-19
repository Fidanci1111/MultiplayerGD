
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/web.hpp>
#include <matjson.hpp>
#include <string>
#include <vector>
#include <ctime>

using namespace geode::prelude;

// IMPORTANT: Replace with your actual Render server URL.
static const std::string SERVER_URL = "https://YOUR-SERVER.onrender.com";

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
    auto size = CCDirector::get()->getWinSize();

    std::vector<ccColor4B> colors = {
        {0, 225, 255, 255},
        {0, 175, 255, 255},
        {0, 110, 255, 255},
        {15, 50, 235, 255},
        {75, 20, 240, 255},
        {120, 15, 245, 255},
        {155, 15, 250, 255}
    };

    float height = size.height / colors.size();

    for (size_t i = 0; i < colors.size(); ++i) {
        auto stripe = CCLayerColor::create(
            colors[i], size.width, height + 1.f
        );

        stripe->setPosition({
            0.f,
            size.height - (i + 1) * height
        });

        layer->addChild(stripe, -10);
    }
}

// =====================================================
// ROOM BROWSER
// =====================================================

class RoomBrowserLayer : public CCLayer {
protected:
    ScrollLayer* m_scroll = nullptr;
    CCNode* m_emptyState = nullptr;

    TaskHolder<web::WebResponse> m_listener;
    bool m_loading = false;

    void onBack(CCObject*) {
        CCDirector::get()->popScene();
    }

    void onRefresh(CCObject*) {
        fetchRooms();
    }

    void onScrollDown(CCObject*) {
        if (m_scroll) {
            m_scroll->setPositionY(
                m_scroll->getPositionY() + 30.f
            );
        }
    }

    void clearRooms() {
        if (m_scroll) {
            m_scroll->removeAllChildren();
        }
    }

    void showEmptyMessage(bool visible) {
        if (m_emptyState) {
            m_emptyState->setVisible(visible);
        }

        if (m_scroll) {
            m_scroll->setVisible(!visible);
        }
    }

    void displayRooms(std::vector<RoomInfo> const& rooms) {
        if (!m_scroll) return;

        auto size = m_scroll->getContentSize();
        float y = size.height - 35.f;

        for (auto const& room : rooms) {
            auto card =
                cocos2d::extension::CCScale9Sprite::create(
                    "square02b_001.png"
                );

            if (!card) continue;

            card->setContentSize({340.f, 65.f});
            card->setColor({245, 245, 245});
            card->setPosition({
                size.width / 2.f,
                y
            });

            m_scroll->addChild(card);

            auto name = CCLabelBMFont::create(
                room.playerName.c_str(),
                "bigFont.fnt"
            );

            name->setColor({0, 0, 0});
            name->setScale(0.55f);
            name->setAnchorPoint({0.f, 0.5f});
            name->setPosition({65.f, 42.f});

            card->addChild(name);

            auto level = CCLabelBMFont::create(
                room.levelName.c_str(),
                "bigFont.fnt"
            );

            level->setColor({30, 30, 30});
            level->setScale(0.38f);
            level->setAnchorPoint({0.f, 0.5f});
            level->setPosition({65.f, 18.f});

            card->addChild(level);

            y -= 75.f;
        }
    }

    void fetchRooms() {
        if (m_loading) return;

        m_loading = true;

        auto req = web::WebRequest();

        m_listener.spawn(
            req.get(SERVER_URL + "/rooms"),

            [this](web::WebResponse response) {
                m_loading = false;
                clearRooms();

                std::vector<RoomInfo> rooms;

                if (response.ok()) {
                    auto jsonResult = response.json();

                    if (jsonResult.isOk()) {
                        auto json = jsonResult.unwrap();

                        if (json.isArray()) {
                            auto arrayResult = json.asArray();

                            if (arrayResult.isOk()) {
                                for (auto const& item :
                                     arrayResult.unwrap()) {

                                    RoomInfo room;

                                    if (item.contains("id") &&
                                        item["id"].isString()) {
                                        room.id =
                                            item["id"].asString()
                                                .unwrapOr("");
                                    }

                                    if (item.contains("playerName") &&
                                        item["playerName"].isString()) {
                                        room.playerName =
                                            item["playerName"].asString()
                                                .unwrapOr("Player");
                                    }

                                    if (item.contains("levelName") &&
                                        item["levelName"].isString()) {
                                        room.levelName =
                                            item["levelName"].asString()
                                                .unwrapOr("Unknown");
                                    }

                                    if (item.contains("levelID") &&
                                        item["levelID"].isNumber()) {
                                        room.levelID =
                                            static_cast<int>(
                                                item["levelID"]
                                                    .asInt()
                                                    .unwrapOr(1)
                                            );
                                    }

                                    if (item.contains("cubeID") &&
                                        item["cubeID"].isNumber()) {
                                        room.cubeID =
                                            static_cast<int>(
                                                item["cubeID"]
                                                    .asInt()
                                                    .unwrapOr(1)
                                            );
                                    }

                                    if (item.contains("color1") &&
                                        item["color1"].isNumber()) {
                                        room.color1 =
                                            static_cast<int>(
                                                item["color1"]
                                                    .asInt()
                                                    .unwrapOr(0)
                                            );
                                    }

                                    if (item.contains("color2") &&
                                        item["color2"].isNumber()) {
                                        room.color2 =
                                            static_cast<int>(
                                                item["color2"]
                                                    .asInt()
                                                    .unwrapOr(3)
                                            );
                                    }

                                    if (!room.id.empty()) {
                                        rooms.push_back(room);
                                    }
                                }
                            }
                        }
                    }
                }

                showEmptyMessage(rooms.empty());

                if (!rooms.empty()) {
                    displayRooms(rooms);
                }
            }
        );
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        auto size = CCDirector::get()->getWinSize();

        addStripedBackground(this);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        addChild(menu, 10);

        auto back = CCSprite::createWithSpriteFrameName(
            "GJ_arrow_01_001.png"
        );

        if (back) {
            auto button = CCMenuItemSpriteExtra::create(
                back,
                this,
                menu_selector(RoomBrowserLayer::onBack)
            );

            button->setPosition({
                25.f,
                size.height - 25.f
            });

            menu->addChild(button);
        }

        auto title = CCLabelBMFont::create(
            "Player's Room",
            "bigFont.fnt"
        );

        title->setScale(0.8f);
        title->setPosition({
            size.width / 2.f,
            size.height - 35.f
        });

        addChild(title, 5);

        m_scroll = ScrollLayer::create({370.f, 195.f});

        m_scroll->setPosition({
            (size.width - 370.f) / 2.f,
            size.height * 0.25f
        });

        addChild(m_scroll, 3);

        m_emptyState = CCNode::create();
        addChild(m_emptyState, 4);

        auto emptyLabel = CCLabelBMFont::create(
            "NO ROOMS WERE CREATED\nOR YOU HAVE NO INTERNET",
            "bigFont.fnt"
        );

        emptyLabel->setAlignment(kCCTextAlignmentCenter);
        emptyLabel->setScale(0.58f);

        emptyLabel->setPosition({
            size.width / 2.f,
            size.height * 0.5f
        });

        m_emptyState->addChild(emptyLabel);

        showEmptyMessage(true);

        auto refresh = CCSprite::createWithSpriteFrameName(
            "GJ_updateBtn_001.png"
        );

        if (refresh) {
            auto button = CCMenuItemSpriteExtra::create(
                refresh,
                this,
                menu_selector(RoomBrowserLayer::onRefresh)
            );

            button->setPosition({
                size.width - 35.f,
                size.height - 35.f
            });

            menu->addChild(button);
        }

        if (auto down = CCSprite::createWithSpriteFrameName(
            "GJ_arrow_02_001.png"
        )) {
            down->setRotation(-90.f);
            down->setColor({0, 215, 255});

            auto button = CCMenuItemSpriteExtra::create(
                down,
                this,
                menu_selector(RoomBrowserLayer::onScrollDown)
            );

            button->setPosition({
                size.width / 2.f,
                size.height * 0.14f
            });

            menu->addChild(button);
        }

        fetchRooms();

        return true;
    }

public:
    static RoomBrowserLayer* create() {
        auto ret = new RoomBrowserLayer();

        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(create());
        return scene;
    }
};

// =====================================================
// CREATE ROOM
// =====================================================

class CreateRoomLayer : public CCLayer {
protected:
    int m_levelID = 1;
    std::string m_levelName = "Stereo Madness";

    CCLabelBMFont* m_levelLabel = nullptr;

    TaskHolder<web::WebResponse> m_createListener;

    void onBack(CCObject*) {
        CCDirector::get()->popScene();
    }

    void updateLevel() {
        auto level = GameLevelManager::get()->getMainLevel(
            m_levelID, false
        );

        m_levelName = level
            ? std::string(level->m_levelName)
            : "Stereo Madness";

        if (m_levelLabel) {
            m_levelLabel->setString(m_levelName.c_str());
        }
    }

    void onPrev(CCObject*) {
        m_levelID = m_levelID <= 1 ? 21 : m_levelID - 1;
        updateLevel();
    }

    void onNext(CCObject*) {
        m_levelID = m_levelID >= 21 ? 1 : m_levelID + 1;
        updateLevel();
    }

    void onCreate(CCObject*) {
        auto gm = GameManager::get();

        std::string name = GJAccountManager::get()->m_username;

        if (name.empty()) {
            name = "Player";
        }

        RoomInfo room;

        room.id = "room-" + std::to_string(std::time(nullptr));
        room.playerName = name + "'s room";
        room.levelName = m_levelName;
        room.levelID = m_levelID;
        room.cubeID = gm->getPlayerFrame();
        room.color1 = gm->getPlayerColor();
        room.color2 = gm->getPlayerColor2();

        matjson::Value body = matjson::Value::object();

        body["id"] = room.id;
        body["playerName"] = room.playerName;
        body["levelName"] = room.levelName;
        body["levelID"] = room.levelID;
        body["cubeID"] = room.cubeID;
        body["color1"] = room.color1;
        body["color2"] = room.color2;

        auto request = web::WebRequest();
        request.bodyJSON(body);

        m_createListener.spawn(
            request.post(SERVER_URL + "/create"),

            [this, room](web::WebResponse response) {
                if (!response.ok()) {
                    FLAlertLayer::create(
                        "Error",
                        "Could not create room. Check your server URL and internet connection.",
                        "OK"
                    )->show();

                    return;
                }

                g_localRooms.push_back(room);

                CCDirector::get()->replaceScene(
                    RoomBrowserLayer::scene()
                );
            }
        );
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        auto size = CCDirector::get()->getWinSize();

        addStripedBackground(this);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        addChild(menu, 10);

        auto back = CCSprite::createWithSpriteFrameName(
            "GJ_arrow_01_001.png"
        );

        if (back) {
            auto button = CCMenuItemSpriteExtra::create(
                back,
                this,
                menu_selector(CreateRoomLayer::onBack)
            );

            button->setPosition({
                25.f,
                size.height - 25.f
            });

            menu->addChild(button);
        }

        auto title = CCLabelBMFont::create(
            "Create Room",
            "bigFont.fnt"
        );

        title->setScale(0.8f);

        title->setPosition({
            size.width / 2.f,
            size.height - 35.f
        });

        addChild(title, 5);

        auto gm = GameManager::get();

        auto player = SimplePlayer::create(
            gm->getPlayerFrame()
        );

        player->setColor(
            gm->colorForIdx(gm->getPlayerColor())
        );

        player->setSecondColor(
            gm->colorForIdx(gm->getPlayerColor2())
        );

        player->setScale(1.4f);

        player->setPosition({
            size.width / 2.f,
            size.height * 0.62f
        });

        addChild(player, 5);

        auto left = CCSprite::createWithSpriteFrameName(
            "GJ_arrow_03_001.png"
        );

        if (left) {
            auto button = CCMenuItemSpriteExtra::create(
                left,
                this,
                menu_selector(CreateRoomLayer::onPrev)
            );

            button->setPosition({
                size.width / 2.f - 120.f,
                size.height * 0.62f
            });

            menu->addChild(button);
        }

        auto right = CCSprite::createWithSpriteFrameName(
            "GJ_arrow_03_001.png"
        );

        if (right) {
            right->setFlipX(true);

            auto button = CCMenuItemSpriteExtra::create(
                right,
                this,
                menu_selector(CreateRoomLayer::onNext)
            );

            button->setPosition({
                size.width / 2.f + 120.f,
                size.height * 0.62f
            });

            menu->addChild(button);
        }

        m_levelLabel = CCLabelBMFont::create(
            "Stereo Madness",
            "bigFont.fnt"
        );

        m_levelLabel->setScale(0.55f);

        m_levelLabel->setPosition({
            size.width / 2.f,
            size.height * 0.48f
        });

        addChild(m_levelLabel, 5);

        auto createSprite = ButtonSprite::create(
            "Create Room",
            "bigFont.fnt",
            "GJ_button_01.png",
            0.85f
        );

        auto createButton = CCMenuItemSpriteExtra::create(
            createSprite,
            this,
            menu_selector(CreateRoomLayer::onCreate)
        );

        createButton->setPosition({
            size.width / 2.f,
            size.height * 0.26f
        });

        menu->addChild(createButton);

        return true;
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

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(create());
        return scene;
    }
};

// =====================================================
// MULTIPLAYER MENU
// =====================================================

class MultiplayerLayer : public CCLayer {
protected:
    void onPlay(CCObject*) {
        CCDirector::get()->pushScene(
            RoomBrowserLayer::scene()
        );
    }

    void onCreate(CCObject*) {
        CCDirector::get()->pushScene(
            CreateRoomLayer::scene()
        );
    }

    void onBack(CCObject*) {
        CCDirector::get()->popScene();
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        auto size = CCDirector::get()->getWinSize();

        addStripedBackground(this);

        auto title = CCLabelBMFont::create(
            "MULTIPLAYER",
            "bigFont.fnt"
        );

        title->setScale(0.9f);

        title->setPosition({
            size.width / 2.f,
            size.height * 0.78f
        });

        addChild(title, 5);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        addChild(menu, 10);

        auto playSprite = ButtonSprite::create(
            "Play",
            "bigFont.fnt",
            "GJ_button_01.png",
            0.9f
        );

        auto play = CCMenuItemSpriteExtra::create(
            playSprite,
            this,
            menu_selector(MultiplayerLayer::onPlay)
        );

        play->setPosition({
            size.width / 2.f,
            size.height * 0.52f
        });

        menu->addChild(play);

        auto createSprite = ButtonSprite::create(
            "Create",
            "bigFont.fnt",
            "GJ_button_01.png",
            0.9f
        );

        auto create = CCMenuItemSpriteExtra::create(
            createSprite,
            this,
            menu_selector(MultiplayerLayer::onCreate)
        );

        create->setPosition({
            size.width / 2.f,
            size.height * 0.37f
        });

        menu->addChild(create);

        auto backSprite = CCSprite::createWithSpriteFrameName(
            "GJ_arrow_01_001.png"
        );

        if (backSprite) {
            auto back = CCMenuItemSpriteExtra::create(
                backSprite,
                this,
                menu_selector(MultiplayerLayer::onBack)
            );

            back->setPosition({
                25.f,
                size.height - 25.f
            });

            menu->addChild(back);
        }

        return true;
    }

public:
    static MultiplayerLayer* create() {
        auto ret = new MultiplayerLayer();

        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(create());
        return scene;
    }
};

// =====================================================
// MAIN MENU BUTTON
// =====================================================

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto winSize = CCDirector::get()->getWinSize();

        auto sprite = CCSprite::createWithSpriteFrameName(
            "GJ_playBtn2_001.png"
        );

        if (!sprite) return true;

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(MenuLayer::onMultiplayer)
        );

        button->setScale(0.65f);

        button->setPosition({
            winSize.width - 35.f,
            winSize.height / 2.f
        });

        if (auto menu = this->getChildByID("main-menu")) {
            menu->addChild(button);
        }

        return true;
    }
    void onMultiplayer(CCObject*) {
        auto scene = CCScene::create();
        scene->addChild(MultiplayerLayer::create());
        CCDirector::get()->pushScene(scene);
    }
};
