#include "GDDLRatingSubmissionLayer.h"

#include <Values.h>
#include <algorithm>
#include <arc/time/Sleep.hpp>

#include "Utils.h"
#include "settings/LoginSettingNodeV3.h"
#include "GDDLLoginLayer.h"
#include "nodes/searchcontrols/SearchInputControl.h"

bool GDDLRatingSubmissionLayer::init(GJGameLevel* level, int gddlLevelID) {
    if (!FLAlertLayer::init(75)) return false; // that magic number is actually bg opacity btw

    this->gddlLevelID = gddlLevelID;
    this->percent = level->m_normalPercent;
    this->attempts = level->m_attempts;
    this->twoPlayer = level->m_twoPlayerMode;
    setInitialValues();

    const CCPoint popupSize = {260.0f, this->twoPlayer ? 300.0f : 250.0f};
    const auto winSize = CCDirector::sharedDirector()->getWinSize();

    // background
    const auto bg = CCScale9Sprite::create(Utils::getGrayPopupBG().c_str(), {0.0f, 0.0f, 80.0f, 80.0f});
    bg->setContentSize(popupSize);
    bg->setPosition({winSize.width / 2, winSize.height / 2 - 9.0f});
    bg->setID("gddl-rating-submit-bg"_spr);
    m_mainLayer->addChild(bg, -1);

    // menu with the main layout
    m_buttonMenu = cocos2d::CCMenu::create();
    m_buttonMenu->setID("gddl-rating-submit-menu"_spr);
    m_buttonMenu->setContentSize(popupSize);
    m_buttonMenu->setPosition({winSize.width / 2 - popupSize.x / 2, winSize.height / 2 - popupSize.y / 2 - 9.0f});
    m_mainLayer->addChild(m_buttonMenu, 10);
    // title
    const auto title = CCLabelBMFont::create("Submit rating", "goldFont.fnt");
    title->setID("gddl-rating-submit-title"_spr);
    title->setScale(0.9f);
    title->setPosition({popupSize.x / 2, popupSize.y - 20.0f});
    m_buttonMenu->addChild(title);
    // close button
    const auto closeButtonSprite = Utils::getGrayPopupCloseButton();
    m_closeBtn = CCMenuItemSpriteExtra::create(closeButtonSprite, this,
                                               menu_selector(GDDLRatingSubmissionLayer::onClose));
    m_buttonMenu->addChild(m_closeBtn);
    m_closeBtn->setPosition({3.0f, popupSize.y - 3.0f});

    // content
    const auto infoButtonSprite = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    infoButtonSprite->setScale(0.5f);
    // rating
    const auto ratingLabel = addLabel("Tier", {popupSize.x / 4 + 17.5f, popupSize.y - 40.0f});
    Utils::createTextInputNode(m_buttonMenu, ratingTextfield, "bigFont.fnt", "-", 2, {35.0f, 25.0f},
                               {popupSize.x / 4 + 17.5f, popupSize.y - 60.0f});
    ratingTextfield->setAllowedChars("-1234567890");
    Utils::createLeftRightButtonsAround(ratingTextfield, {13.0f, 19.0f}, this,
                                        menu_selector(GDDLRatingSubmissionLayer::onRatingLeft),
                                        menu_selector(GDDLRatingSubmissionLayer::onRatingRight));
    addInfoButtonAndCenterLabel(ratingLabel, infoButtonSprite, menu_selector(GDDLRatingSubmissionLayer::onRatingInfo), popupSize.x / 4 + 17.5f);
    // enjoyment
    const auto enjoymentLabel = addLabel("Enjoyment", {3 * popupSize.x / 4 - 17.5f, popupSize.y - 40.0f});
    Utils::createTextInputNode(m_buttonMenu, enjoymentTextfield, "bigFont.fnt", "-", 2, {35.0f, 25.0f},
                               {3 * popupSize.x / 4 - 17.5f, popupSize.y - 60.0f});
    enjoymentTextfield->setAllowedChars("-1234567890");
    Utils::createLeftRightButtonsAround(enjoymentTextfield, {13.0f, 19.0f}, this,
                                        menu_selector(GDDLRatingSubmissionLayer::onEnjoymentLeft),
                                        menu_selector(GDDLRatingSubmissionLayer::onEnjoymentRight));
    addInfoButtonAndCenterLabel(enjoymentLabel, infoButtonSprite,
                                menu_selector(GDDLRatingSubmissionLayer::onEnjoymentInfo), 3 * popupSize.x / 4 - 17.5f);
    // fps value
    const auto fpsLabel = addLabel("FPS", {popupSize.x / 4 + 17.5f, popupSize.y - 85.0f});
    Utils::createTextInputNode(m_buttonMenu, fpsTextfield, "bigFont.fnt", "", 4, {35.0f, 25.0f},
                               {popupSize.x / 4 + 17.5f, popupSize.y - 105.0f});
    fpsTextfield->setAllowedChars("1234567890");
    Utils::createLeftRightButtonsAround(fpsTextfield, {13.0f, 19.0f}, this,
                                        menu_selector(GDDLRatingSubmissionLayer::onFPSLeft),
                                        menu_selector(GDDLRatingSubmissionLayer::onFPSRight));
    addInfoButtonAndCenterLabel(fpsLabel, infoButtonSprite, menu_selector(GDDLRatingSubmissionLayer::onFPSInfo), popupSize.x / 4 + 17.5f);
    // device
    addLabel("Device", {3 * popupSize.x / 4 - 17.5f, popupSize.y - 85.0f});
    const auto choiceLabelBG = Utils::createLabelForChoice(m_buttonMenu, deviceLabel, "bigFont.fnt",
                                                           device[mobile ? 1 : 0].c_str(), 50.0f,
                                                           {3 * popupSize.x / 4 - 17.5f, popupSize.y - 105.0f},
                                                           {50.0f, 25.0f});
    Utils::createLeftRightButtonsAround(choiceLabelBG, {13.0f, 19.0f}, this,
                                        menu_selector(GDDLRatingSubmissionLayer::onDeviceLeft),
                                        menu_selector(GDDLRatingSubmissionLayer::onDeviceRight));
    // percent
    const auto percentLabel = addLabel("Percent", {popupSize.x / 4 + 7.5f, popupSize.y - 130.0f});
    Utils::createTextInputNode(m_buttonMenu, percentTextfield, "bigFont.fnt", "", 3, {35.0f, 25.0f},
                               {popupSize.x / 4 - 27.5f, popupSize.y - 150.0f});
    percentTextfield->setAllowedChars("1234567890");
    addLabel("%", {popupSize.x / 4 + 0.5f, popupSize.y - 150.0f}, 0.7f, "bigFont.fnt");
    addInfoButtonAndCenterLabel(percentLabel, infoButtonSprite, menu_selector(GDDLRatingSubmissionLayer::onPercentInfo), popupSize.x / 4 - 17.5f);
    // status
    addLabel("Status", {popupSize.x / 2, popupSize.y - 130.0f});
    const auto statusLabelBG = Utils::createLabelForChoice(m_buttonMenu, statusLabel, "bigFont.fnt", Submission::statusDisplay[status], 80.0f, {popupSize.x / 2, popupSize.y - 150.0f}, {80.0f, 25.0f});
    Utils::createLeftRightButtonsAround(statusLabelBG, {13.0f, 19.0f}, this, menu_selector(GDDLRatingSubmissionLayer::onStatusLeft), menu_selector(GDDLRatingSubmissionLayer::onStatusRight));
    // attempts
    const auto attemptsLabel = addLabel("Attempts", {3 * popupSize.x / 4 + 19.5f, popupSize.y - 130.0f});
    Utils::createTextInputNode(m_buttonMenu, attemptsTextfield, "bigFont.fnt", "", 9, {50.0f, 25.0f},
                               {3 * popupSize.x / 4 + 19.5f, popupSize.y - 150.0f});
    percentTextfield->setAllowedChars("1234567890");
    addInfoButtonAndCenterLabel(attemptsLabel, infoButtonSprite,
                                menu_selector(GDDLRatingSubmissionLayer::onAttemptsInfo), 3 * popupSize.x / 4 + 19.5f);
    // proof
    const auto proofLabel = addLabel("Proof", {popupSize.x / 2 - 12.5f, popupSize.y - 175.0f});
    Utils::createTextInputNode(m_buttonMenu, proofTextfield, "chatFont.fnt", "", 256, {185.0f, 25.0f},
                               {popupSize.x / 2 - 20.0f, popupSize.y - 195.0f});
    proofTextfield->setAllowedChars(Utils::hopefullyAllCharactersAnyoneWillEverNeed);
    addInfoButtonAndCenterLabel(proofLabel, infoButtonSprite, menu_selector(GDDLRatingSubmissionLayer::onProofInfo), popupSize.x / 2 - 20.0f);
    // isProofPrivate
    isProofPrivateToggler = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(GDDLRatingSubmissionLayer::onToggleIsProofPrivate), 0.9f);
    isProofPrivateToggler->setPosition({popupSize.x / 2 + 94.0f, popupSize.y - 195.0f});
    isProofPrivateToggler->toggle(isProofPrivate);
    m_buttonMenu->addChild(isProofPrivateToggler);
    const auto isProofPrivateLabel = addLabel("Private proof", {popupSize.x / 2 + 94.0f, popupSize.y - 175.0f}, 0.6f);
    addInfoButtonAndCenterLabel(isProofPrivateLabel, infoButtonSprite,
                                    menu_selector(GDDLRatingSubmissionLayer::onIsProofPrivateInfo), popupSize.x / 2 + 94.0f);
    if (twoPlayer) {
        // extra spacing needed for low and medium font
        const float extraLabelSpacing = CCDirector::get()->getLoadedTextureQuality() == kTextureQualityHigh ? 0.0f : 5.0f;
        addLabel("Solo completion", {popupSize.x / 4 - extraLabelSpacing, popupSize.y - 220.0f}, 0.6f);
        soloCompletionToggler = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(GDDLRatingSubmissionLayer::onToggleSoloCompletion), 0.9f);
        soloCompletionToggler->setPosition({popupSize.x / 4 - extraLabelSpacing, popupSize.y - 240.0f});
        soloCompletionToggler->toggle(soloCompletion);
        m_buttonMenu->addChild(soloCompletionToggler);
        const auto secondPlayerLabel = addLabel("Second player", {3 * popupSize.x / 4 - 35.0f + extraLabelSpacing, popupSize.y - 220.0f});
        Utils::createTextInputNode(m_buttonMenu, secondPlayerTextfield, "bigFont.fnt", "", 32, {110.0f, 25.0f},
                                   {3 * popupSize.x / 4 - 35.0f + extraLabelSpacing, popupSize.y - 240.0f});
        secondPlayerTextfield->setAllowedChars(Utils::hopefullyAllCharactersAnyoneWillEverNeed);
        addInfoButtonAndCenterLabel(secondPlayerLabel, infoButtonSprite,
                                    menu_selector(GDDLRatingSubmissionLayer::onSecondPlayerInfo), 3 * popupSize.x / 4 - 35.0f + extraLabelSpacing);
    }
    // submit button
    const auto submitButtonSprite = ButtonSprite::create("Submit", "bigFont.fnt", "GJ_button_01.png");
    submitButtonSprite->setScale(0.5f);
    const auto submitButton = CCMenuItemSpriteExtra::create(submitButtonSprite, this,
                                                            menu_selector(GDDLRatingSubmissionLayer::onSubmitClicked));
    submitButton->setID("gddl-rating-submit-submit-button"_spr);
    submitButton->setPosition({popupSize.x - 73.0f, 22.0f});
    m_buttonMenu->addChild(submitButton);
    // guidelines button
    const auto guidelinesButtonSprite = ButtonSprite::create("Guidelines", "bigFont.fnt", "GJ_button_02.png");
    guidelinesButtonSprite->setScale(0.5f);
    const auto guidelinesButton = CCMenuItemSpriteExtra::create(guidelinesButtonSprite, this,
                                                                menu_selector(
                                                                    GDDLRatingSubmissionLayer::onGuidelinesClicked));
    guidelinesButton->setPosition({89.0f, 22.0f});
    m_buttonMenu->addChild(guidelinesButton);

    updateTextfields();

    return true;
}

