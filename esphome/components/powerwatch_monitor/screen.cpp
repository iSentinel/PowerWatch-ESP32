#include "screen.h"

#include <cstring>

namespace esphome::powerwatch_monitor {

using powerwatch::MonitorModel;
using powerwatch::MonitorStatus;
using powerwatch::TelegramBadge;
using powerwatch::VoltageLevel;

static const Color WHITE(255, 255, 255);
static const Color GREY(150, 155, 160);
static const Color GREEN(60, 220, 100);
static const Color AMBER(255, 180, 0);
static const Color RED(255, 70, 60);
static const Color PANEL(28, 34, 42);
static const int MARGIN = 6;

const char *status_text(MonitorStatus status) {
  switch (status) {
    case MonitorStatus::present:
      return "Є світло";
    case MonitorStatus::partial:
      return "Не всі фази";
    case MonitorStatus::absent:
      return "Немає світла";
    case MonitorStatus::suspected_outage:
      return "Нема світла?";
    case MonitorStatus::pending:
      return "Перевіряю";
    default:
      return "Немає даних";
  }
}

static Color status_color(MonitorStatus status) {
  switch (status) {
    case MonitorStatus::present:
      return GREEN;
    case MonitorStatus::absent:
      return RED;
    case MonitorStatus::unknown:
      return GREY;
    default:
      return AMBER;
  }
}

static Color telegram_color(TelegramBadge badge) {
  switch (badge) {
    case TelegramBadge::working:
      return GREEN;
    case TelegramBadge::locked:
      return RED;
    default:
      return AMBER;
  }
}

// Low and high voltage stand out; a missing reading is grey.
static Color voltage_color(VoltageLevel level) {
  switch (level) {
    case VoltageLevel::normal:
      return WHITE;
    case VoltageLevel::low:
    case VoltageLevel::high:
      return AMBER;
    case VoltageLevel::absent:
      return RED;
    default:
      return GREY;
  }
}

// The start time is shown only for a known power state.
static bool has_start_time(const MonitorModel &model) {
  return model.since[0] != '\0' && model.status != MonitorStatus::unknown && model.status != MonitorStatus::pending;
}

static void draw_phase(display::Display &it, const MonitorModel &model, int phase, int top, int height,
                       font::Font *small_font, font::Font *large_font) {
  const int middle = top + height / 2;
  const char *volts = model.voltage[phase].data();          // "229.4 V"
  const int digits = static_cast<int>(strcspn(volts, " "));  // without the Latin "V"
  it.filled_rectangle(MARGIN, top, it.get_width() - 2 * MARGIN, height, PANEL);
  it.printf(2 * MARGIN, middle, small_font, GREY, display::TextAlign::CENTER_LEFT, "L%d", phase + 1);
  it.printf(it.get_width() - 2 * MARGIN, middle, large_font, voltage_color(model.level[phase]),
            display::TextAlign::CENTER_RIGHT, "%.*s В", digits, volts);
}

void draw_screen(display::Display &it, const MonitorModel &model, const char *schedule, font::Font *small_font,
                 font::Font *large_font) {
  const int line = small_font->get_height();
  const int since_top = MARGIN + large_font->get_height() + MARGIN / 2;
  const int schedule_height = schedule[0] == '\0' ? 0 : line;
  const int phases_top = since_top + line + schedule_height + MARGIN / 2;
  const int footer_top = it.get_height() - MARGIN - line;
  const int row = (footer_top - phases_top) / 3;

  it.print(MARGIN, MARGIN, large_font, status_color(model.status), status_text(model.status));
  if (has_start_time(model))
    it.printf(MARGIN, since_top, small_font, GREY, "з %s", model.since.data());
  it.print(MARGIN, since_top + line, small_font, WHITE, schedule);
  for (int phase = 0; phase < 3; phase++)
    draw_phase(it, model, phase, phases_top + phase * row, row - MARGIN, small_font, large_font);

  it.print(MARGIN, footer_top, small_font, model.network ? GREEN : RED, model.network ? "Wi-Fi" : "Немає Wi-Fi");
  if (model.telegram != TelegramBadge::off)
    it.print(it.get_width() - MARGIN, footer_top, small_font, telegram_color(model.telegram),
             display::TextAlign::TOP_RIGHT, "TG");
}

}  // namespace esphome::powerwatch_monitor
