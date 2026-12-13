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

// Stores locally created rooms so Create + Join works immediately even before deploying your server
static std::vector<RoomInfo> g_localRooms;

// Helper to draw the clean cyan-to-purple striped background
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

        // Back button
        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(CreateRoomLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // Title
        auto title = cocos2d::CCLabelBMFont::create("Create Room", "bigFont.fnt");
        title->setScale(0.8f);
        title->setPosition({winSize.width / 2.f, winSize.height - 35.f});
        this->addChild(title, 5);

        // Preview card showing your real GD username, cube icon, and colors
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

        // Left / Right arrows to cycle main levels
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

        // Big green "Create Room" button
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

        // Save to local room list so Play shows it immediately even offline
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

                // Launch directly into the chosen level!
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

        // Top-left Back button
        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(RoomBrowserLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // Centered ScrollLayer
        float listWidth = 370.f;
        float listHeight = 195.f;
        m_scroll = geode::ScrollLayer::create({listWidth, listHeight});
        m_scroll->setPosition({(winSize.width - listWidth) / 2.f, winSize.height * 0.25f});
        this->addChild(m_scroll, 3);

        // Empty / No-Internet State UI (clean text only, zero ghost player rooms)
        m_emptyStateNode = cocos2d::CCNode::create();
        m_emptyStateNode->setPosition({0.f, 0.f});
        m_emptyStateNode->setVisible(false);
        this->addChild(m_emptyStateNode, 4);

        auto emptyLabel = cocos2d::CCLabelBMFont::create(
            "No Rooms were created\nOr you have no internet",
            "bigFont.fnt"
        );
        emptyLabel->setAlignment(cocos2d::kCCTextAlignmentCenter);
        emptyLabel->setScale(0.58f);
        emptyLabel->setPosition({winSize.width / 2.f, winSize.height * 0.55f});
        m_emptyStateNode->addChild(emptyLabel);

        // Cyan down-arrow scroll button at the bottom center
        auto downSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
        if (downSpr) {
            downSpr->setRotation(-90.f);
            downSpr->setColor({0, 215, 255});
            downSpr->setScale(0.85f);
            auto downBtn = CCMenuItemSpriteExtra::create(
                downSpr,
                this,
                menu_selector(RoomBrowserLayer::onScrollDown)
            );
            downBtn->setPosition({winSize.width / 2.f, 28.f});
            menu->addChild(downBtn);
        }

        this->showLoading("Loading...");
        this->fetchRooms();
        return true;
    }

    void showLoading(const char* text = "Loading...") {
        auto winSize = cocos2d::CCDirector::get()->getWinSize();

        if (!m_loadingOverlay) {
            m_loadingOverlay = cocos2d::CCLayerColor::create({0, 0, 0, 175});
            this->addChild(m_loadingOverlay, 50);

            m_loadingCircle = LoadingCircle::create();
            m_loadingCircle->setParentLayer(m_loadingOverlay);
            m_loadingCircle->show();

            m_loadingText = cocos2d::CCLabelBMFont::create(text, "bigFont.fnt");
            m_loadingText->setScale(0.55f);
            m_loadingText->setPosition({winSize.width / 2.f, winSize.height / 2.f - 42.f});
            m_loadingOverlay->addChild(m_loadingText, 10);
        }

        if (m_loadingText) m_loadingText->setString(text);
        m_loadingOverlay->setVisible(true);
    }

    void hideLoading() {
        if (m_loadingOverlay) {
            m_loadingOverlay->setVisible(false);
        }
    }

    cocos2d::extension::CCScale9Sprite* buildRoomCard(const RoomInfo& room, float cardWidth, float cardHeight) {
        auto cardSpr = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        cardSpr->setColor({245, 245, 245});
        cardSpr->setContentSize({cardWidth, cardHeight});

        auto playerIcon = SimplePlayer::create(room.cubeID);
        auto gm = GameManager::get();
        playerIcon->setColor(gm->colorForIdx(room.color1));
        playerIcon->setSecondColor(gm->colorForIdx(room.color2));
        playerIcon->setScale(1.45f);
        playerIcon->setPosition({44.f, cardHeight / 2.f});
        cardSpr->addChild(playerIcon);

        auto titleLabel = cocos2d::CCLabelBMFont::create(room.playerName.c_str(), "bigFont.fnt");
        titleLabel->setColor({0, 0, 0});
        titleLabel->setScale(0.65f);
        titleLabel->setAnchorPoint({0.f, 0.5f});
        titleLabel->setPosition({102.f, cardHeight * 0.64f});
        cardSpr->addChild(titleLabel);

        std::string levelStr = "(Level: " + room.levelName + ")";
        auto levelLabel = cocos2d::CCLabelBMFont::create(levelStr.c_str(), "bigFont.fnt");
        levelLabel->setColor({20, 20, 20});
        levelLabel->setScale(0.38f);
        levelLabel->setAnchorPoint({0.f, 0.5f});
        levelLabel->setPosition({102.f, cardHeight * 0.28f});
        cardSpr->addChild(levelLabel);

        return cardSpr;
    }

    void fetchRooms() {
        auto req = web::WebRequest();
        m_listener.spawn(
            req.get(SERVER_URL + "/rooms"),
            [this](web::WebResponse res) {
                this->hideLoading();

                m_rooms = g_localRooms;

                if (res.ok()) {
                    auto jsonRes = res.json();
                    if (jsonRes && jsonRes.unwrap().isArray()) {
                        for (const auto& item : jsonRes.unwrap().asArray().unwrap()) {
                            RoomInfo info;
                            info.id = item["id"].asString().unwrapOr("");
                            info.playerName = item["playerName"].asString().unwrapOr("Player's room");
                            info.levelName = item["levelName"].asString().unwrapOr("Stereo Madness");
                            info.levelID = static_cast<int>(item["levelID"].asInt().unwrapOr(1));
                            info.cubeID = static_cast<int>(item["cubeID"].asInt().unwrapOr(1));
                            info.color1 = static_cast<int>(item["color1"].asInt().unwrapOr(12));
                            info.color2 = static_cast<int>(item["color2"].asInt().unwrapOr(3));
                            m_rooms.push_back(info);
                        }
                    }
                }

                if (m_rooms.empty()) {
                    m_emptyStateNode->setVisible(true);
                } else {
                    m_emptyStateNode->setVisible(false);
                    this->populateRoomList(m_rooms);
                }
            }
        );
    }

    void populateRoomList(const std::vector<RoomInfo>& rooms) {
        m_scroll->m_contentLayer->removeAllChildren();

        float listWidth = 370.f;
        float listHeight = 195.f;
        float cardWidth = 360.f;
        float cardHeight = 74.f;
        float spacing = 14.f;
        float totalHeight = std::max(listHeight, rooms.size() * (cardHeight + spacing));
        m_scroll->m_contentLayer->setContentSize({listWidth, totalHeight});

        auto cardMenu = cocos2d::CCMenu::create();
        cardMenu->setPosition({0.f, 0.f});
        m_scroll->m_contentLayer->addChild(cardMenu);

        for (size_t i = 0; i < rooms.size(); ++i) {
            auto cardSpr = buildRoomCard(rooms[i], cardWidth, cardHeight);
            auto cardBtn = CCMenuItemSpriteExtra::create(
                cardSpr,
                this,
                menu_selector(RoomBrowserLayer::onSelectRoom)
            );
            cardBtn->setTag(static_cast<int>(i));
            float yPos = totalHeight - (i + 1) * (cardHeight + spacing) + (cardHeight / 2.f) + (spacing / 2.f);
            cardBtn->setPosition({listWidth / 2.f, yPos});
            cardMenu->addChild(cardBtn);
        }

        m_scroll->moveToTop();
    }

    void onSelectRoom(cocos2d::CCObject* sender) {
        if (m_isJoining) return;
        auto btn = static_cast<CCMenuItemSpriteExtra*>(sender);
        int index = btn->getTag();
        if (index < 0 || index >= static_cast<int>(m_rooms.size())) return;

        m_isJoining = true;
        const auto& room = m_rooms[index];

        this->showLoading("Joining room...");

        std::string myName = GJAccountManager::get()->m_username;
        if (myName.empty()) myName = "EsilaGD";

        matjson::Value body = matjson::makeObject({
            {"roomId", room.id},
            {"playerName", myName}
        });

        auto req = web::WebRequest();
        req.bodyJSON(body);
        int targetLevelID = room.levelID > 0 ? room.levelID : 1;

        m_joinListener.spawn(
            req.post(SERVER_URL + "/join"),
            [this, targetLevelID](web::WebResponse res) {
                m_isJoining = false;
                this->hideLoading();

                // Launch directly into the room's Geometry Dash level!
                auto glm = GameLevelManager::get();
                auto level = glm->getMainLevel(targetLevelID, false);
                if (level) {
                    GameManager::get()->playMenuMusic();
                    auto scene = LevelInfoLayer::scene(level, false);
                    cocos2d::CCDirector::get()->replaceScene(scene);
                }
            }
        );
    }

    void onScrollDown(cocos2d::CCObject* sender) {
        if (!m_scroll) return;
        float currentY = m_scroll->m_contentLayer->getPositionY();
        float nextY = std::min(0.f, currentY + 88.f);
        m_scroll->m_contentLayer->setPositionY(nextY);
    }

    void onBack(cocos2d::CCObject* sender) {
        cocos2d::CCDirector::get()->popScene();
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
};

// ==========================================
// 3. MAIN MULTIPLAYER SCREEN
// ==========================================
class GDMultiplayerLayer : public cocos2d::CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = cocos2d::CCDirector::get()->getWinSize();

        auto bg = cocos2d::CCSprite::create("MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            this->addChild(bg, -1);
        }

        auto menu = cocos2d::CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(GDMultiplayerLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        auto playSpr = cocos2d::CCSprite::create("Playbutton.png"_spr);
        if (playSpr) {
            playSpr->setScale(0.45f);
            auto playBtn = CCMenuItemSpriteExtra::create(
                playSpr,
                this,
                menu_selector(GDMultiplayerLayer::onPlay)
            );
            playBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.64f});
            menu->addChild(playBtn);
        }

        auto createSpr = cocos2d::CCSprite::create("Createbutton.png"_spr);
        if (createSpr) {
            createSpr->setScale(0.49f);
            auto createBtn = CCMenuItemSpriteExtra::create(
                createSpr,
                this,
                menu_selector(GDMultiplayerLayer::onCreate)
            );
            createBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.24f});
            menu->addChild(createBtn);
        }

        auto fmod = FMODAudioEngine::get();
        fmod->stopAllMusic(true);

        auto path1 = Mod::get()->getResourcesDir() / "esila.multiplayer" / "MultiplayerMusic.mp3";
        auto path2 = Mod::get()->getResourcesDir() / "MultiplayerMusic.mp3";
        fmod->playMusic(path1.string(), true, 0.5f, 0);
        fmod->playMusic(path2.string(), true, 0.5f, 0);

        return true;
    }

    void onPlay(cocos2d::CCObject* sender) {
        auto scene = cocos2d::CCScene::create();
        scene->addChild(RoomBrowserLayer::create());
        cocos2d::CCDirector::get()->pushScene(scene);
    }

    void onCreate(cocos2d::CCObject* sender) {
        auto scene = cocos2d::CCScene::create();
        scene->addChild(CreateRoomLayer::create());
        cocos2d::CCDirector::get()->pushScene(scene);
    }

    void onBack(cocos2d::CCObject* sender) {
        GameManager::get()->playMenuMusic();
        cocos2d::CCDirector::get()->popScene();
    }

public:
    static GDMultiplayerLayer* create() {
        auto ret = new GDMultiplayerLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init()) return false;

        if (auto menu = this->getChildByID("bottom-menu")) {
            auto spr = cocos2d::CCSprite::create("MainMenuButton.png"_spr);
            if (spr) {
                geode::cocos::limitNodeSize(spr, {46.f, 46.f}, true, false);
                auto btn = CCMenuItemSpriteExtra::create(
                    spr,
                    this,
                    menu_selector(MyMenuLayer::onMultiplayer)
                );
                btn->setID("multiplayer-button"_spr);
                menu->addChild(btn);
                menu->updateLayout();
            }
        }

        return true;
    }

    void onMultiplayer(cocos2d::CCObject* sender) {
        auto scene = cocos2d::CCScene::create();
        scene->addChild(GDMultiplayerLayer::create());
        cocos2d::CCDirector::get()->pushScene(scene);
    }
};