void GDDLRatingSubmissionLayer::onClose(CCObject* sender) {
    setKeypadEnabled(false);
    removeFromParentAndCleanup(true);
}

void GDDLRatingSubmissionLayer::onRatingLeft(CCObject* sender) {
    rating = Utils::getNumberTextfieldValue(ratingTextfield) - 1;
    if (rating < 0) {
        rating = ExcludeRangeSettingV3::highestTier;
    }
    Utils::setNumberWithGivenDefaultValueTextfield(rating, ratingTextfield, 0, "-");
}

void GDDLRatingSubmissionLayer::onRatingRight(CCObject* sender) {
    rating = Utils::getNumberTextfieldValue(ratingTextfield) + 1;
    if (rating > ExcludeRangeSettingV3::highestTier) {
        rating = 0;
    }
    Utils::setNumberWithGivenDefaultValueTextfield(rating, ratingTextfield, 0, "-");
}

void GDDLRatingSubmissionLayer::onEnjoymentLeft(CCObject* sender) {
    enjoyment = Utils::getNumberWithGivenDefaultTextfieldValue(enjoymentTextfield, -1) - 1;
    if (enjoyment < -1) {
        enjoyment = 10;
    }
    Utils::setNumberWithGivenDefaultValueTextfield(enjoyment, enjoymentTextfield, -1, "-");
}

