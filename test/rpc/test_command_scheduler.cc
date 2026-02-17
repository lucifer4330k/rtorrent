#include <gtest/gtest.h>
#include <torrent/utils/timer.h>
#include <torrent/exceptions.h>
#include "rpc/command_scheduler.h"
#include "globals.h"

namespace rpc {

class CommandSchedulerTest : public ::testing::Test {
protected:
  void SetUp() override {
    // Standard setup if needed
  }
};

TEST_F(CommandSchedulerTest, ParseTime) {
  CommandScheduler::Time res;

  // Single value
  res = CommandScheduler::parse_time("10");
  EXPECT_EQ(res.first, 1);
  EXPECT_EQ(res.second, 10);

  // Two values (M:S)
  res = CommandScheduler::parse_time("1:20");
  EXPECT_EQ(res.first, 2);
  EXPECT_EQ(res.second, 80);

  // Three values (H:M:S)
  res = CommandScheduler::parse_time("1:20:30");
  EXPECT_EQ(res.first, 3);
  EXPECT_EQ(res.second, 4830);

  // Four values (D:H:M:S - Note the 24 multiplier in current implementation)
  res = CommandScheduler::parse_time("1:10:20:30");
  EXPECT_EQ(res.first, 4);
  EXPECT_EQ(res.second, 101310);

  // Spaces
  res = CommandScheduler::parse_time("  10  ");
  EXPECT_EQ(res.first, 1);
  EXPECT_EQ(res.second, 10);

  res = CommandScheduler::parse_time("10 : 20");
  EXPECT_EQ(res.first, 2);
  EXPECT_EQ(res.second, 620);

  // Error cases
  res = CommandScheduler::parse_time("");
  EXPECT_EQ(res.first, 0);

  res = CommandScheduler::parse_time("abc");
  EXPECT_EQ(res.first, 0);

  res = CommandScheduler::parse_time("10:abc");
  EXPECT_EQ(res.first, 0);

  res = CommandScheduler::parse_time("1:2:3:4:5");
  EXPECT_EQ(res.first, 0);

  res = CommandScheduler::parse_time("-10");
  EXPECT_EQ(res.first, 0);
}

TEST_F(CommandSchedulerTest, ParseInterval) {
  EXPECT_EQ(CommandScheduler::parse_interval("10"), 10u);
  EXPECT_EQ(CommandScheduler::parse_interval("1:00"), 60u);
  EXPECT_EQ(CommandScheduler::parse_interval("1:00:00"), 3600u);

  EXPECT_THROW(CommandScheduler::parse_interval("abc"), torrent::input_error);
  EXPECT_THROW(CommandScheduler::parse_interval(""), torrent::input_error);
  EXPECT_THROW(CommandScheduler::parse_interval("-10"), torrent::input_error);
}

TEST_F(CommandSchedulerTest, ParseAbsolute) {
  // Case 1: Single value
  EXPECT_EQ(CommandScheduler::parse_absolute("30"), 30u);

  // For Case 2 and 3, we need to control cachedTime.
  // Since cachedTime is a global torrent::utils::timer, we set its value.

  // Save current TZ and set to UTC for deterministic tests
  char* old_tz = getenv("TZ");
  setenv("TZ", "UTC", 1);
  tzset();

  // Setup a fixed time: 2023-01-01 10:04:10 UTC
  // 1672567450 = 2023-01-01 10:04:10 UTC
  time_t now = 1672567450;

  cachedTime = torrent::utils::timer::from_seconds(now);

  // Case 2: M:S
  // Current time is 10:04:10. Next XX:05:00 should be in 50 seconds.
  EXPECT_EQ(CommandScheduler::parse_absolute("5:00"), 50u);

  // Current time is 10:04:10. Next XX:03:00 should be in 3530 seconds (58m 50s).
  // (3:00 is 180s. 4:10 is 250s. (180 + 3600 - 250) % 3600 = 3530).
  EXPECT_EQ(CommandScheduler::parse_absolute("3:00"), 3530u);

  // Case 3: H:M:S
  // Current time is 10:04:10. Next 11:00:00 should be in 55m 50s = 3350 seconds.
  // 11:00:00 is 11*3600 = 39600.
  // 10:04:10 is 10*3600 + 4*60 + 10 = 36000 + 240 + 10 = 36250.
  // (39600 + 86400 - 36250) % 86400 = 3350.
  EXPECT_EQ(CommandScheduler::parse_absolute("11:00:00"), 3350u);

  // Error cases
  EXPECT_THROW(CommandScheduler::parse_absolute("1:2:3:4"), torrent::input_error);
  EXPECT_THROW(CommandScheduler::parse_absolute("abc"), torrent::input_error);

  // Restore TZ
  if (old_tz)
    setenv("TZ", old_tz, 1);
  else
    unsetenv("TZ");
  tzset();
}

} // namespace rpc
