#include "RatingsManager.h"

#include <ranges>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>
#include <matjson.hpp>
#include "Utils.h"
#include "Values.h"

using namespace geode::prelude;

std::map<int, GDDLRating> RatingsManager::demonMap;

std::map<int, int> RatingsManager::ratingsCache;

GDDLRating RatingsManager::parseJson(const std::string& response) {
    if (const auto maybeLevelData = matjson::parse(response); maybeLevelData.isOk()) {
        const matjson::Value& levelData = maybeLevelData.unwrap();
        return GDDLRating(levelData);
    }
    return GDDLRating::createInvalid();
}

/**
 * Cached json format:
 * {
 *  cached: unixTimestamp;
 *  list: [{ID: int, Rating: int}] (list returned from the GDDL API)
 * }
 *
 * If the list is over a week old, don't load data from it
 */
void RatingsManager::populateFromSave(bool forceLoad) {
    // libc++ mismatch between the mod and the game (apparently) crash fix - swapped rdbuf() for readString
    if (!Utils::fileExists(cachedListPath)) {
        log::debug("RatingsManager::populateFromSave: no cached list");
        return;
    }
    const auto readResult = file::readString(cachedListPath);
    if (readResult.isErr()) {
        log::warn("RatingsManager::populateFromSave: failed to read the cached list: {}", readResult.unwrapErr());
        return;
    }
    const std::string &content = readResult.unwrap();
    if (content.empty()) {
        log::debug("RatingsManager::populateFromSave: cached list is empty");
        return;
    }
    const auto maybeData = matjson::parse(content);
    if (maybeData.isErr()) {
        log::warn("RatingsManager::populateFromSave: failed to parse the cached list: {}", maybeData.unwrapErr());
        return;
    }
    const matjson::Value &data = maybeData.unwrap();
    cacheTimestamp = data["cached"].asInt().unwrapOr(0);
    const int64_t cacheAge = static_cast<int64_t>(Utils::getCurrentTimestamp()) - cacheTimestamp;
    if (!forceLoad && (cacheAge < 0 || cacheAge >= 86400 * 7)) {
        // list older than 7 days, don't load it - the user will be notified that stuff happened
        log::debug("RatingsManager::populateFromSave: cached list is stale (age {}s)", cacheAge);
        return;
    }
    if (!data.contains("list") || !data["list"].isArray()) {
        log::warn("RatingsManager::populateFromSave: cached list has no \"list\" array");
        return;
    }
    for (auto idRatingPair: data["list"].asArray().unwrap()) {
        const int id = idRatingPair["ID"].asInt().unwrapOr(-1);
        const int rating = idRatingPair["Rating"].asInt().unwrapOr(-1);
        ratingsCache[id] = rating;
    }
}

void RatingsManager::cacheList(bool onQuit) {
    matjson::Value cachedList;
    if (!onQuit) {
        // update the timestamp because we're saving a new list
        cacheTimestamp = Utils::getCurrentTimestamp(); // NOLINT(*-narrowing-conversions)
        // else: if it was 0 then the request failed and will be tried again on the next game launch
        // otherwise we retain the last value to keep track of the 7 days cache age
    }
    cachedList["cached"] = cacheTimestamp;
    std::vector<matjson::Value> idRatingPairs;
    matjson::Value element;
    for (auto [id, rating]: ratingsCache) {
        element["ID"] = id;
        element["Rating"] = rating;
        idRatingPairs.push_back(element);
    }
    cachedList["list"] = idRatingPairs;
    // libc++ mismatch between the mod and the game (apparently) crash fix - writeStringSafe instead of fstream
    if (const auto writeResult = file::writeStringSafe(cachedListPath, cachedList.dump()); writeResult.isErr()) {
        log::warn("RatingsManager::cacheList: failed to save the list: {}", writeResult.unwrapErr());
    }
}

// ReSharper disable once CppDFAConstantFunctionResult (it's not true!)
int RatingsManager::getDemonTier(const int id) {
    if (!demonMap.contains(id)) {
        return getCachedTier(id);
    }
    return demonMap[id].roundedRating != -1 ? demonMap[id].roundedRating : demonMap[id].defaultRating;
}

cocos2d::ccColor3B RatingsManager::getTierColor(const int tier) {
    if (tier > Values::tierColors.size() || tier < 0) {
        return ccc3(255, 255, 255);
    }
    const int hexColor = Values::tierColors[tier];
    return Utils::hexColorTo3B(hexColor);
}

std::optional<GDDLRating> RatingsManager::getRating(const int id) {
    if (!demonMap.contains(id))
        return {};
    return demonMap[id];
}

bool RatingsManager::addRatingFromResponse(const int id, const std::string &response) {
    if (response.empty())
        return false;
    const GDDLRating rating = parseJson(response);
    if (rating.isInvalid()) {
        return false;
    }
    demonMap[id] = rating;
    const int correctedRating = rating.roundedRating != -1 ? rating.roundedRating : rating.defaultRating;
    ratingsCache[id] = correctedRating;
    // the requests for ratings are being made inside the rating popups, so the rest of the interface has to "subscribe" to changes
    // this is the place where we can notify them about the update that happened to the ratings list
    for (const auto observer: ratingObservers) {
        observer->updateRating();
    }
    return true;
}

