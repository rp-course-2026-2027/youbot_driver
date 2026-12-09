#include "generic/Time.hpp"

#include <ctime>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace youbot {
namespace {

std::tm localTime(std::chrono::system_clock::time_point time) {
  const std::time_t seconds = std::chrono::system_clock::to_time_t(time);
  std::tm local{};
  if (::localtime_r(&seconds, &local) == nullptr) {
    throw std::runtime_error("Could not convert system time to local time");
  }
  return local;
}

} // namespace

std::string formatLocalDateTime(std::chrono::system_clock::time_point time) {
  const auto local = localTime(std::chrono::floor<std::chrono::seconds>(time));
  std::ostringstream out;
  out.imbue(std::locale::classic());
  out << std::put_time(&local, "%Y-%b-%d %H:%M:%S");
  return out.str();
}

std::chrono::microseconds localTimeOfDay(std::chrono::system_clock::time_point time) {
  const auto wholeSeconds = std::chrono::floor<std::chrono::seconds>(time);
  const auto local = localTime(wholeSeconds);
  return std::chrono::hours(local.tm_hour) + std::chrono::minutes(local.tm_min)
       + std::chrono::seconds(local.tm_sec)
       + std::chrono::duration_cast<std::chrono::microseconds>(time - wholeSeconds);
}

} // namespace youbot
