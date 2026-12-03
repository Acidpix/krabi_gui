#include "krabi_gui/diagnostics.hpp"

namespace krabi_gui
{

void Diagnostics::update_from_diagnostics(const std::vector<RosStatus> & statuses, double now_s)
{
  last_ros_time_ = now_s;
  has_ros_time_ = true;
  for (const auto & s : statuses) {
    ros_status_[s.name] = {s.name, s.level == 0, s.level == 1, s.message};
  }
  rebuild();
}

void Diagnostics::check_ros_silence(double now_s)
{
  if (has_ros_time_ && now_s - last_ros_time_ > kRosSilenceS) {
    ros_status_.clear();
    rebuild();
  }
}

void Diagnostics::set_system(const SystemProbe & probe)
{
  if (probe.services != system_.services) {
    services_dirty_ = true;
  }
  system_ = probe;
}

void Diagnostics::rebuild()
{
  std::vector<RosItem> items;
  for (const auto & [name, item] : ros_status_) {
    items.push_back(item);
  }
  if (items != ros_items_) {
    ros_items_ = std::move(items);
    ros_dirty_ = true;
  }
}

}  // namespace krabi_gui