void GDDLRatingSubmissionLayer::onEnjoymentRight(CCObject* sender) {
    enjoyment = Utils::getNumberWithGivenDefaultTextfieldValue(enjoymentTextfield, -1) + 1;
    if (enjoyment > 10) {
        enjoyment = -1;
    }
    Utils::setNumberWithGivenDefaultValueTextfield(enjoyment, enjoymentTextfield, -1, "-");
}

void GDDLRatingSubmissionLayer::onFPSLeft(CCObject* sender) {
    fps = Utils::getNumberWithGivenDefaultTextfieldValue(fpsTextfield, -1) - 1;
    if (fps < 30) {
        fps = 30;
    }
    Utils::setNumberWithGivenDefaultValueTextfield(fps, fpsTextfield, -1);
}

void GDDLRatingSubmissionLayer::onFPSRight(CCObject* sender) {
    fps = Utils::getNumberWithGivenDefaultTextfieldValue(fpsTextfield, -1) + 1;
    if (fps > Values::maxRefreshRate()) {
        fps = Values::maxRefreshRate();
    }
    Utils::setNumberWithGivenDefaultValueTextfield(fps, fpsTextfield, -1);
}

void GDDLRatingSubmissionLayer::onDeviceRight(CCObject* sender) {
    mobile = !mobile;
    deviceLabel->setString(device[mobile ? 1 : 0].c_str());
    Utils::scaleLabelToWidth(deviceLabel, 50.0f);
}

