#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/web.hpp>
#include <matjson.hpp>

using namespace geode::prelude;

// Replace this with your Render/Railway server URL once deployed!
static const std::string SERVER_URL = "https://onrender.com";

struct RoomInfo {
    std::string id;
    std::string playerName;
    std::string levelName;
    int cubeID;
    int color1;
    int color2;
};

class RoomBrowserLayer : public cocos2d::CCLayer {
protected:
    geode::ScrollLayer* m_scroll = nullptr;
    cocos2d::CCNode* m_emptyStateNode = nullptr;
    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    geode::EventListener<geode::utils::web::WebTask> m_listener;

    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = cocos2d::CCDirector::get()->getWinSize();

        // 1. Background
        auto bg = cocos2d::CCSprite::create("MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            this->addChild(bg, -1);
        }

        auto menu = cocos2d::CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu, 10);

        // 2. Top-left Back button
        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(RoomBrowserLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // 3. Centered ScrollLayer (fixes left-edge clipping!)
        float listWidth = 360.f;
        float listHeight = 195.f;
        m_scroll = geode::ScrollLayer::create({listWidth, listHeight});
        m_scroll->setPosition({(winSize.width - listWidth) / 2.f, winSize.height * 0.24f});
        this->addChild(m_scroll, 3);

        // 4. Empty / No-Internet State UI (matches your mockup!)
        m_emptyStateNode = cocos2d::CCNode::create();
        m_emptyStateNode->setPosition({0.f, 0.f});
        m_emptyStateNode->setVisible(false);
        this->addChild(m_emptyStateNode, 4);

        for (int i = 0; i < 2; ++i) {
            auto ghostCard = buildRoomCard(
                {"", "Player's room", "stereo madness", 1, 12, 3},
                350.f,
                74.f
            );
            ghostCard->setPosition({winSize.width / 2.f, winSize.height * (0.68f - i * 0.25f)});
            ghostCard->setCascadeOpacityEnabled(true);
            ghostCard->setOpacity(65);
            m_emptyStateNode->addChild(ghostCard);
        }

        auto emptyLabel = cocos2d::CCLabelBMFont::create(
            "No Rooms were created\nOr you have no internet",
            "bigFont.fnt"
        );
        emptyLabel->setAlignment(cocos2d::kCCTextAlignmentCenter);
        emptyLabel->setScale(0.58f);
        emptyLabel->setPosition({winSize.width / 2.f, winSize.height * 0.55f});
        m_emptyStateNode->addChild(emptyLabel);

        // 5. Loading label while checking server
        m_statusLabel = cocos2d::CCLabelBMFont::create("Loading rooms...", "bigFont.fnt");
        m_statusLabel->setScale(0.5f);
        m_statusLabel->setPosition({winSize.width / 2.f, winSize.height * 0.55f});
        this->addChild(m_statusLabel, 5);

        // 6. Cyan down-arrow scroll button at the bottom center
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

        // 7. Fetch live rooms from the internet
        this->fetchRooms();
        return true;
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
        m_listener.bind([this](geode::utils::web::WebTask::Event* e) {
            if (auto res = e->getValue()) {
                if (m_statusLabel) m_statusLabel->setVisible(false);

                if (!res->ok()) {
                    m_emptyStateNode->setVisible(true);
                    return;
                }

                auto jsonRes = res->json();
                if (!jsonRes || !jsonRes.unwrap().isArray()) {
                    m_emptyStateNode->setVisible(true);
                    return;
                }

                std::vector<RoomInfo> rooms;
                for (const auto& item : jsonRes.unwrap().asArray().unwrap()) {
                    RoomInfo info;
                    info.id = item["id"].asString().unwrapOr("");
                    info.playerName = item["playerName"].asString().unwrapOr("Player's room");
                    info.levelName = item["levelName"].asString().unwrapOr("Stereo Madness");
                    info.cubeID = static_cast<int>(item["cubeID"].asInt().unwrapOr(1));
                    info.color1 = static_cast<int>(item["color1"].asInt().unwrapOr(12));
                    info.color2 = static_cast<int>(item["color2"].asInt().unwrapOr(3));
                    rooms.push_back(info);
                }

                if (rooms.empty()) {
                    m_emptyStateNode->setVisible(true);
                } else {
                    m_emptyStateNode->setVisible(false);
                    this->populateRoomList(rooms);
                }
            } else if (e->isCancelled()) {
                if (m_statusLabel) m_statusLabel->setVisible(false);
                m_emptyStateNode->setVisible(true);
            }
        });

        auto req = geode::utils::web::WebRequest();
        m_listener.setFilter(req.get(SERVER_URL + "/rooms"));
    }

    void populateRoomList(const std::vector<RoomInfo>& rooms) {
        m_scroll->m_contentLayer->removeAllChildren();

        float listWidth = 360.f;
        float listHeight = 195.f;
        float cardWidth = 350.f;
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
            float yPos = totalHeight - (i + 1) * (cardHeight + spacing) + (cardHeight / 2.f) + (spacing / 2.f);
            cardBtn->setPosition({listWidth / 2.f, yPos});
            cardMenu->addChild(cardBtn);
        }

        m_scroll->moveToTop();
    }

    void onSelectRoom(cocos2d::CCObject* sender) {
        FLAlertLayer::create("Joining Room", "Connecting to room...", "OK")->show();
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

class GDMultiplayerLayer : public cocos2d::CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = cocos2d::CCDirector::get()->getWinSize();

        // 1. Background image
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

        // 2. Top-left Back button
        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(GDMultiplayerLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // 3. "Play" button -> opens RoomBrowserLayer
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

        // 4. "Create" button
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

        // 5. Stop menu music & play custom song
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
        FLAlertLayer::create("Create", "Create button clicked!", "OK")->show();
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
