#pragma once

#include <Geode/Geode.hpp>
#include "RoomInfo.hpp"

using namespace geode::prelude;

class RoomBrowserLayer : public CCLayer {
protected:
    void onBack(CCObject*);
    void onRefresh(CCObject*);

    bool init() override;

public:
    static RoomBrowserLayer* create();
    static CCScene* scene();
};
