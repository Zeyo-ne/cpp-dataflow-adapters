#include <gtest/gtest.h>
#include <processing/data_flow.h>
#include <processing/write.h>

#include <sstream>
#include <vector>

TEST(WriteTest, Write) {
  std::vector<int> input = {1, 2, 3, 4, 5};
  std::stringstream file_emulator;
  auto result = AsDataFlow(input) | Write(file_emulator, '|');
  ASSERT_EQ(file_emulator.str(), "1|2|3|4|5|");
}