void GDDLRatingSubmissionLayer::onDeviceLeft(CCObject* sender) {
    onDeviceRight(sender);
}

void GDDLRatingSubmissionLayer::onToggleSoloCompletion(CCObject* sender) {
    soloCompletion = !soloCompletionToggler->isOn();
}

void GDDLRatingSubmissionLayer::onToggleIsProofPrivate(CCObject* sender) {
    isProofPrivate = !isProofPrivateToggler->isOn();
}

/**
 * json schema
 * {
 *  "levelID":341613,
 *  "rating":2,
 *  "enjoyment":6,
 *  "refreshRate":60,
 *  "device": "pc" or "mobile" - api V2 change
 *  "proof":"https://youtu.be/3-BUEoH9WBs",
 *  "isProofPrivate":false,
 *  "progress":100,
 *  "attempts":403,
 *  "isSolo":true - default for both 1p and 2p levels
 *  "secondPlayerID": int - left out if not specified
 *  }
 */

void GDDLRatingSubmissionLayer::onSubmitClicked(CCObject* sender) {
    submissionJson = matjson::Value();
    if (const std::string error = fillOutSubmissionJson(); !error.empty()) {
        Notification::create(error, NotificationIcon::Warning, 2)->show();
        return;
    }
    // fill out 2p stuff
    if (this->twoPlayer) {
        submissionJson["isSolo"] = soloCompletion;
        if (!soloCompletion) {
            // a request to retrieve the userid has to be made first before making the submission request
            // if the user has been specified
            requestedUsername = secondPlayerTextfield->getString();
            if (requestedUsername.empty()) {
                makeSubmissionRequest();
            } else {
                const std::string requestURL = Values::userSearchEndpoint + "?name=" + Utils::urlEncode(requestedUsername) + "&limit=25";
                auto req = web::WebRequest();
                Utils::addStandardHeaders(req);
                userSearchListener.spawn(req.get(requestURL), getUserSearchListenerLambda());
            }
        } else {
            makeSubmissionRequest();
        }
    } else {
        makeSubmissionRequest();
    }
}

void GDDLRatingSubmissionLayer::onGuidelinesClicked(CCObject* sender) {
    web::openLinkInBrowser("https://gdladder.com/about#guidelines");
}

void GDDLRatingSubmissionLayer::onRatingInfo(CCObject* sender) {
    const std::string description = "Must be from <cr>1</c> to <cr>" + std::to_string(Values::highestTier) +
        "</c>, enter '-' if you don't want to submit the tier rating. <cj>Easy demons</c> range from tier <cj>" + std::to_string(Values::easyDemonStartTier) +
            " to " + std::to_string(Values::mediumDemonStartTier - 1) + "</c>, <cg>medium demons</c> from <cg>" + std::to_string(Values::mediumDemonStartTier) +
                " to " + std::to_string(Values::hardDemonStartTier - 1) + "</c>, <cy>hard demons</c> from <cy>" + std::to_string(Values::hardDemonStartTier) +
                    " to " + std::to_string(Values::insaneDemonStartTier - 1) + "</c>, <co>insane demons</c> from <co>" + std::to_string(Values::insaneDemonStartTier) +
                        " to " + std::to_string(Values::extremeDemonStartTier - 1) + "</c>, <cr>extreme demons</c> start from tier <cr>" + std::to_string(Values::extremeDemonStartTier) + "</c>.";
    FLAlertLayer::create("Rating", description, "OK")->show();
}

