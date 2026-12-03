// Restart / silence logic of the pre-match state (no Slint, no ROS).
#include <gtest/gtest.h>

#include "krabi_gui/pre_match.hpp"

using krabi_gui::PreMatch;

namespace
{

struct Fixture : ::testing::Test
{
  double now = 100.0;
  bool inserted = true;
  std::vector<std::string> errors;
  int recalages = 0;
  int restarts = 0;
  PreMatch pm{
    [this] {return inserted;}, [this] {return errors;}, [this] {return now;}};

  Fixture()
  {
    pm.on_recalage_requested = [this] {++recalages;};
    pm.on_restart_requested = [this] {++restarts;};
  }
};

}  // namespace

TEST_F(Fixture, SilentRobotIsStarting)
{
  EXPECT_EQ(pm.banner().kind, "grey");
  EXPECT_FALSE(pm.can_recalage());
  pm.start_recalage();
  EXPECT_EQ(recalages, 0);
}

TEST_F(Fixture, StateGivesTheBannerAndGoesSilentAfterThreeSeconds)
{
  pm.on_state("ready");
  EXPECT_EQ(pm.banner().kind, "ready");
  EXPECT_TRUE(pm.can_recalage());

  now += 2.9;
  pm.refresh();
  EXPECT_EQ(pm.banner().kind, "ready");
  now += 0.2;
  pm.refresh();
  EXPECT_EQ(pm.banner().kind, "grey");
}

TEST_F(Fixture, RecalageRequestsAndRefusalIsKeptUntilTheStateChanges)
{
  pm.on_state("ready");
  pm.start_recalage();
  EXPECT_EQ(recalages, 1);
  pm.on_answer(false, "pas maintenant");
  EXPECT_EQ(pm.message(), "pas maintenant");
  pm.on_state("ready");
  EXPECT_EQ(pm.message(), "pas maintenant");
  pm.on_state("recalage: 1/3");
  EXPECT_EQ(pm.message(), "");
}

TEST_F(Fixture, RestartForgetsTheOldStackUntilItGoesSilent)
{
  pm.on_state("ready");
  pm.on_pose(1.0, 0.5, 0.3);
  EXPECT_TRUE(pm.has_pose());

  pm.restart();
  EXPECT_EQ(restarts, 1);
  EXPECT_TRUE(pm.restarting());
  EXPECT_FALSE(pm.has_pose());
  EXPECT_EQ(pm.banner().kind, "grey");

  // The old stack still talks: ignored
  now += 1.0;
  pm.on_state("ready");
  EXPECT_TRUE(pm.restarting());
  EXPECT_EQ(pm.banner().kind, "grey");

  // It went silent, then the new stack talks and sends its pose
  now += 5.0;
  pm.on_state("init");
  EXPECT_FALSE(pm.restarting());
  EXPECT_EQ(pm.banner().kind, "busy");
  pm.on_pose(2.0, 0.0, 0.0);
  EXPECT_DOUBLE_EQ(pm.pose_x(), 2.0);
}

TEST_F(Fixture, RestartThatDidNotWorkShowsTheOldRobotAgain)
{
  pm.on_state("ready");
  pm.on_pose(1.0, 0.5, 0.3);
  pm.restart();
  for (int i = 0; i < 25; ++i) {  // 1 Hz for 25 s, it never goes silent
    now += 1.0;
    pm.on_state("ready");
  }
  EXPECT_FALSE(pm.restarting());
  EXPECT_TRUE(pm.has_pose());
  EXPECT_DOUBLE_EQ(pm.pose_x(), 1.0);
}

TEST_F(Fixture, RestartOfARobotWithoutPreMatchStateEndsAfterTwentySeconds)
{
  pm.restart();
  EXPECT_TRUE(pm.restarting());
  now += 19.0;
  pm.refresh();
  EXPECT_TRUE(pm.restarting());
  now += 2.0;
  pm.refresh();
  EXPECT_FALSE(pm.restarting());
}

TEST_F(Fixture, RestartKeepsHidingARobotWhichWentSilent)
{
  pm.on_state("ready");
  pm.restart();
  now += 60.0;
  pm.refresh();
  EXPECT_TRUE(pm.restarting());
}

TEST_F(Fixture, NoRestartDuringAMatch)
{
  pm.on_state("match");
  pm.restart();
  EXPECT_EQ(restarts, 0);
  EXPECT_FALSE(pm.restarting());
}

TEST_F(Fixture, DiagnosticsErrorsMakeTheRobotNotReady)
{
  pm.on_state("ready");
  errors = {"CAN : muet"};
  pm.refresh();
  EXPECT_EQ(pm.banner().kind, "error");
}
