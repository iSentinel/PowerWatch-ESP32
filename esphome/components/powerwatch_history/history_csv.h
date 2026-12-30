#pragma once

#include "measurement_runtime.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace esphome::powerwatch_history {
using powerwatch::MainsState;
using powerwatch::MeasurementSnapshot;

inline constexpr char HEADER[] = "utc,boot_id,uptime_ms,l1_v,l2_v,l3_v,supply\n";

struct Record {
  char file[16]{};
  char line[128]{};
  MainsState state{MainsState::unknown};
};

inline const char *label(MainsState state) {
  switch (state) {
    case MainsState::present: return "present";
    case MainsState::partial: return "partial";
    case MainsState::absent: return "absent";
    default: return "unknown";
  }
}

// The worker snapshot already excludes stale and disconnected measurements.
// Keep real zeroes. Blank cells are missing observations, never inferred cuts.
inline bool encode(Record &out, const MeasurementSnapshot &sample, std::time_t utc,
                   unsigned boot, unsigned long long uptime) {
  char stamp[24]{};
  if (utc != 0) {
    std::tm tm{};
    if (!gmtime_r(&utc, &tm) ||
        !std::strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%SZ", &tm) ||
        !std::strftime(out.file, sizeof(out.file), "%Y%m%d.CSV", &tm))
      return false;
  } else {
    std::strcpy(out.file, "UNSYNC.CSV");
  }
  const auto &obs = sample.observation;
  const bool received = obs.received && !sample.locked;
  char cells[3][12]{};
  out.state = sample.state;
  for (unsigned i = 0; i < 3; ++i) {
    const auto &p = obs.phases[i];
    if (received && p.valid && std::isfinite(p.volts) && p.volts >= 0 && p.volts <= 400)
      std::snprintf(cells[i], sizeof(cells[i]), "%.1f", p.volts);
    else
      out.state = MainsState::unknown;
  }
  const int n = std::snprintf(out.line, sizeof(out.line), "%s,%08x,%llu,%s,%s,%s,%s\n",
                              stamp, boot, uptime, cells[0], cells[1], cells[2], label(out.state));
  return n > 0 && static_cast<size_t>(n) < sizeof(out.line);
}

inline bool append_row(std::FILE *file, const char *line) {
  if (std::fseek(file, 0, SEEK_END) != 0) return false;
  const long length = std::ftell(file);
  if (length < 0) return false;
  if (length == 0) {
    if (std::fputs(HEADER, file) < 0) return false;
  } else {
    char header[sizeof(HEADER)]{};
    if (std::fseek(file, 0, SEEK_SET) != 0 ||
        std::fread(header, 1, sizeof(HEADER) - 1, file) != sizeof(HEADER) - 1 ||
        std::strcmp(header, HEADER) != 0 || std::fseek(file, length - 1, SEEK_SET) != 0)
      return false;
    const int last = std::fgetc(file);
    if (last == EOF || std::fseek(file, 0, SEEK_END) != 0) return false;
    // Separate a torn final record without truncating any historical data.
    if (last != '\n' && std::fputc('\n', file) == EOF) return false;
  }
  return std::fputs(line, file) >= 0 && std::fflush(file) == 0 && !std::ferror(file);
}

struct Cadence {
  unsigned long long next_ms{};
  MainsState previous{MainsState::unknown};
  bool failed{false};
  bool synced{false};

  bool due(unsigned long long now, MainsState state, bool clock_set) const {
    return now >= next_ms || (!failed && (state != previous || synced != clock_set));
  }

  void finish(unsigned long long now, MainsState state, bool clock_set, bool success) {
    previous = state;
    synced = clock_set;
    failed = !success;
    next_ms = now + 60000;
  }
};
}  // namespace esphome::powerwatch_history
