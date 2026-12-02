#include "Reporter.h"

void Reporter::report(const LogMessage& message, std::source_location location) {
    // get just the filename itself
    const std::filesystem::path locationPath = std::filesystem::path(location.file_name());
    const std::string filename = locationPath.filename().generic_string();
    // just the function name, then assemble into filename::function, could be better but it's good enough
    const std::string fullFunctionName = location.function_name();
    const int funNameStart = fullFunctionName.find("::") + 2;
    const int funNameEnd = std::min(fullFunctionName.find('(', funNameStart), fullFunctionName.find('<', funNameStart));
    const std::string funName = fullFunctionName.substr(funNameStart, funNameEnd - funNameStart);
    // put it together
    const std::string locationStr = fmt::format("{}::{}:{}", filename, funName, location.line());
    auto icon = NotificationIcon::None;
    // extra content
    std::string details;
    if (!message.getExtraParams().empty()) {
        details = "{";
        for (const auto& [key, value] : message.getExtraParams()) {
            details += key;
            details += ':';
            details += value;
            details += ',';
        }
        details.pop_back();
        details += '}';
    }
    switch (message.getSeverity()) {
        case Severity::Info:
            log::info("{}: {} {}", locationStr, message.getLogContent(), details);
            icon = NotificationIcon::Info;
        break;
        case Severity::Warning:
            log::warn("{}: {} {}", locationStr, message.getLogContent(), details);
            icon = NotificationIcon::Warning;
        break;
        case Severity::Error:
            log::error("{}: {} {}", locationStr, message.getLogContent(), details);
            icon = NotificationIcon::Error;
        break;
        default:
            log::error("[REACHED DEFAULT] {}: {}", locationStr, message.getLogContent());
        break;
    }
    if (message.showToast()) {
        Notification::create(message.getNotificationContent(), icon, message.getSeverity() == Severity::Error ? 3 : 2)->show();
    }
}
