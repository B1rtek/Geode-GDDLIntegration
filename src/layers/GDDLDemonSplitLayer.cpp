#include "GDDLDemonSplitLayer.h"

#include <Utils.h>
#include <Geode/Geode.hpp>
#include <Geode/ui/LoadingSpinner.hpp>

#include "RatingsManager.h"

bool GDDLDemonSplitLayer::init() {
    if(!FLAlertLayer::init(75)) return false; // that magic number is actualy bg opacity btw

    const CCPoint popupSize = {400.0f, 200.0f};
    const auto winSize = CCDirector::sharedDirector()->getWinSize();
    // background
    const auto bg = CCScale9Sprite::create("GJ_square02.png", {0.0f, 0.0f, 80.0f, 80.0f});
    bg->setContentSize(popupSize);
    bg->setPosition({ winSize.width / 2, winSize.height / 2 });
    bg->setID("gddl-demon-split-bg"_spr);
    m_mainLayer->addChild(bg, -1);
    // menu with the main layout
    m_buttonMenu = cocos2d::CCMenu::create();
    m_buttonMenu->setID("button-menu"_spr);
    m_buttonMenu->setLayout(ColumnLayout::create()->setGap(5.0f)->setAxisReverse(true)->setAutoScale(true));
    m_mainLayer->addChild(m_buttonMenu, 10);
    // title
    const auto titleContainer = CCMenu::create();
    titleContainer->setLayout(RowLayout::create());
    titleContainer->setContentSize({200.0f, 30.0f});
    const auto title = CCLabelBMFont::create("GDDL Demon Split", "goldFont.fnt");
    title->setID("gddl-demon-split-title"_spr);
    titleContainer->addChild(title);
    // the (i) button
    const auto iButtonSprite = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    iButtonSprite->setScale(0.5f);
    const auto iButton = CCMenuItemSpriteExtra::create(iButtonSprite, this, menu_selector(GDDLDemonSplitLayer::onInfo));
    iButton->setScale(0.4f);
    iButton->setContentSize({10.0f, 10.0f});
    titleContainer->addChild(iButton);
    titleContainer->updateLayout();
    m_buttonMenu->addChild(titleContainer);
    m_buttonMenu->reorderChild(titleContainer, 0);

    // this is where the tiers go
    std::map<int, int> tierStats = RatingsManager::getTierStats();
    std::map<int, int> tierTotals = RatingsManager::getTierTotals();
    for (int row = 0; row < rows; row++) {
        const auto rowNode = CCNode::create();
        rowNode->setLayout(RowLayout::create()->setGap(5.0f));
        rowNode->setContentSize({390.0f, 20.0f});
        for (int column = 0; column < columns; column++) {
            const int targetTier = row+1+column*5;
            if (targetTier <= Values::highestTier) {
                const bool allBeaten = tierTotals[targetTier] > 0 && tierStats[targetTier] >= tierTotals[targetTier];
                const auto tierNode = createTierNode(targetTier, tierStats[targetTier], allBeaten);
                rowNode->addChild(tierNode);
            } else {
                const auto tierNode = createTierNode(-1, tierStats[targetTier], false);
                rowNode->addChild(tierNode);
            }
        }
        rowNode->updateLayout();
        m_buttonMenu->addChild(rowNode);
        m_buttonMenu->reorderChild(rowNode, row+1);
    }

    // ok button
    const auto spr = ButtonSprite::create("OK");
    const auto okButton = CCMenuItemSpriteExtra::create(spr, this, menu_selector(GDDLDemonSplitLayer::onClose));
    okButton->setID("gddl-demon-split-ok"_spr);
    m_buttonMenu->addChild(okButton);
    m_buttonMenu->reorderChild(okButton, 10);

    m_buttonMenu->updateLayout();
    m_mainLayer->updateLayout();
    // fix the iButton :tm: placement (is it clear already that I never did frontend)
    iButton->setPosition({iButton->getPositionX(), 15.0f});

    // loading label and circle
    // ugh the layout I made for this is so god awful
    loadingLabel = CCLabelBMFont::create("Loading...", "chatFont.fnt");
    loadingLabel->setScale(0.7f);
    loadingLabel->setAnchorPoint({1.0f, 0.5f});
    loadingLabel->setPosition({m_buttonMenu->getContentWidth() - 30.0f, dynamic_cast<CCMenuItemSpriteExtra*>(m_buttonMenu->getChildByIDRecursive("gddl-demon-split-ok"_spr))->getPositionY()});
    loadingLabel->setID("gddl-demon-split-loading-label"_spr);
    loadingLabel->setVisible(false);
    m_buttonMenu->addChild(loadingLabel);
    loadingSpinner = LoadingSpinner::create(15.0f);
    loadingSpinner->setAnchorPoint({0.0f, 0.5f});
    loadingSpinner->setPosition({loadingLabel->getPositionX() + 5.0f, loadingLabel->getPositionY()});
    loadingSpinner->setID("gddl-demon-split-loading-spinner"_spr);
    loadingSpinner->setVisible(false);
    m_buttonMenu->addChild(loadingSpinner);

    // better search wohoo
    searchObject = SearchObject();

    return true;
}

