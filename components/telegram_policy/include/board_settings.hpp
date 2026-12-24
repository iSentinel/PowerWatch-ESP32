#pragma once
#include "bot_commands.hpp"
#include "quiet_hours.hpp"
#include "voltage_level.hpp"
#include <optional>

namespace powerwatch {
// When the channel gets messages. Both are off by default.
struct ChannelTimes {
    QuietHours quiet{};      // new messages make no sound
    int report_minute = -1;  // evening message, minutes from midnight in Kyiv
};

// The settings that an admin can change with a command.
struct BoardSettings {
    VoltageLimits limits{};
    ChannelTimes times{};
};

// What was changed in Telegram. An empty value follows the firmware.
struct SettingsChanges {
    std::optional<VoltageLimits> limits;
    std::optional<QuietHours> quiet;
    std::optional<int> report_minute;
};

// Copy for the settings memory. restore_changes: false when it is damaged;
// out then stays as it was.
using SettingsRecord = std::array<std::int32_t, 9>;
SettingsRecord changes_record(const SettingsChanges& changes);
bool restore_changes(const SettingsRecord& record, SettingsChanges& out);

// The settings in use: from the firmware, with the changes from Telegram.
class SettingsEditor {
public:
    using Save = bool (*)(const SettingsRecord&);
    using Text = std::array<char, 960>;

    // firmware: the values without any change. saved: changes from before.
    void begin(const BoardSettings& firmware, const SettingsChanges& saved);

    BoardSettings now() const;

    // Runs a command from is_setting and returns the answer with all values.
    // A change is saved first; when that fails, nothing is changed. The text
    // points into out.
    std::string_view answer(BotCommandKind kind, std::string_view argument, Save save, Text& out);

private:
    std::string_view result(BotCommandKind kind, std::string_view argument, Save save);

    BoardSettings firmware_{};
    SettingsChanges changes_{};
};
}  // namespace powerwatch
