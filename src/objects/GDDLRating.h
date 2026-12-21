#ifndef GDDLRATING_H
#define GDDLRATING_H

#include <matjson.hpp>

class GDDLRating {
public:
    explicit GDDLRating(const matjson::Value& levelData);

    GDDLRating() = default;

    float rating;
    int roundedRating;
    int defaultRating;
    float enjoyment;
    double deviation;
    int ratingCount;
    int enjoymentCount;
    int submissionCount;
    std::string showcaseVideoID;

    static GDDLRating createInvalid();

    bool isInvalid() const;
};


#endif //GDDLRATING_H