void GDDLRatingSubmissionLayer::onEnjoymentInfo(CCObject* sender) {
    FLAlertLayer::create("Enjoyment",
                         "From <cr>0</c> (abysmal) to <cg>10</c> (masterpiece), enter '-' if you don't want to submit the enjoyment rating",
                         "OK")->show();
}

void GDDLRatingSubmissionLayer::onFPSInfo(CCObject* sender) {
    FLAlertLayer::create("FPS", "At least <cg>30</c>", "OK")->show();
}

void GDDLRatingSubmissionLayer::onPercentInfo(CCObject* sender) {
    FLAlertLayer::create(
        "Percent",
        "Autofilled according to <cb>your current progress</c>, will not affect ratings or get sent to the queue if <cr>under 100</c>, defaults to 100",
        "OK")->show();
}

void GDDLRatingSubmissionLayer::onAttemptsInfo(CCObject* sender) {
    FLAlertLayer::create(
        "Attempts",
        "Autofilled according to <cb>your current progress</c>, optional - if you don't want to share it, just <cr>remove it</c>",
        "OK")->show();
}

void GDDLRatingSubmissionLayer::onProofInfo(CCObject* sender) {
    const std::string content = "Proof is <cy>required</c> for <cr>tier " + std::to_string(Values::proofTier) + " or higher</c> levels. Clicks <cy>must be included</c> if the level is <cr>tier " + std::to_string(Values::clicksTier) + " or higher</c>, proof <co>must contain the endscreen</c>. Accepted sites include: <cb>Youtube, Twitch, Google drive and BiliBili</c>. Submitting <cy>joke proof</c> will result in a <cr>temporary ban</c>.";
    FLAlertLayer::create(
        "Proof",
        content,
        "OK")->show();
}

void GDDLRatingSubmissionLayer::onSecondPlayerInfo(CCObject* sender) {
    FLAlertLayer::create("Second player",
                         "Fill out with the username of the <cy>person you completed the level with</c> if you <co>didn't complete it solo</c>, if they don't have a <cr>GDDL account</c> leave this blank",
                         "OK")->show();
}

void GDDLRatingSubmissionLayer::onIsProofPrivateInfo(CCObject* sender) {
    FLAlertLayer::create("Private proof",
                         "Proof will be visible <cy>only</c> to <co>you</c>, and <co>staff</c>",
                         "OK")->show();
}

void GDDLRatingSubmissionLayer::onStatusLeft(CCObject* sender) {
    --status;
    if (status < 0) status = Submission::statusValue.size() - 1;
    statusLabel->setString(Submission::statusDisplay[status].c_str());
    Utils::scaleLabelToWidth(statusLabel, 80.0f);
}

void GDDLRatingSubmissionLayer::onStatusRight(CCObject* sender) {
    ++status;
    if (status >= Submission::statusValue.size()) status = 0;
    statusLabel->setString(Submission::statusDisplay[status].c_str());
    Utils::scaleLabelToWidth(statusLabel, 80.0f);
}

CCLabelBMFont*
GDDLRatingSubmissionLayer::addLabel(const std::string& text, const CCPoint& position, float scale, std::string font) {
    const auto label = CCLabelBMFont::create(text.c_str(), font.c_str());
    label->setScale(scale);
    label->setPosition(position);
    m_buttonMenu->addChild(label);
    return label;
}

void GDDLRatingSubmissionLayer::addInfoButtonAndCenterLabel(CCLabelBMFont* label, CCSprite* iButtonSprite, SEL_MenuHandler callback, const float centerAroundX) {
    const auto ratingInfoButton = CCMenuItemSpriteExtra::create(iButtonSprite, this,
                                                                callback);
    const float gap = 10.0f;
    const float totalLength = label->getScaledContentWidth() + gap + ratingInfoButton->getScaledContentWidth() / 2;
    label->setPosition({centerAroundX - totalLength / 2 + label->getScaledContentWidth() / 2, label->getPositionY()});
    ratingInfoButton->setPosition({
        label->getPositionX() + label->getScaledContentWidth() / 2 + 10.0f, label->getPositionY()
    });
    m_buttonMenu->addChild(ratingInfoButton);
}

