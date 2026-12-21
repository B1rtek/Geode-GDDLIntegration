#ifndef GDDLINTEGRATION_SEARCHOBJECT_H
#define GDDLINTEGRATION_SEARCHOBJECT_H

#include <memory>
#include <Values.h>

#include "Skillsets.h"
#include "searchsettings/EnumSearchSetting.h"
#include "searchsettings/RangeSearchSetting.h"
#include "searchsettings/TextSearchSetting.h"
#include "searchsettings/BoolSearchSetting.h"
#include "ILoadingCircleHaver.h"

struct GDDLLevelBrowserLayer; // circular import oops

class SearchObject {
    static constexpr unsigned long long inGameResultsPageSize = 10;
    static constexpr unsigned long long apiResultsChunk = 25;
    // settings
    std::shared_ptr<EnumSearchSetting> sortSetting = std::make_shared<EnumSearchSetting>(
        "sort", std::vector<std::string>{
            "ID", "Rating", "Name", "Enjoyment", "Enjoyment Count", "Rating Count", "Deviation", "Popularity", "Random",
            "Length", "Object Count", "Density"
        }, 0, 0, std::vector<std::string>{
            "ID", "rating", "name", "enjoyment", "enjoymentCount", "ratingCount", "deviation", "popularity", "random",
            "seconds", "objectCount", "density"
        });
    std::shared_ptr<EnumSearchSetting> sortDirectionSetting = std::make_shared<EnumSearchSetting>(
        "sortDirection", std::vector<std::string>{
            "Ascending", "Descending"
        }, 0, 0, std::vector<std::string>{
            "asc", "desc"
        });
    std::shared_ptr<TextSearchSetting> levelNameSetting = std::make_shared<TextSearchSetting>("name", "", 22);
    std::shared_ptr<TextSearchSetting> creatorNameSetting = std::make_shared<TextSearchSetting>("creator", "", 15);
    std::shared_ptr<TextSearchSetting> songNameSetting = std::make_shared<TextSearchSetting>("song", "", 100);
    std::shared_ptr<RangeSearchSetting<int>> ratingsSetting = std::make_shared<RangeSearchSetting<int>>(
        "ratings", 0, Values::highestTier, "minRating", "maxRating", std::vector{0, 0});
    std::shared_ptr<RangeSearchSetting<float>> enjoymentsSetting = std::make_shared<RangeSearchSetting<float>>(
        "enjoyments", 0.0f, 10.0f, "minEnjoyment", "maxEnjoyment", std::vector{0.0f, 10.0f});
    std::shared_ptr<RangeSearchSetting<int>> enjoymentsCountSetting = std::make_shared<RangeSearchSetting<int>>(
        "enjoymentsCount", 0, 9999, "minEnjoymentCount", "maxEnjoymentCount", std::vector{0, 0});
    std::shared_ptr<RangeSearchSetting<float>> deviationsSetting = std::make_shared<RangeSearchSetting<float>>(
        "deviations", 0.0f, 100.0f, "minDeviation", "maxDeviation", std::vector{0.0f, 100.0f});
    std::shared_ptr<RangeSearchSetting<int>> ratingsCountSetting = std::make_shared<RangeSearchSetting<int>>(
        "ratingsCount", 0, 9999, "minSubmissionCount", "maxSubmissionCount", std::vector{0, 0});
    std::shared_ptr<EnumSearchSetting> difficultySetting = std::make_shared<EnumSearchSetting>(
        "difficulty", std::vector<std::string>{
            "Easy Demon", "Medium Demon", "Hard Demon", "Insane Demon", "Extreme Demon", "Any"
        }, 5, 1, Values::isApiV4() // TODO keep only the v4 values after the switch to API v4
            ? std::vector<std::string>{"easy", "medium", "hard", "insane", "extreme", "any"}
            : std::vector<std::string>{"Easy", "Medium", "Hard", "Insane", "Extreme", "Any"});
    std::shared_ptr<RangeSearchSetting<int>> idsRangeSetting = std::make_shared<RangeSearchSetting<int>>(
        "idsRange", 0, 2000000000, "minID", "maxID", std::vector{0, 0});
    std::shared_ptr<EnumSearchSetting> lengthSetting = std::make_shared<EnumSearchSetting>(
        "length", std::vector<std::string>{
            "Any", "Tiny", "Short", "Medium", "Long", "XL", "Platformer"
        }, 0, 0, Values::isApiV4() // TODO keep only the v4 values after the switch to API v4
            ? std::vector<std::string>{"any", "tiny", "short", "medium", "long", "xl", "platformer"}
            : std::vector<std::string>{});
    std::shared_ptr<EnumSearchSetting> twoPlayerSetting = std::make_shared<EnumSearchSetting>(
        "twoPlayer", std::vector<std::string>{
            "Any", "Not 2P mode", "Only 2P mode"
        }, 0, 0, std::vector<std::string>{
            "any", "no", "only"
        });
    std::shared_ptr<BoolSearchSetting> isInPackSetting = std::make_shared<BoolSearchSetting>("isInPack", false);
    std::shared_ptr<EnumSearchSetting> topSkillsetSetting = std::make_shared<EnumSearchSetting>("topTagID", Skillsets::skillsetNames);
    std::shared_ptr<EnumSearchSetting> hasSkillsetSetting = std::make_shared<EnumSearchSetting>("hasSkillset", Skillsets::skillsetNames);
    // skipping notRatedBy, I don't really think anybody would use this apart from maybe checking theirs? and it would be trickier to implement so nope not now
    std::shared_ptr<BoolSearchSetting> completedSetting = std::make_shared<BoolSearchSetting>("excludeCompleted", false); // special, not included in searchableSettings vector
    std::shared_ptr<BoolSearchSetting> uncompletedSetting = std::make_shared<BoolSearchSetting>("excludeUncompleted", false); // special, not included in searchableSettings vector
    std::shared_ptr<BoolSearchSetting> excludeRatedSetting = std::make_shared<BoolSearchSetting>("excludeRated", false);
    std::shared_ptr<BoolSearchSetting> excludeRatedEnjoymentSetting = std::make_shared<BoolSearchSetting>("excludeRatedEnjoyment", false);
    std::shared_ptr<BoolSearchSetting> excludeUnratedSetting = std::make_shared<BoolSearchSetting>("excludeUnrated", false);
    std::shared_ptr<BoolSearchSetting> excludeUnratedEnjoymentSetting = std::make_shared<BoolSearchSetting>("excludeUnratedEnjoyment", false);
    // V4
    // mode = solo is default because otherwise we get both the 1p and 2p rated versions of the same level in results, leaving it only here for now, won't make it into actual search
    std::shared_ptr<EnumSearchSetting> modeSetting = std::make_shared<EnumSearchSetting>(
        "mode", std::vector<std::string>{
            "Solo", "Two player", "Any"
        }, 0, 0, std::vector<std::string>{
            "solo", "two_player", "any"
        });
    std::shared_ptr<EnumSearchSetting> updateSetting = std::make_shared<EnumSearchSetting>(
        "update", std::vector<std::string>{
            "Any", "1.0", "1.1", "1.2", "1.3", "1.4", "1.5", "1.6", "1.7", "1.8", "1.9", "2.0", "2.1", "2.2"
        }, 0, 0, std::vector<std::string>{
            "any", "1.0", "1.1", "1.2", "1.3", "1.4", "1.5", "1.6", "1.7", "1.8", "1.9", "2.0", "2.1", "2.2"
        });
    std::shared_ptr<RangeSearchSetting<float>> secondsSetting = std::make_shared<RangeSearchSetting<float>>(
        "seconds", 0.0f, 100000.0f, "minSeconds", "maxSeconds", std::vector{0.0f, 0.0f});
    std::shared_ptr<RangeSearchSetting<int>> objectsSetting = std::make_shared<RangeSearchSetting<int>>(
        "objects", 0, 1000000000, "minObjects", "maxObjects", std::vector{0, 0});
    std::shared_ptr<RangeSearchSetting<float>> densitiesSetting = std::make_shared<RangeSearchSetting<float>>(
        "densities", 0.0f, 100000.0f, "minDensity", "maxDensity", std::vector{0.0f, 0.0f});
    std::vector<std::shared_ptr<ISetting>> settings = {
        sortSetting, sortDirectionSetting, levelNameSetting, creatorNameSetting, songNameSetting,
        ratingsSetting, enjoymentsSetting, enjoymentsCountSetting, deviationsSetting, ratingsCountSetting,
        difficultySetting, idsRangeSetting, lengthSetting, twoPlayerSetting, isInPackSetting, topSkillsetSetting,
        hasSkillsetSetting, completedSetting, uncompletedSetting, excludeRatedSetting,
        excludeRatedEnjoymentSetting, excludeUnratedSetting, excludeUnratedEnjoymentSetting, modeSetting, updateSetting,
        secondsSetting, objectsSetting, densitiesSetting
    };
    std::vector<std::shared_ptr<ISetting>> searchableSettings = {
        sortSetting, sortDirectionSetting, levelNameSetting, creatorNameSetting, songNameSetting,
        ratingsSetting, enjoymentsSetting, enjoymentsCountSetting, deviationsSetting, ratingsCountSetting,
        difficultySetting, idsRangeSetting, lengthSetting, twoPlayerSetting, isInPackSetting, topSkillsetSetting,
        hasSkillsetSetting, excludeRatedSetting, excludeRatedEnjoymentSetting, excludeUnratedSetting,
        excludeUnratedEnjoymentSetting, modeSetting, updateSetting, secondsSetting, objectsSetting, densitiesSetting
    };
    // current search specific things
    int apiPagesFetched = 0;
    std::string lastSearchParameters;
    std::vector<int> results;
    long long totalApiResultsCount = 0;
    int apiResultsProcessedCount = 0;
    async::TaskHolder<web::WebResponse> searchTaskHolder;
    bool searching = false;