void RatingsManager::cacheRatings(const std::string &response) {
    std::map<int, int> newCache;
    // epic csv parser by b1rtek v1.3 (now it doesn't crash the game!!) (i think) (even on android32!)
    std::string value, line;
    size_t lineStart = response.find('\n');
    // skip the headers
    lineStart = lineStart == std::string::npos ? response.size() : lineStart + 1;
    // get the data
    while (lineStart < response.size()) {
        size_t lineEnd = response.find('\n', lineStart);
        if (lineEnd == std::string::npos) {
            lineEnd = response.size();
        }
        line = response.substr(lineStart, lineEnd - lineStart);
        lineStart = lineEnd + 1;
        line += ',';
        int linePos = 0, currentQuoteCount = 0;
        std::vector<std::string> values;
        value = "";
        while (linePos < line.size()) {
            if (line[linePos] == '"') {
                ++currentQuoteCount;
                value.push_back(line[linePos]);
            } else if (line[linePos] == ',' && currentQuoteCount % 2 == 0) {
                values.push_back(value);
                value = "";
                currentQuoteCount = 0;
            } else {
                value.push_back(line[linePos]);
            }
            ++linePos;
        }
        // values are in the vector now, we're only interested in the ID and the Rating
        if (values.size() >= 6 && values[0].size() > 2 && values[5].size() > 2) {
            const std::string strID = values[0].substr(1, values[0].size() - 2);
            if (const Result<int> maybeID = numFromString<int>(strID); maybeID.isOk()) {
                const int id = maybeID.unwrap();
                std::string strRating = values[5].substr(1, values[5].size() - 2);
                const float rating = numFromString<float>(strRating).unwrapOr(-1.0f);
                const int roundedRating = static_cast<int>(round(rating));
                newCache[id] = roundedRating;
            }
        }
    }
    if (!newCache.empty()) {
        // don't save the cache if it's empty, that could potentially overwrite an outdated but a potentially full cache
        ratingsCache = newCache;
        cacheList(false);
    }
}

std::map<int, int> RatingsManager::getTierStats() {
    GameLevelManager *levelManager = GameLevelManager::sharedState();
    cocos2d::CCArray *completedLevels = levelManager->getCompletedLevels(false);
    std::map<int, int> tierStats;
    for(const auto level : CCArrayExt<GJGameLevel *>(completedLevels)) {
        // ReSharper disable once CppTooWideScopeInitStatement
        if (level->m_normalPercent == 100 && level->m_stars == 10) {
            int cachedTier = -1;
            if (ratingsCache.contains(level->m_levelID)) {
                cachedTier = ratingsCache[level->m_levelID];
            }
            tierStats[cachedTier]++;
        }
    }
    return tierStats;
}

/**
 * Counts all rated levels in each tier, based on the cached list
 */
std::map<int, int> RatingsManager::getTierTotals() {
    std::map<int, int> tierTotals;
    for (const auto &tier: ratingsCache | std::views::values) {
        tierTotals[tier]++;
    }
    return tierTotals;
}

/**
 * Checks if cache is empty
 */
bool RatingsManager::cacheEmpty() {
    return ratingsCache.empty();
}

void RatingsManager::updateCacheFromSearch(const int levelID, const float rating) {
    const int tier = static_cast<int>(std::round(rating));
    ratingsCache[levelID] = tier;
}

int RatingsManager::getCachedTier(const int levelID) {
    return !ratingsCache.contains(levelID) ? -1 : ratingsCache[levelID];
}

void RatingsManager::cacheSpread(const int levelID, const RatingsSpread& spread) {
    spreadsCache[levelID] = spread;
}

bool RatingsManager::hasSpread(const int levelID) {
    return spreadsCache.contains(levelID);
}

RatingsSpread RatingsManager::getSpread(const int levelID) {
    return spreadsCache[levelID];
}

void RatingsManager::cacheSkillsets(const int levelID, const Skillsets& skillsets) {
    skillsetsCache[levelID] = skillsets;
}

bool RatingsManager::hasSkillsets(const int levelID) {
    return skillsetsCache.contains(levelID);
}

Skillsets RatingsManager::getSkillsets(const int levelID) {
    return skillsetsCache[levelID];
}

void RatingsManager::cacheSubmission(const int levelID, const Submission &submission) {
    submissionsCache[levelID] = submission;
}

bool RatingsManager::hasSubmission(const int levelID) {
    return submissionsCache.contains(levelID);
}

Submission RatingsManager::getSubmission(const int levelID) {
    return submissionsCache[levelID];
}

void RatingsManager::clearSubmissionCache() {
    submissionsCache.clear();
}

void RatingsManager::subscribeToObservers(IRatingObserver* newSubscriber) {
    ratingObservers.insert(newSubscriber);
}

void RatingsManager::unsubscribeFromObservers(IRatingObserver* unsubscribing) {
    ratingObservers.erase(unsubscribing);
}