void GDDLRatingSubmissionLayer::setInitialValues() {
    const auto suggestRatings = Mod::get()->getSettingValue<bool>("suggest-ratings");
    const auto gddlRating = RatingsManager::getRating(this->gddlLevelID);
    rating = gddlRating && suggestRatings ? gddlRating.value().roundedRating : 0;
    enjoyment = gddlRating && suggestRatings ? static_cast<int>(std::round(gddlRating.value().enjoyment)) : -1;
    mobile = Utils::isMobile();
    status = percent == 100 ? 0 : 1;
    const bool measureFps = !Mod::get()->getSettingValue<bool>("enable-set-default-fps");
    if (measureFps) {
        // measure fps using the new awesome method
        fps = -1;
        // delay fps measurement because opening the popup might cause a lagspike
        fpsMeasurementListener.spawn(
            arc::sleep(asp::Duration::fromMillis(100)),
            [this] {
                this->fps = Utils::getCorrectedFPS();
                this->updateTextfields();
            }
        );
    } else {
        // read the user set value
        fps = Mod::get()->getSettingValue<int>("set-default-fps");
    }
}

void GDDLRatingSubmissionLayer::updateTextfields() {
    Utils::setNumberWithGivenDefaultValueTextfield(rating, ratingTextfield, 0, "-");
    Utils::setNumberWithGivenDefaultValueTextfield(enjoyment, enjoymentTextfield, -1, "-");
    Utils::setNumberWithGivenDefaultValueTextfield(fps, fpsTextfield, -1, "-");
    percentTextfield->setString(std::to_string(this->percent));
    attemptsTextfield->setString(std::to_string(this->attempts));
    statusLabel->setString(Submission::statusDisplay[status].c_str());
}

std::function<void(web::WebResponse)> GDDLRatingSubmissionLayer::getSubmissionListenerLambda() {
    return [this](web::WebResponse res) {
        const auto jsonResponse = res.json().unwrapOr(matjson::Value());
        if (res.code() == 201) {
            std::string message = "Rating submitted!";
            if (jsonResponse.contains("wasAuto") && jsonResponse["wasAuto"].isBool() && jsonResponse["wasAuto"].asBool().unwrap()) {
                message = "Submission accepted!";
            }
            log::info("GDDLRatingSubmissionLayer::submissionListener: {} for level {}", message, this->gddlLevelID);
            if (jsonResponse.contains("reason") && jsonResponse["reason"].isString()) {
                // could be useful for debug I guess
                log::info("GDDLRatingSubmissionLayer::submissionListener: not auto accepted, reason: {}", jsonResponse["reason"].asString().unwrap());
            }
            // cache submitted submission
            Submission submitted = Submission(submissionJson, true);
            RatingsManager::cacheSubmission(this->gddlLevelID, submitted);
            Notification::create(message, NotificationIcon::Success, 2)->show();
            onClose(nullptr);
        } else {
            const std::string error = Utils::getErrorFromMessageAndResponse(jsonResponse, res);
            if (res.code() == 401 || error == "Authentication failed!" || error == "Unauthorized") {
                LoginSettingNodeV3::logOut();
                GDDLLoginLayer::create()->show();
                Notification::create("Your session expired, log in again", NotificationIcon::Warning, 2)->show();
                log::error("GDDLRatingSubmissionLayer::submissionListener: [{}] Submission failed ({}) for level {}", res.code(), error, this->gddlLevelID);
                return;
            }
            const std::string rawResponse = jsonResponse.contains("message") ? jsonResponse.dump(0) : res.string().unwrapOr("Response was not a valid string");
            log::error("GDDLRatingSubmissionLayer::submissionListener: [{}] Submission failed for level {}, raw response: {}", res.code(), this->gddlLevelID, rawResponse);
            // cache that no submission was made
            RatingsManager::cacheSubmission(this->gddlLevelID, Submission());
            Notification::create(error, NotificationIcon::Error, 2)->show();
        }
    };
}

int GDDLRatingSubmissionLayer::getUserIDFromUserSearchJSON(const matjson::Value& jsonResponse, const std::string& requestedUsername) {
    const matjson::Value& data = jsonResponse["data"];
    if (!data.isArray()) {
        return -2;
    }
    // TODO remove the v3 keys after the switch to API v4
    const std::string idKey = Values::isApiV4() ? "id" : "ID";
    const std::string nameKey = Values::isApiV4() ? "name" : "Name";
    for (const auto& result : data.asArray().unwrap()) {
        if (!result.contains(idKey) || !result[idKey].isNumber()) {
            continue;
        }
        if (geode::utils::string::equalsIgnoreCase(result[nameKey].asString().unwrapOr(""), requestedUsername)) {
            return static_cast<int>(result[idKey].asInt().unwrap());
        }
    }
    return -1;
}

