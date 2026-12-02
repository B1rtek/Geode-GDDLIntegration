#ifndef GDDLINTEGRATION_LOGMESSAGE_H
#define GDDLINTEGRATION_LOGMESSAGE_H

#include <utility>
#include <Geode/Geode.hpp>

using namespace geode::prelude;

class LogMessage {
protected:
    Severity severity;
    std::string message;
    bool toast;
    std::map<std::string, std::string> extraParams{};
public:
    LogMessage(const Severity severity, std::string message, const bool toast = true) : severity(severity), message(std::move(message)), toast(toast) {}
    virtual ~LogMessage() = default;

    LogMessage& with(const std::string& key, std::string value);
    virtual std::string getLogContent() const;
    virtual std::string getNotificationContent() const;

    bool showToast() const;
    Severity getSeverity() const;
    std::map<std::string, std::string> getExtraParams() const;
};


#endif //GDDLINTEGRATION_LOGMESSAGE_H