    std::string createSearchParametersString();
    std::string createFullSearchQuery(const std::string& queryParameters);
    GJSearchObject* createGJSearchObjectFromIndex(unsigned long long firstIndex, std::vector<int> filteredResults) const;
    void getSearchResultsForPage(int pageNumber, GDDLLevelBrowserLayer* callingLayer, ILoadingCircleHaver* loadingCircleHaver);
    Result<std::vector<int>> parseApiResponse(const std::string& response);
    std::vector<int> filterResults(std::vector<int> parsedResponse, bool includeCompleted, bool includeUncompleted);
    bool isPageReady(int pageNumber, const std::vector<int>& filteredResults) const;
    std::function<void(web::WebResponse)> getSearchLambda(int requestedPage, const Ref<GDDLLevelBrowserLayer>& callingLayer, ILoadingCircleHaver* loadingCircleHaver);
    void forwardToLevelBrowser(GJSearchObject* gjSearchObject, GDDLLevelBrowserLayer* callingLayer, int actualPageNumber, ILoadingCircleHaver*
                               loadingCircleHaver);
    void endSearch(ILoadingCircleHaver* loadingCircleHaver);

public:
    SearchObject() = default;

    // settings handling
    void loadSettings();
    void saveSettings();
    void resetToDefaults();

