#include "krabi_gui/banner.hpp"

#include <algorithm>
#include <array>

namespace krabi_gui
{

namespace
{

// Pre-match states in which the robot accepts a recalage (see goal_strategy, pre_match_state)
constexpr std::array<const char *, 3> kIdleStates = {"wait_tirette_in", "ready", "recalage_failed"};

std::string strip(const std::string & s)
{
  const char * ws = " \t\r\n\f\v";
  const auto first = s.find_first_not_of(ws);
  if (first == std::string::npos) {
    return "";
  }
  const auto last = s.find_last_not_of(ws);
  return s.substr(first, last - first + 1);
}

}  // namespace

std::pair<std::string, std::string> split_state(const std::string & raw)
{
  const auto colon = raw.find(':');
  if (colon == std::string::npos) {
    return {strip(raw), ""};
  }
  return {strip(raw.substr(0, colon)), strip(raw.substr(colon + 1))};
}

Banner banner(
  bool alive, const std::string & raw_state, bool tirette_inserted,
  const std::vector<std::string> & errors)
{
  const auto [state, detail] = split_state(raw_state);
  const std::string suffix = detail.empty() ? "" : " — " + detail;

  if (!alive || state.empty()) {
    return {"ROBOT DÉMARRE…", "grey"};
  }
  if (state == "match") {
    return {"MATCH EN COURS", "match"};
  }
  if (state == "end") {
    return {"MATCH TERMINÉ — RESTART COLOR", "end"};
  }
  if (state == "init") {
    return {"INITIALISATION…", "busy"};
  }
  if (state == "recalage") {
    return {"RECALAGE EN COURS" + suffix, "busy"};
  }
  if (state == "recalage_failed") {
    return {"PAS PRÊT : " + (detail.empty() ? std::string("recalage échoué") : detail), "error"};
  }
  if (state == "wait_tirette_in" || (state == "ready" && !tirette_inserted)) {
    return {"TIRETTE EN ATTENTE" + suffix, "wait"};
  }
  if (state == "ready") {
    if (!errors.empty()) {
      const std::string more =
        errors.size() > 1 ? " (+" + std::to_string(errors.size() - 1) + ")" : "";
      return {"PAS PRÊT : " + errors.front() + more, "error"};
    }
    return {"ROBOT PRÊT" + suffix, "ready"};
  }
  return {raw_state, "grey"};
}

bool can_recalage(bool alive, const std::string & raw_state)
{
  const std::string state = split_state(raw_state).first;
  return alive && std::find(kIdleStates.begin(), kIdleStates.end(), state) != kIdleStates.end();
}

bool can_restart(bool alive, const std::string & raw_state)
{
  return !(alive && split_state(raw_state).first == "match");
}

}  // namespace krabi_gui
