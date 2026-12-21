#include "Submission.h"

#include <Utils.h>
#include <Values.h>

/**
 * request (v3)
 * {
 *  "levelID":341613,
 *  "rating":2,
 *  "enjoyment":6,
 *  "refreshRate":60,
 *  "device":1, - 1 for pc, 2 for mobile
 *  "proof":"https://youtu.be/3-BUEoH9WBs",
 *  "isProofPrivate":false,
 *  "progress":100,
 *  "attempts":403,
 *  "isSolo":true - default for both 1p and 2p levels
 *  "secondPlayerID": int, - left out if not specified
 *  "status": "beaten" | "beating" | "hold" | "dropped" | "ptb"
 *  }
 *
 *  response (v3)
 *  {
 *   "LevelID":341613,
 *   "Rating":2,
 *   "Enjoyment":6,
 *   "RefreshRate":60,
 *   "Device":"Mobile",
 *   "Proof": null,
 *   "IsSolo":true,
 *   "SecondPlayerID: null,
 *   "Progress": 100,
 *   "Attempts": 69,
 *   "status": "dropped"
 *  }
 *
 *  response (V4) - same as request except for req/res levelID/levelId and secondPlayerID/secondPlayerId
 *  {
 *   "id":730085,
 *   "userId":955,
 *   "levelId":"019ad156-...", (UUID)
 *   "rating":2,
 *   "enjoyment":8,
 *   "device":"mobile",
 *   "refreshRate":60,
 *   "attempts":3457,
 *   "progress":100,
 *   "isSolo":true,
 *   "proof":null,
 *   "isProofPrivate":true,
 *   "secondPlayerId":null,
 *   "flags":0,
 *   "status":"beaten",
 *   "weight":1
 *  }
 */
// TODO update the comment after V4
Submission::Submission(matjson::Value json, bool request) {
    const bool v4Response = !request && Values::isApiV4();
    if (request || v4Response) {
        this->levelID = request ? json["levelID"].asInt().unwrapOr(-1) : -1; // UUID in V4 responses, unused anyway
        this->rating = json["rating"].asInt().unwrapOr(0);
        this->enjoyment = json["enjoyment"].asInt().unwrapOr(-1);
        this->refreshRate = json["refreshRate"].asInt().unwrapOr(-1);
        this->device = json["device"].asString().unwrapOr("pc") == "pc" ? 1 : 2;
        this->proof = json["proof"].asString().unwrapOr("");
        this->proofPrivate = json["isProofPrivate"].asBool().unwrapOr(false);
        this->progress = json["progress"].asInt().unwrapOr(-1);
        this->attempts = json["attempts"].asInt().unwrapOr(-1);
        this->isSolo = json["isSolo"].asBool().unwrapOr(true);
        this->secondPlayerID = !this->isSolo ? json[request ? "secondPlayerID" : "secondPlayerId"].asInt().unwrapOr(-1) : -1;
    } else {
        this->levelID = json["LevelID"].asInt().unwrapOr(-1);
        this->rating = json["Rating"].asInt().unwrapOr(0);
        this->enjoyment = json["Enjoyment"].asInt().unwrapOr(-1);
        this->refreshRate = json["RefreshRate"].asInt().unwrapOr(-1);
        this->device = json["Device"].asString().unwrapOr("pc") == "pc" ? 1 : 2;
        this->proof = json["Proof"].asString().unwrapOr("");
        // 0/1 like IsSolo
        this->proofPrivate = json["IsProofPrivate"].isNumber() ? json["IsProofPrivate"].asInt().unwrapOr(0) != 0 : json["IsProofPrivate"].asBool().unwrapOr(false);
        this->isSolo = json["IsSolo"].isNumber() ? json["IsSolo"].asInt().unwrapOr(1) != 0 : json["IsSolo"].asBool().unwrapOr(true);
        this->secondPlayerID = json["SecondPlayerID"].asInt().unwrapOr(-1);
        this->progress = json["Progress"].asInt().unwrapOr(-1);
        this->attempts = json["Attempts"].asInt().unwrapOr(-1);
    }
    const std::string statusString = json["status"].asString().unwrapOr("beaten");
    const auto pos = std::ranges::find(statusValue, statusString);
    if (pos == statusValue.end()) {
        this->status = 0; // assume beaten as fallback
    } else {
        this->status = pos - statusValue.begin();
    }
}

bool Submission::isEmpty() const {
    return this->progress == -1;
}

bool Submission::isProofPrivate() const {
    return this->proofPrivate;
}

std::string Submission::describe() const {
    std::string description;
    if (this->rating != 0) {
        description += "Tier <cr>" + std::to_string(this->rating) + "</c>, ";
    } else {
        description += "No rating, ";
    }
    if (this->enjoyment != -1) {
        description += "enjoyment <cg>" + std::to_string(this->enjoyment) + "</c>, ";
    } else {
        description += "no enjoyment, ";
    }
    std::string deviceStr = this->device == 1 ? "PC" : "mobile";
    description += "achieved on <cb>" + deviceStr + "</c>";
    if (this->refreshRate != -1) {
        description += " on <cb>" + std::to_string(this->refreshRate) + "</c> fps, ";
    } else {
        description += ", ";
    }
    description += "progress <co>" + std::to_string(this->progress) + "%</c>";
    if (this->progress != 100) {
        description += " (marked as <co>" + statusDisplay[this->status] + "</c>)";
    }
    if (this->attempts != -1) {
        description += " in <cp>" + std::to_string(this->attempts) + "</c> attempts";
    }
    description += ".";
    return description;
}
