// Pre-match state of the robot, recalage and restart. UI thread only, no Slint, no ROS.
#pragma once

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "krabi_gui/banner.hpp"

namespace krabi_gui
{

class PreMatch
{
public:
  using Clock = std::function<double()>;  // seconds

  static constexpr double kSilenceS = 3.0;   // the robot repeats its state at 1 Hz
  static constexpr double kRestartS = 20.0;  // no silence seen by then: the restart did not work

  PreMatch(
    std::function<bool()> tirette_inserted,
    std::function<std::vector<std::string>()> errors,
    Clock clock = steady_seconds);

  // The GUI asks the robot, the owner of this object forwards the request
  std::function<void()> on_recalage_requested;
  std::function<void()> on_restart_requested;

  // ── Inputs ──────────────────────────────────────────────────────────────
  void on_state(const std::string & state);
  void on_pose(double x, double y, double theta);
  void on_answer(bool success, const std::string & message);

  /// Recompute the banner: call it often (time passes, tirette and diagnostics change).
  void refresh();

  // ── Actions ─────────────────────────────────────────────────────────────
  void start_recalage();
  /// RESTART COLOR: new ROS stack, so forget everything the old one said.
  void restart();

  // ── Outputs ─────────────────────────────────────────────────────────────
  const Banner & banner() const {return banner_;}
  bool can_recalage() const {return can_recalage_;}
  bool can_restart() const {return can_restart_;}
  /// RESTART COLOR asked, the old stack may still be talking: do not trust it.
  bool restarting() const {return restart_at_.has_value();}
  /// Tell whether the robot said where to put it (not if its recalage file is wrong).
  bool has_pose() const {return pose_.has_value() && !restarting();}
  double pose_x() const {return pose_ ? (*pose_)[0] : 0.0;}
  double pose_y() const {return pose_ ? (*pose_)[1] : 0.0;}
  double pose_theta() const {return pose_ ? (*pose_)[2] : 0.0;}
  /// Last refusal of the robot, empty if none.
  const std::string & message() const {return message_;}

  static double steady_seconds();

private:
  bool alive() const;

  std::function<bool()> tirette_inserted_;
  std::function<std::vector<std::string>()> errors_;
  Clock clock_;

  std::string state_;
  std::optional<double> last_state_;  // time of the last state received
  std::optional<double> restart_at_;  // time of the restart, until the robot goes silent
  std::optional<std::array<double, 3>> pose_;  // where to put the robot before a recalage
  std::optional<std::array<double, 3>> pose_before_restart_;
  std::string message_;
  Banner banner_;
  bool can_recalage_ = false;
  bool can_restart_ = true;
};

}  // namespace krabi_gui
