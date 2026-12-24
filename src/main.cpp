#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <vector>
#include <string>
#include <algorithm>

using namespace geode::prelude;

struct MainLevelInfo { int id; std::string name; };

static std::string resolveModResource(const std::string& filename) {
    auto path = Mod::get()->getResourcesDir() / filename;
    return path.exists() ? fmt::format("{}", path) : filename;
}

static CCLayer* createCleanStripedBG(CCSize s) {
    auto bg = CCLayer::create();
    ccColor3B c[7] = {{0,255,255},{0,200,255},{0,140,255},{0,50,255},{70,0,255},{130,0,255},{180,0,255}};
    float h = s.height / 7.f;
    for (int i = 0; i < 7; i++) {
        auto st = CCLayerColor::create({c[i].r, c[i].g, c[i].b, 255}, s.width, h + 1.f);
        st->setPosition({0.f, s.height - (i + 1) * h});
        bg->addChild(st);
    }
    return bg;
}

class VersusLayer : public CCLayer {
protected:
    CCNode *m_lobbyContainer = nullptr, *m_roomsContainer = nullptr, *m_emptyContainer = nullptr;
    CCNode *m_createRoomContainer = nullptr, *m_levelPickerContainer = nullptr, *m_roomLobbyContainer = nullptr;
    CCMenuItemSpriteExtra* m_backBtn = nullptr;
    TextInput* m_roomNameInput = nullptr;
    CCLabelBMFont *m_chooseLevelLabel = nullptr, *m_maxPlayersLabel = nullptr, *m_privacyLabel = nullptr, *m_createErrorLabel = nullptr;

    int m_levelPage = 0, m_selectedLevelID = 1, m_maxPlayers = 100;
    std::string m_selectedLevelName = "Stereo Madness", m_createdRoomTitle = "";
    bool m_hasChosenLevel = false, m_hasCreatedRoom = false, m_isPublic = true;

    std::vector<MainLevelInfo> m_mainLevels = {
        {1,"Stereo Madness"},{2,"Back On Track"},{3,"Polargeist"},{4,"Dry Out"},{5,"Base After Base"},
        {6,"Cant Let Go"},{7,"Jumper"},{8,"Time Machine"},{9,"Cycles"},{10,"xStep"},{11,"Clutterfunk"},
        {12,"Theory of Everything"},{13,"Clubstep"},{14,"Electrodynamix"},{15,"Hexagon Force"},
        {16,"Blast Processing"},{17,"Theory of Everything 2"},{18,"Geometrical Dominator"},
        {19,"Deadlocked"},{20,"Fingerdash"},{21,"Dash"}
    };

    void hideAllViews() {
        for (auto* n : {m_lobbyContainer, m_roomsContainer, m_emptyContainer, m_createRoomContainer, m_levelPickerContainer, m_roomLobbyContainer})
            if (n) n->setVisible(false);
    }

    CCMenuItemSpriteExtra* makeBoxBtn(CCSize sz, const char* txt, CCLabelBMFont*& outLbl, SEL_MenuHandler cb, CCPoint pos) {
        auto bg = CCScale9Sprite::create("square02b_001.png");
        bg->setColor({130, 65, 20}); bg->setContentSize(sz);
        outLbl = CCLabelBMFont::create(txt, "goldFont.fnt");
        outLbl->setScale(0.65f); outLbl->setPosition(sz / 2);
        bg->addChild(outLbl);
        auto btn = CCMenuItemSpriteExtra::create(bg, this, cb);
        btn->setPosition(pos);
        return btn;
    }

