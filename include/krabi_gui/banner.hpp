// Banner shown on every page: what the robot is doing, and whether it is ready.
//
// No Slint and no ROS here, so that the rules can be tested alone (test/test_banner.cpp).
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace krabi_gui
{

struct Banner
{
  std::string text;
  // grey, wait (yellow, blinking), busy, ready, error, match, end
  std::string kind;

  bool operator==(const Banner & other) const = default;
};

/// "recalage: 2/3 wall Y_MIN 0.10" -> {"recalage", "2/3 wall Y_MIN 0.10"}.
std::pair<std::string, std::string> split_state(const std::string & raw);

/// alive: the robot published its state recently, and is not being restarted.
/// errors: ROS diagnostics in error, "name : message".
Banner banner(
  bool alive, const std::string & raw_state, bool tirette_inserted,
  const std::vector<std::string> & errors);

/// Allow a recalage with or without the tirette, not during an action, init or match.
bool can_recalage(bool alive, const std::string & raw_state);

/// Forbid restarting the robot during a match, unless it is silent (crashed).
bool can_restart(bool alive, const std::string & raw_state);

}  // namespace krabi_gui
