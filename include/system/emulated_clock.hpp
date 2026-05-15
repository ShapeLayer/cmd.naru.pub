#pragma once

#include <string>

namespace cmd {

class EmulatedClock {
  public:
    EmulatedClock();

    std::string dateString() const;
    std::string timeString() const;
    bool setDateFromIso(const std::string& value);

  private:
    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);

  private:
    int year_;
    int month_;
    int day_;
    int hour_;
    int minute_;
    int second_;
  };

}  // namespace cmd