    void buildCreateRoomView(CCSize s) {
        m_createRoomContainer = CCNode::create(); m_createRoomContainer->setVisible(false); this->addChild(m_createRoomContainer, 4);
        m_createRoomContainer->addChild(createCleanStripedBG(s), -1);
        auto panel = CCScale9Sprite::create("GJ_square01.png"); panel->setContentSize({380.f, 250.f}); panel->setPosition(s / 2);
        m_createRoomContainer->addChild(panel);

        m_roomNameInput = TextInput::create(320.f, "ENTER YOUR ROOM NAME", "goldFont.fnt");
        m_roomNameInput->setPosition({s.width / 2, s.height / 2 + 80.f}); m_roomNameInput->setMaxCharCount(24);
        m_createRoomContainer->addChild(m_roomNameInput);

        auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_createRoomContainer->addChild(menu);
        menu->addChild(makeBoxBtn({280.f, 36.f}, "CHOOSE LEVEL", m_chooseLevelLabel, menu_selector(VersusLayer::onOpenLevelPicker), {s.width / 2, s.height / 2 + 25.f}));
        menu->addChild(makeBoxBtn({110.f, 34.f}, "100", m_maxPlayersLabel, menu_selector(VersusLayer::onToggleMaxPlayers), {s.width / 2 - 80.f, s.height / 2 - 25.f}));
        menu->addChild(makeBoxBtn({130.f, 34.f}, "PUBLIC", m_privacyLabel, menu_selector(VersusLayer::onTogglePrivacy), {s.width / 2 + 75.f, s.height / 2 - 25.f}));

        auto createBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("CREATE", 130, true, "bigFont.fnt", "GJ_button_01.png", 32.f, 0.7f), this, menu_selector(VersusLayer::onConfirmCreate));
        createBtn->setPosition({s.width / 2, s.height / 2 - 78.f}); menu->addChild(createBtn);