std::function<void(web::WebResponse)> GDDLRatingSubmissionLayer::getUserSearchListenerLambda() {
    return [this](web::WebResponse res) {
        const auto jsonResponse = res.json().unwrapOr(matjson::Value());
        if (res.code() == 200) {
            const int id = getUserIDFromUserSearchJSON(jsonResponse, requestedUsername);
            if (id > -1) {
                submissionJson["secondPlayerID"] = id;
                log::info("GDDLRatingSubmissionLayer::userSearchListener: second player {} found with id {}", requestedUsername, id);
                makeSubmissionRequest();
            } else {
                const std::string errorMessage = id == -1 ? "Second player not found!" : "Error while finding second player - server returned invalid response";
                Notification::create(errorMessage, NotificationIcon::Error, 2)->show();
                log::error("GDDLRatingSubmissionLayer::userSearchListener: {}", errorMessage);
                if (id < -1) {
                    log::error("GDDLRatingSubmissionLayer::userSearchListener: raw response: {}", res.string().unwrapOr("Response was not a valid string"));
                }
            }
        } else {
            const std::string errorMessage = "Error while finding second player - " + Utils::getErrorFromMessageAndResponse(jsonResponse, res);
            Notification::create(errorMessage, NotificationIcon::Error, 2)->show();
            const std::string rawResponse = jsonResponse.contains("message") ? jsonResponse.dump(0) : res.string().unwrapOr("Response was not a valid string");
            log::error("GDDLRatingSubmissionLayer::userSearchListener: [{}] {}, raw response: {}", res.code(), errorMessage, rawResponse);
        }
    };
}

std::function<void(web::WebResponse)> GDDLRatingSubmissionLayer::getUserSubmissionCheckListenerLambda() {
    return [this](web::WebResponse res) {
        const auto jsonResponse = res.json().unwrapOr(matjson::Value());
        if (res.code() == 200) {
            // submission found, cache it
            log::info("GDDLRatingSubmissionLayer::userSubmissionCheckListener: submission found for level {}", this->gddlLevelID);
            const Submission submission = Submission(jsonResponse, false);
            RatingsManager::cacheSubmission(this->gddlLevelID, submission);
            showAlreadySubmittedWarning();
        } else {
            std::string errorMessage = jsonResponse["message"].asString().unwrapOr("Error while checking for existing submission - unknown error");
            if (res.code() == 404 || errorMessage == "Submission not found") {
                // save an empty one
                log::info("GDDLRatingSubmissionLayer::userSubmissionCheckListener: no submission found for level {}", this->gddlLevelID);
                RatingsManager::cacheSubmission(this->gddlLevelID, Submission());
            } else {
                errorMessage = "Error while checking for existing submission - " + Utils::getErrorFromMessageAndResponse(jsonResponse, res);
                Notification::create(errorMessage, NotificationIcon::Warning, 2)->show();
                const std::string rawResponse = jsonResponse.contains("message") ? jsonResponse.dump(0) : res.string().unwrapOr("Response was not a valid string");
                log::error("GDDLRatingSubmissionLayer::userSubmissionCheckListener: [{}] {} while checking existing submission for level {}, raw response: {}", res.code(), errorMessage, this->gddlLevelID, rawResponse);
            }
        }
    };
}

bool GDDLRatingSubmissionLayer::isValidProof(const std::string& proofURL) {
    return std::ranges::any_of(validProofURLs, [proofURL](const std::string& validProofURL) {
        return proofURL.starts_with(validProofURL);
    });
}


