#include "CacheResetSettingNodeV3.h"

#include "RatingsManager.h"
#include "Values.h"
#include "Utils.h"

bool CacheResetSettingNodeV3::init(std::shared_ptr<DummySettingV3> setting, float width) {
    if (!SettingNodeV3::init(setting, width)) {
        return false;
    }

    const auto menu = CCMenu::create();
    menu->setContentSize(this->getButtonMenu()->getContentSize());
    menu->setAnchorPoint(this->getButtonMenu()->getAnchorPoint());
    menu->setPosition(this->getButtonMenu()->getPosition());
    this->addChild(menu);

    // reset button
    const auto resetButtonSprite = ButtonSprite::create("Reset", "bigFont.fnt", "GJ_button_04.png");
    resetButtonSprite->setScale(0.6f);
    const auto resetButton = CCMenuItemSpriteExtra::create(resetButtonSprite, this, menu_selector(CacheResetSettingNodeV3::onCacheResetButtonClicked));

    menu->addChildAtPosition(resetButton, Anchor::Center);
    menu->updateLayout();

    return true;
}

void CacheResetSettingNodeV3::updateState(CCNode *invoker) {
    SettingNodeV3::updateState(invoker);
}

void CacheResetSettingNodeV3::onCacheResetButtonClicked(CCObject *sender) {
    auto req = web::WebRequest();
    req.header("User-Agent", Utils::getUserAgent());
    cacheEventListener.spawn(req.get(Values::gddlBackupSheetURL), Utils::getCacheDownloadLambda(true));
}

void CacheResetSettingNodeV3::onCommit() {

}

void CacheResetSettingNodeV3::onResetToDefault() {

}

bool CacheResetSettingNodeV3::hasUncommittedChanges() const {
    return false;
}

bool CacheResetSettingNodeV3::hasNonDefaultValue() const {
    return false;
}

CacheResetSettingNodeV3 *CacheResetSettingNodeV3::create(std::shared_ptr<DummySettingV3> setting, float width) {
    auto ret = new CacheResetSettingNodeV3();
    if (ret && ret->init(setting, width)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}
