#include "krabi_gui/pre_match.hpp"

#include <chrono>
#include <utility>

namespace krabi_gui
{

double PreMatch::steady_seconds()
{
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

PreMatch::PreMatch(
  std::function<bool()> tirette_inserted, std::function<std::vector<std::string>()> errors,
  Clock clock)
: tirette_inserted_(std::move(tirette_inserted)),
  errors_(std::move(errors)),
  clock_(std::move(clock))
{
  refresh();
}

bool PreMatch::alive() const
{
  return !restart_at_ && last_state_ && clock_() - *last_state_ < kSilenceS;
}

void PreMatch::on_state(const std::string & state)
{
  const double now = clock_();
  if (restart_at_) {
    // Until it goes silent, this is still the old stack talking
    const bool silent = !last_state_ || now - *last_state_ >= kSilenceS;
    if (silent || now - *restart_at_ > kRestartS) {
      restart_at_.reset();
      if (!silent && !pose_) {  // the old stack is still there
        pose_ = pose_before_restart_;
      }
    }
  }
  last_state_ = now;
  if (!restart_at_) {
    if (state != state_) {
      message_.clear();
    }
    state_ = state;
  }
  refresh();
}

void PreMatch::on_pose(double x, double y, double theta)
{
  pose_ = std::array<double, 3>{x, y, theta};
}

void PreMatch::on_answer(bool success, const std::string & message)
{
  message_ = success ? "" : message;
}

void PreMatch::refresh()
{
  // A robot which never published its state (older goal_strategy) cannot show that it
  // restarted: do not hide its colour and tirette for ever.
  if (restart_at_ && !last_state_ && clock_() - *restart_at_ > kRestartS) {
    restart_at_.reset();
  }
  const bool is_alive = alive();
  banner_ = krabi_gui::banner(is_alive, state_, tirette_inserted_(), errors_());
  can_recalage_ = krabi_gui::can_recalage(is_alive, state_);
  can_restart_ = krabi_gui::can_restart(is_alive, state_);
}

void PreMatch::start_recalage()
{
  if (can_recalage_) {
    message_.clear();
    if (on_recalage_requested) {
      on_recalage_requested();
    }
  }
}

void PreMatch::restart()
{
  if (!can_restart_) {
    return;
  }
  restart_at_ = clock_();
  state_.clear();
  // The new stack sends its own pose, or none if its recalage file is wrong
  pose_before_restart_ = pose_;
  pose_.reset();
  message_.clear();
  refresh();
  if (on_restart_requested) {
    on_restart_requested();
  }
}

}  // namespace krabi_gui