std::string GDDLRatingSubmissionLayer::fillOutSubmissionJson() {
    submissionJson["levelID"] = this->gddlLevelID;
    submissionJson["device"] = mobile ? "mobile" : "pc";
    const int correctedRating = std::clamp(Utils::getNumberTextfieldValue(ratingTextfield), 0, Values::highestTier);
    if (correctedRating != 0) {
        submissionJson["rating"] = correctedRating;
    }
    const int correctedEnjoyment = std::clamp(Utils::getNumberWithGivenDefaultTextfieldValue(enjoymentTextfield, -1), -1, 10);
    if (correctedEnjoyment != -1) {
        submissionJson["enjoyment"] = correctedEnjoyment;
    }
    if (correctedRating == 0 && correctedEnjoyment == -1) {
        return "Rating and enjoyment can't both be empty";
    }
    int correctedFPS = Utils::getNumberWithGivenDefaultTextfieldValue(fpsTextfield, -1);
    if (correctedFPS != -1 && correctedFPS < 30) {
        return "Incorrect FPS value";
    }
    correctedFPS = std::clamp(correctedFPS, -1, Values::maxRefreshRate());
    if (correctedFPS != -1) {
        submissionJson["refreshRate"] = correctedFPS;
    }
    std::string correctedProof = proofTextfield->getString();
    correctedProof.erase(correctedProof.begin(), std::ranges::find_if(correctedProof, [](unsigned char ch) {
        return !std::isspace(ch);
    }));
    if (!correctedProof.empty()) {
        if (!isValidProof(correctedProof)) {
            return "Invalid proof URL";
        }
        submissionJson["proof"] = correctedProof;
    }
    else if (correctedRating >= Values::proofTier) {
        return "Tier " + std::to_string(Values::proofTier) + " and above submissions require proof";
    }
    submissionJson["isProofPrivate"] = isProofPrivate;
    const int correctedProgress = std::clamp(Utils::getNumberWithGivenDefaultTextfieldValue(percentTextfield, 100), 0, 100);
    if (correctedProgress == 0) {
        return "Progress can't be 0%";
    }
    submissionJson["progress"] = correctedProgress;
    submissionJson["status"] = Submission::statusValue[status];
    if ((correctedProgress == 100 && status != 0) || (correctedProgress != 100 && status == 0)) {
        return "Invalid progress percent";
    }
    if (const int correctedAttempts = std::clamp(
        Utils::getNumberWithGivenDefaultTextfieldValue(attemptsTextfield, -1), -1, Values::maxAttempts());
        correctedAttempts != -1) {
        if (correctedAttempts == 0) {
            return "Attempts can't be 0";
        }
        submissionJson["attempts"] = correctedAttempts;
    }
    return "";
}

void GDDLRatingSubmissionLayer::makeSubmissionRequest() {
    // check if the user is logged in
    if (!LoginSettingNodeV3::loggedIn()) {
        GDDLLoginLayer::create()->show();
        Notification::create("You are not logged in!", NotificationIcon::Warning, 2)->show();
        return;
    }
    auto req = web::WebRequest();
    Utils::addStandardHeaders(req);
    req.bodyJSON(submissionJson);
    log::debug("GDDLRatingSubmissionLayer::makeSubmissionRequest: sending {}", submissionJson.dump(matjson::NO_INDENTATION));
    submissionListener.spawn(req.post(Values::submissionsEndpoint), getSubmissionListenerLambda());
}


GDDLRatingSubmissionLayer* GDDLRatingSubmissionLayer::create(GJGameLevel* level, int gddlLevelID) {
    if (const auto newLayer = new GDDLRatingSubmissionLayer(); newLayer != nullptr && newLayer->init(level, gddlLevelID)) {
        newLayer->autorelease();
        return newLayer;
    }
    else {
        delete newLayer;
        return nullptr;
    }
}

void GDDLRatingSubmissionLayer::show() {
    FLAlertLayer::show();
    cocos::handleTouchPriority(this);
    // submission check should be here to make it appear on top
    if (LoginSettingNodeV3::loggedIn()) {
        if(RatingsManager::hasSubmission(this->gddlLevelID)) {
            if (!RatingsManager::getSubmission(this->gddlLevelID).isEmpty()) {
                showAlreadySubmittedWarning();
            }
        } else {
            int userID = Mod::get()->getSavedValue<int>("login-userid", 0);
            auto req = web::WebRequest();
            Utils::addStandardHeaders(req);
            userSubmissionCheckListener.spawn(req.get(Values::getUserSubmissionsEndpoint(userID, this->gddlLevelID)), getUserSubmissionCheckListenerLambda());
        }
    } else {
        // the user would probably like to log in at this point I guess
        GDDLLoginLayer::create()->show();
        Notification::create("You are not logged in!", NotificationIcon::Warning, 2)->show();
    }
}

void GDDLRatingSubmissionLayer::showAlreadySubmittedWarning() {
    auto submission = RatingsManager::getSubmission(this->gddlLevelID);
    if (submission.isEmpty()) return;
    std::string description = submission.describe();
    std::string text = "<co>You have already submitted a rating for this level</c>: " + description + " Submitting <cy>another rating</c> will <cr>overwrite</c> the previous one!";
    FLAlertLayer::create("Warning", text, "OK")->show();
}