void GDDLDemonSplitLayer::onClose(cocos2d::CCObject *sender) {
    backActions();
}

void GDDLDemonSplitLayer::keyBackClicked() {
    FLAlertLayer::keyBackClicked();
    backActions();
}

void GDDLDemonSplitLayer::backActions() {
    this->wasClosed = true;
    setKeypadEnabled(false);
    removeFromParentAndCleanup(true);
}

// ReSharper disable once CppMemberFunctionMayBeStatic
void GDDLDemonSplitLayer::onInfo(cocos2d::CCObject *sender) { // NOLINT(*-convert-member-functions-to-static)
    std::map<int, int> tierStats = RatingsManager::getTierStats();
    int total = 0;
    // ReSharper disable once CppUseElementsView
    for (const auto [tier, count]: tierStats) {
        total += count;
    }
    const int unrated = tierStats[-1];
    const std::string message = "Not accounting for <cb>official levels</c>, <co>gauntlet levels</c> and <cy>weekly "
                                "demons</c>.\n <cg>Total:</c> " +
                                std::to_string(total) +
                                ", of which with <cr>unknown</c> tier: " + std::to_string(unrated);
    FLAlertLayer::create("GDDL Demon Split", message.c_str(), "OK")->show();
}

// ReSharper disable once CppMemberFunctionMayBeStatic
void GDDLDemonSplitLayer::onTierSearch(cocos2d::CCObject *sender) { // NOLINT(*-convert-member-functions-to-static)
    auto *senderNode = typeinfo_cast<CCNode *>(sender);
    const std::string tierStr = senderNode->getID();
    const int start = tierStr.find("button-tier-") + 12;
    const int end = tierStr.size();
    const std::string tierNumberStr = tierStr.substr(start, end - start);
    const Result<int> maybeTierNumber = numFromString<int>(tierNumberStr);
    if (maybeTierNumber.isOk()) {
        if (!searchObject.isSearching()) {
            showLoadingCircle();
            searchObject.getCompletedSetting()->setSettingValue(true);
            searchObject.getRatingsSetting()->setSettingValue({maybeTierNumber.unwrap(), maybeTierNumber.unwrap()});
            searchObject.performInitialSearch(this);
        }
    } else {
        Notification::create("Invalid tier number", NotificationIcon::Warning, 2)->show();
    }
}

void GDDLDemonSplitLayer::onEnter() {
    FLAlertLayer::onEnter();
    cocos::handleTouchPriority(this);
}

CCNode *GDDLDemonSplitLayer::createTierNode(const int tier, const int count, const bool allBeaten) {
    const auto tierNode = CCMenu::create();
    tierNode->setLayout(RowLayout::create()->setGap(3.0f)->setAutoScale(true));
    tierNode->setContentSize({50.0f, 20.0f});
    // tier sprite
    const auto tierSprite = Utils::getSpriteFromTier(tier);
    tierSprite->setScale(0.05f);
    tierSprite->setContentSize({20.0f, 20.0f});
    const auto tierButton = CCMenuItemSpriteExtra::create(tierSprite, this, menu_selector(GDDLDemonSplitLayer::onTierSearch));
    tierButton->setContentSize({20.0f, 20.0f});
    tierButton->setID("button-tier-"+std::to_string(tier));
    tierNode->addChild(tierButton);
    // tier count
    const auto countLabel = CCLabelBMFont::create(std::to_string(count).c_str(), "chatFont.fnt");
    countLabel->setContentSize({30.0f, 20.0f});
    if (allBeaten) {
        countLabel->setColor({255, 200, 0}); // gold, every level from this tier has been beaten
    }
    tierNode->addChild(countLabel);
    tierNode->updateLayout();
    // sprite size fix
    tierSprite->setScale(0.15f);
    tierButton->setPosition({14.0f, 11.5f});
    if(count >= 1000) {
        countLabel->setScale(0.8f);
    }
    return tierNode;
}

GDDLDemonSplitLayer *GDDLDemonSplitLayer::create() {
    // ReSharper disable once CppDFAConstantConditions
    if (const auto newLayer = new GDDLDemonSplitLayer(); newLayer != nullptr && newLayer->init()) {
        newLayer->autorelease();
        return newLayer;
    } else {
        delete newLayer;
        return nullptr;
    }
}

void GDDLDemonSplitLayer::show() {
    FLAlertLayer::show();
    cocos::handleTouchPriority(this);
}

void GDDLDemonSplitLayer::showLoadingCircle() {
    loadingLabel->setVisible(true);
    loadingSpinner->setVisible(true);
}

void GDDLDemonSplitLayer::hideLoadingCircle() {
    loadingLabel->setVisible(false);
    loadingSpinner->setVisible(false);
}