#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <processing/as_vector.h>
#include <processing/data_flow.h>
#include <processing/filter.h>
#include <processing/join.h>
#include <processing/transform.h>
#include <processing/types.h>

#include <optional>
#include <string>
#include <vector>

namespace {

struct User {
  int group_id;
  std::string name;
  bool active;

  [[nodiscard]] bool IsActive() const { return active; }

  bool operator==(const User&) const = default;
};

struct GroupInfo {
  int id;
  std::string title;

  bool operator==(const GroupInfo&) const = default;
};

}  // namespace

TEST(MetaprogrammingTest, TransformAndFilterSupportMemberPointers) {
  std::vector<User> input = {
      {1, "Alice", true}, {2, "Bob", false}, {1, "Charlie", true}};

  auto result = AsDataFlow(input) | Filter(&User::IsActive) |
                Transform(&User::name) | AsVector();

  ASSERT_THAT(result, testing::ElementsAre("Alice", "Charlie"));
}

TEST(MetaprogrammingTest, JoinSupportsPointersToFieldsAsSelectors) {
  std::vector<User> users = {
      {1, "Alice", true}, {2, "Bob", true}, {3, "Charlie", true}};
  std::vector<GroupInfo> groups = {{1, "One"}, {3, "Three"}};

  auto result = AsDataFlow(users) |
                Join(AsDataFlow(groups), &User::group_id, &GroupInfo::id) |
                AsVector();

  ASSERT_THAT(result, testing::ElementsAre(
                          JoinResult<User, GroupInfo>{User{1, "Alice", true},
                                                      GroupInfo{1, "One"}},
                          JoinResult<User, GroupInfo>{User{2, "Bob", true},
                                                      std::nullopt},
                          JoinResult<User, GroupInfo>{User{3, "Charlie", true},
                                                      GroupInfo{3, "Three"}}));
}
