// Rules of the state banner (no Slint, no ROS).
#include <gtest/gtest.h>

#include "krabi_gui/banner.hpp"

using krabi_gui::Banner;
using krabi_gui::banner;
using krabi_gui::can_recalage;
using krabi_gui::can_restart;

namespace
{

struct Case
{
  bool alive;
  std::string state;
  bool inserted;
  std::vector<std::string> errors;
  std::string text;
  std::string kind;
};

}  // namespace

TEST(Banner, Rules)
{
  const std::vector<Case> cases = {
    {false, "ready", true, {}, "ROBOT DÉMARRE…", "grey"},
    {true, "", true, {}, "ROBOT DÉMARRE…", "grey"},
    {true, "wait_tirette_in", false, {}, "TIRETTE EN ATTENTE", "wait"},
    {true, "wait_tirette_in: recalé", false, {"a : b"}, "TIRETTE EN ATTENTE — recalé", "wait"},
    {true, "init", true, {}, "INITIALISATION…", "busy"},
    {true, "recalage: 2/3 wall Y_MIN 0.10", false, {},
      "RECALAGE EN COURS — 2/3 wall Y_MIN 0.10", "busy"},
    {true, "ready", true, {}, "ROBOT PRÊT", "ready"},
    {true, "ready: recalé", true, {}, "ROBOT PRÊT — recalé", "ready"},
    {true, "ready", false, {}, "TIRETTE EN ATTENTE", "wait"},
    {true, "ready", true, {"CAN : muet"}, "PAS PRÊT : CAN : muet", "error"},
    {true, "ready", true, {"CAN : muet", "x : y"}, "PAS PRÊT : CAN : muet (+1)", "error"},
    {true, "recalage_failed: étape 2/3 wall Y_MIN 0.10 : pas de contact", true, {},
      "PAS PRÊT : étape 2/3 wall Y_MIN 0.10 : pas de contact", "error"},
    {true, "match", false, {"a : b"}, "MATCH EN COURS", "match"},
    {true, "end", false, {}, "MATCH TERMINÉ — RESTART COLOR", "end"},
  };
  for (const auto & c : cases) {
    SCOPED_TRACE(c.state);
    EXPECT_EQ(banner(c.alive, c.state, c.inserted, c.errors), (Banner{c.text, c.kind}));
  }
}

TEST(Banner, CanRecalage)
{
  const std::vector<std::pair<std::string, bool>> cases = {
    {"wait_tirette_in", true}, {"wait_tirette_in: recalé", true}, {"ready", true},
    {"recalage_failed: x", true}, {"recalage: préparation", false}, {"init", false},
    {"match", false}, {"end", false}, {"", false},
  };
  for (const auto & [state, allowed] : cases) {
    SCOPED_TRACE(state);
    EXPECT_EQ(can_recalage(true, state), allowed);
    EXPECT_FALSE(can_recalage(false, state));
  }
}

TEST(Banner, RestartIsForbiddenOnlyDuringAMatch)
{
  EXPECT_FALSE(can_restart(true, "match"));
  EXPECT_TRUE(can_restart(false, "match"));  // crashed
  EXPECT_TRUE(can_restart(true, "end"));
  EXPECT_TRUE(can_restart(true, "recalage: 1/3 wall X_MIN 0.10"));
}