    // search handling
    void performInitialSearch(ILoadingCircleHaver* loadingCircleHaver);
    void requestSearchPage(int pageNumber, GDDLLevelBrowserLayer* callingLayer);
    void cancelSearch();

    int getTotalApiResultsCount();
    int getTotalApiResultsPageCount();
    int getPageCountOf(const std::vector<int>& vec);
    std::string getPageCountText(int pageNumber);
    bool shouldShowRightArrow(int pageNumber);
    bool isSearching();

    std::shared_ptr<EnumSearchSetting> getSortSetting();
    std::shared_ptr<EnumSearchSetting> getSortDirectionSetting();
    std::shared_ptr<TextSearchSetting> getLevelNameSetting();
    std::shared_ptr<TextSearchSetting> getCreatorNameSetting();
    std::shared_ptr<TextSearchSetting> getSongNameSetting();
    std::shared_ptr<RangeSearchSetting<int>> getRatingsSetting();
    std::shared_ptr<RangeSearchSetting<float>> getEnjoymentsSetting();
    std::shared_ptr<RangeSearchSetting<int>> getEnjoymentsCountSetting();
    std::shared_ptr<RangeSearchSetting<float>> getDeviationsSetting();
    std::shared_ptr<RangeSearchSetting<int>> getRatingsCountSetting();
    std::shared_ptr<EnumSearchSetting> getDifficultySetting();
    std::shared_ptr<RangeSearchSetting<int>> getIdsRangeSetting();
    std::shared_ptr<EnumSearchSetting> getLengthSetting();
    std::shared_ptr<EnumSearchSetting> getTwoPlayerSetting();
    std::shared_ptr<BoolSearchSetting> getIsInPackSetting();
    std::shared_ptr<EnumSearchSetting> getTopSkillsetSetting();
    std::shared_ptr<EnumSearchSetting> getHasSkillsetSetting();
    std::shared_ptr<BoolSearchSetting> getCompletedSetting();
    std::shared_ptr<BoolSearchSetting> getUncompletedSetting();
    std::shared_ptr<BoolSearchSetting> getExcludeRatedSetting();
    std::shared_ptr<BoolSearchSetting> getExcludeRatedEnjoymentSetting();
    std::shared_ptr<BoolSearchSetting> getExcludeUnratedSetting();
    std::shared_ptr<BoolSearchSetting> getExcludeUnratedEnjoymentSetting();
    std::shared_ptr<EnumSearchSetting> getModeSetting();
    std::shared_ptr<EnumSearchSetting> getUpdateSetting();
    std::shared_ptr<RangeSearchSetting<float>> getSecondsSetting();
    std::shared_ptr<RangeSearchSetting<int>> getObjectsSetting();
    std::shared_ptr<RangeSearchSetting<float>> getDensitiesSetting();
};


#endif //GDDLINTEGRATION_SEARCHOBJECT_H
