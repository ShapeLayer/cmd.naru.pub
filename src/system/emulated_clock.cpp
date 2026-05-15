#include "system/emulated_clock.hpp"

#include <ctime>
#include <iomanip>
#include <sstream>

namespace cmd {

  EmulatedClock::EmulatedClock() {
    std::time_t t = std::time(nullptr);
    std::tm tmNow{};
#if defined(_WIN32)
    localtime_s(&tmNow, &t);
#else
    localtime_r(&t, &tmNow);
#endif
    year_ = tmNow.tm_year + 1900;
    month_ = tmNow.tm_mon + 1;
    day_ = tmNow.tm_mday;
    hour_ = tmNow.tm_hour;
    minute_ = tmNow.tm_min;
    second_ = tmNow.tm_sec;
  }

  std::string EmulatedClock::dateString() const {
    std::ostringstream oss;
    oss << std::setw(4) << std::setfill('0') << year_ << "-"
        << std::setw(2) << std::setfill('0') << month_ << "-"
        << std::setw(2) << std::setfill('0') << day_;
    return oss.str();
  }

  std::string EmulatedClock::timeString() const {
    std::ostringstream oss;
    oss << std::setw(2) << std::setfill('0') << hour_ << ":"
        << std::setw(2) << std::setfill('0') << minute_ << ":"
        << std::setw(2) << std::setfill('0') << second_;
    return oss.str();
  }

  bool EmulatedClock::setDateFromIso(const std::string& value) {
    if (value.size() != 10 || value[4] != '-' || value[7] != '-') {
      return false;
    }

    for (std::size_t i = 0; i < value.size(); ++i) {
      if (i == 4 || i == 7) {
        continue;
      }
      if (value[i] < '0' || value[i] > '9') {
        return false;
      }
    }

    const int y = std::stoi(value.substr(0, 4));
    const int m = std::stoi(value.substr(5, 2));
    const int d = std::stoi(value.substr(8, 2));

    if (m < 1 || m > 12) {
      return false;
    }
    if (d < 1 || d > daysInMonth(y, m)) {
      return false;
    }

    year_ = y;
    month_ = m;
    day_ = d;
    return true;
  }

  bool EmulatedClock::isLeapYear(int year) {
    if (year % 400 == 0) {
      return true;
    }
    if (year % 100 == 0) {
      return false;
    }
    return year % 4 == 0;
  }

  int EmulatedClock::daysInMonth(int year, int month) {
    static const int kDaysByMonth[12] = {
      31, 28, 31, 30, 31, 30,
      31, 31, 30, 31, 30, 31
    };
    if (month == 2 && isLeapYear(year)) {
      return 29;
    }
    return kDaysByMonth[month - 1];
  }

}  // namespace cmd