        m_createErrorLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_createErrorLabel->setColor({255, 80, 80}); m_createErrorLabel->setScale(0.38f);
        m_createErrorLabel->setPosition({s.width / 2, s.height / 2 - 108.f}); m_createErrorLabel->setVisible(false);
        m_createRoomContainer->addChild(m_createErrorLabel);
    }

    void rebuildLevelPickerPage() {
        auto s = CCDirector::sharedDirector()->getWinSize();
        m_levelPickerContainer->removeAllChildrenWithCleanup(true);
        m_levelPickerContainer->addChild(CCLayerColor::create({165, 65, 0, 255}, s.width, s.height), -1);
        auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_levelPickerContainer->addChild(menu);

        for (int i = 0; i < 4; i++) {
            int idx = m_levelPage * 4 + i;
            if (idx >= (int)m_mainLevels.size()) break;
            auto lbl = CCLabelBMFont::create(m_mainLevels[idx].name.c_str(), "bigFont.fnt"); lbl->setScale(0.75f);
            auto btn = CCMenuItemSpriteExtra::create(lbl, this, menu_selector(VersusLayer::onSelectLevel));
            btn->setTag(m_mainLevels[idx].id); btn->setAnchorPoint({0.f, 0.5f});
            btn->setPosition({45.f, s.height - 55.f - (i * 58.f)}); menu->addChild(btn);
        }
        if (m_levelPage == 5) {
            auto soon = CCLabelBMFont::create("Coming soon...", "bigFont.fnt");
            soon->setScale(0.8f); soon->setPosition({s.width / 2, 65.f}); m_levelPickerContainer->addChild(soon);
        }
        auto down = CCSprite::createWithSpriteFrameName("edit_downBtn_001.png"); down->setColor({120, 45, 0}); down->setScale(1.6f);
        auto nextBtn = CCMenuItemSpriteExtra::create(down, this, menu_selector(VersusLayer::onNextLevelPage));
        nextBtn->setPosition({s.width / 2, 28.f}); menu->addChild(nextBtn);
    }

    void rebuildActiveRoomLobby() {
        auto s = CCDirector::sharedDirector()->getWinSize();
        m_roomLobbyContainer->removeAllChildrenWithCleanup(true);
        m_roomLobbyContainer->addChild(createCleanStripedBG(s), -1);

        auto title = CCLabelBMFont::create("MULTIPLAYER", "bigFont.fnt"); title->setScale(0.8f); title->setPosition({s.width / 2, s.height - 25.f});
        m_roomLobbyContainer->addChild(title);

        auto panel = CCScale9Sprite::create("GJ_square01.png"); panel->setContentSize({350.f, 220.f}); panel->setPosition({s.width * 0.46f, s.height * 0.48f});
        m_roomLobbyContainer->addChild(panel);

        auto gm = GameManager::sharedState();
        std::string pName = gm->m_playerName.empty() ? "Player" : gm->m_playerName;
        auto card = CCScale9Sprite::create("square02b_001.png"); card->setColor({185, 75, 0}); card->setContentSize({210.f, 44.f});
        card->setPosition({panel->getPositionX() - 60.f, panel->getPositionY() + 75.f}); m_roomLobbyContainer->addChild(card);

        auto icon = SimplePlayer::create(gm->getPlayerFrame());
        icon->setColor(gm->colorForIdx(gm->getPlayerColor())); icon->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
        icon->setPosition({24.f, 22.f}); icon->setScale(0.85f); card->addChild(icon);

        auto nameLbl = CCLabelBMFont::create(pName.c_str(), "bigFont.fnt");
        nameLbl->setAnchorPoint({0.f, 0.5f}); nameLbl->setScale(0.55f); nameLbl->setPosition({52.f, 22.f}); card->addChild(nameLbl);

        auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_roomLobbyContainer->addChild(menu);
        auto startSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png"); startSpr->setScale(0.45f);
        auto startBtn = CCMenuItemSpriteExtra::create(startSpr, this, menu_selector(VersusLayer::onStartMatch));
        startBtn->setPosition({s.width - 30.f, s.height * 0.56f}); menu->addChild(startBtn);

        auto gearSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png"); gearSpr->setScale(0.65f);
        auto gearBtn = CCMenuItemSpriteExtra::create(gearSpr, this, menu_selector(VersusLayer::onRoomSettings));
        gearBtn->setPosition({s.width - 30.f, s.height * 0.38f}); menu->addChild(gearBtn);

        auto cancelBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Cancel Room", 110, true, "bigFont.fnt", "GJ_button_06.png", 28.f, 0.55f), this, menu_selector(VersusLayer::onCancelRoom));
        cancelBtn->setPosition({s.width * 0.46f, s.height * 0.16f}); menu->addChild(cancelBtn);
    }

    void rebuildRoomList() {
        auto s = CCDirector::sharedDirector()->getWinSize();
        m_roomsContainer->removeAllChildrenWithCleanup(true);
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
m_backBtn = CCMenuItemSpriteExtra::create(CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), this, menu_selector(VersusLayer::onBack));
m_backBtn->setPosition({25.f, s.height - 25.f}); bMenu->addChild(m_backBtn); this->addChild(bMenu, 30);
m_lobbyContainer = CCNode::create(); this->addChild(m_lobbyContainer, 1);
if (auto bg = CCSprite::create(resolveModResource("MultiplayerBG.png").c_str())) {
bg->setPosition(s / 2); bg->setScaleX(s.width / bg->getContentWidth()); bg->setScaleY(s.height / bg->getContentHeight());
m_lobbyContainer->addChild(bg, -1);
}
auto lMenu = CCMenu::create(); lMenu->setPosition({0, 0}); m_lobbyContainer->addChild(lMenu);
if (auto pSpr = CCSprite::create(resolveModResource("Playbutton.png").c_str())) {
pSpr->setScale(1.6f);
auto pBtn = CCMenuItemSpriteExtra::create(pSpr, this, menu_selector(VersusLayer::onPlay));
pBtn->setPosition({s.width * 0.28f, s.height * 0.65f}); lMenu->addChild(pBtn);
}
if (auto cSpr = CCSprite::create(resolveModResource("Createbutton.png").c_str())) {
cSpr->setScale(1.6f);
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
void onPlay(CCObject*) { hideAllViews(); if (!m_hasCreatedRoom) m_emptyContainer->setVisible(true); else { rebuildRoomList(); m_roomsContainer->setVisible(true); } }
void onCreate(CCObject*) { m_createErrorLabel->setVisible(false); hideAllViews(); m_createRoomContainer->setVisible(true); }
void onOpenLevelPicker(CCObject*) { m_createErrorLabel->setVisible(false); hideAllViews(); m_levelPage = 0; rebuildLevelPickerPage(); m_levelPickerContainer->setVisible(true); }
void onNextLevelPage(CCObject*) { m_levelPage = (m_levelPage + 1) % 6; rebuildLevelPickerPage(); }
void onSelectLevel(CCObject* sender) {
m_selectedLevelID = sender->getTag(); m_hasChosenLevel = true;
for (auto& lvl : m_mainLevels) if (lvl.id == m_selectedLevelID) { m_selectedLevelName = lvl.name; break; }
m_chooseLevelLabel->setString(m_selectedLevelName.c_str()); hideAllViews(); m_createRoomContainer->setVisible(true);
}
void onToggleMaxPlayers(CCObject*) { m_maxPlayers = (m_maxPlayers == 100) ? 50 : (m_maxPlayers == 50) ? 10 : (m_maxPlayers == 10) ? 2 : 100; m_maxPlayersLabel->setString(fmt::format("{}", m_maxPlayers).c_str()); }
void onTogglePrivacy(CCObject*) { m_isPublic = !m_isPublic; m_privacyLabel->setString(m_isPublic ? "PUBLIC" : "PRIVATE"); }
void onConfirmCreate(CCObject*) {
std::string enteredName = m_roomNameInput ? m_roomNameInput->getString() : "";
if (enteredName.empty() || !m_hasChosenLevel) {
m_createErrorLabel->setString(enteredName.empty() && !m_hasChosenLevel ? "Error: Enter a room name and choose a level." : enteredName.empty() ? "Error: Enter a room name." : "Error: Choose a level.");
m_createErrorLabel->setVisible(true); return;
}
m_createErrorLabel->setVisible(false); m_hasCreatedRoom = true; m_createdRoomTitle = enteredName;
if (m_backBtn) m_backBtn->setVisible(false);
hideAllViews(); rebuildActiveRoomLobby(); m_roomLobbyContainer->setVisible(true);
}
void onCancelRoom(CCObject*) {
m_hasCreatedRoom = false; m_hasChosenLevel = false; m_createdRoomTitle = "";
if (m_roomNameInput) m_roomNameInput->setString("");
if (m_chooseLevelLabel) m_chooseLevelLabel->setString("CHOOSE LEVEL");
if (m_backBtn) m_backBtn->setVisible(true);
hideAllViews(); m_lobbyContainer->setVisible(true);
}
void onJoinRoom(CCObject*) {
if (m_backBtn) m_backBtn->setVisible(false);
hideAllViews(); rebuildActiveRoomLobby(); m_roomLobbyContainer->setVisible(true);
}
void onStartMatch(CCObject*) { auto lvl = GameLevelManager::sharedState()->getMainLevel(m_selectedLevelID, false); CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.5f, PlayLayer::scene(lvl, false))); }
void onRoomSettings(CCObject*) {
if (m_backBtn) m_backBtn->setVisible(true);
hideAllViews(); m_createRoomContainer->setVisible(true);
}
void onScrollDown(CCObject*) {}
void onBack(CCObject*) {
if (m_roomLobbyContainer && m_roomLobbyContainer->isVisible()) return;
if (m_levelPickerContainer->isVisible()) { hideAllViews(); m_createRoomContainer->setVisible(true); }
else if (!m_lobbyContainer->isVisible()) { hideAllViews(); m_lobbyContainer->setVisible(true); }
else { GameManager::sharedState()->fadeInMenuMusic(); CCDirector::sharedDirector()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade); }
}
void keyBackClicked() override { onBack(nullptr); }
public:
static VersusLayer* create() { auto r = new VersusLayer(); if (r && r->init()) { r->autorelease(); return r; } delete r; return nullptr; }
};
class $modify(MyMenuLayer, MenuLayer) {
bool init() override {
if (!MenuLayer::init()) return false;
auto btnSpr = CCSprite::create(resolveModResource("MainMenuButton.png").c_str());
if (!btnSpr || btnSpr->getContentSize().width <= 2.f) { btnSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png"); btnSpr->setScale(0.45f); }
else btnSpr->setScale(48.f / std::max(btnSpr->getContentWidth(), btnSpr->getContentHeight()));
auto mpBtn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(MyMenuLayer::onMultiplayerBtn));
mpBtn->setID("multiplayer-button"_spr);
if (auto bm = this->getChildByID("bottom-menu")) { bm->addChild(mpBtn); bm->updateLayout(); }
return true;
}
void onMultiplayerBtn(CCObject*) {
FMODAudioEngine::sharedEngine()->playMusic(resolveModResource("MultiplayerMusic.mp3").c_str(), true, 0.5f, 0);
auto scene = CCScene::create(); scene->addChild(VersusLayer::create());
CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.5f, scene));
}
};
        auto lLbl = CCLabelBMFont::create(fmt::format("(Level: {})", m_selectedLevelName).c_str(), "chatFont.fnt");
