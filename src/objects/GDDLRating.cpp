#include "GDDLRating.h"

#include <cmath>

#include "Values.h"

GDDLRating::GDDLRating(const matjson::Value& levelData) {
    // TODO remove after API v4
    if (Values::isApiV4()) {
        this->rating = levelData["rating"].asFloat().unwrapOr(-1.0f);
        this->defaultRating = levelData["defaultRating"].asInt().unwrapOr(-1);
        this->enjoyment = levelData["enjoyment"].asFloat().unwrapOr(-1.0f);
        this->deviation = levelData["deviation"].asDouble().unwrapOr(0.0);
        this->ratingCount = levelData["ratingCount"].asInt().unwrapOr(0);
        this->enjoymentCount = levelData["enjoymentCount"].asInt().unwrapOr(0);
        this->submissionCount = levelData["submissionCount"].asInt().unwrapOr(0);
        const matjson::Value& meta = levelData["Meta"];
        this->showcaseVideoID = meta.isObject() ? meta["showcase"].asString().unwrapOr("") : "";
    } else {
        this->rating = levelData["Rating"].asFloat().unwrapOr(-1.0f);
        this->defaultRating = levelData["DefaultRating"].asInt().unwrapOr(-1);
        this->enjoyment = levelData["Enjoyment"].asFloat().unwrapOr(-1.0f);
        this->deviation = levelData["Deviation"].asDouble().unwrapOr(0.0);
        this->ratingCount = levelData["RatingCount"].asInt().unwrapOr(0);
        this->enjoymentCount = levelData["EnjoymentCount"].asInt().unwrapOr(0);
        this->submissionCount = levelData["SubmissionCount"].asInt().unwrapOr(0);
        this->showcaseVideoID = levelData["Showcase"].asString().unwrapOr("");
    }
    this->roundedRating = static_cast<int>(std::round(this->rating));
}

GDDLRating GDDLRating::createInvalid() {
    auto rating = GDDLRating();
    rating.ratingCount = -1;
    return rating;
}

bool GDDLRating::isInvalid() const {
    return ratingCount == -1;
}
