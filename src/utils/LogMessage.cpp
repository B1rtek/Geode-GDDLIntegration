#include "LogMessage.h"

#include <utility>

LogMessage& LogMessage::with(const std::string& key, std::string value) {
    extraParams[key] = std::move(value);
    return *this;
}

std::string LogMessage::getLogContent() const {
    return message;
}

std::string LogMessage::getNotificationContent() const {
    return message.substr(0, 64);
}

bool LogMessage::showToast() const {
    return this->toast;
}

Severity LogMessage::getSeverity() const {
    return this->severity;
}

std::map<std::string, std::string> LogMessage::getExtraParams() const {
    return this->extraParams;
}
