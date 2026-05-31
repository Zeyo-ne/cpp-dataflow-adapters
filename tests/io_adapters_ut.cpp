#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <processing/as_vector.h>
#include <processing/data_flow.h>
#include <processing/dir.h>
#include <processing/filter.h>
#include <processing/open_files.h>
#include <processing/out.h>
#include <processing/split.h>
#include <processing/transform.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace {

class TempDirectoryGuard {
 public:
  TempDirectoryGuard() {
    const auto unique_suffix = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    path_ =
        std::filesystem::temp_directory_path() / ("labwork8-" + unique_suffix);
    std::filesystem::create_directories(path_);
  }

  ~TempDirectoryGuard() {
    std::error_code error;
    std::filesystem::remove_all(path_, error);
  }

  [[nodiscard]] const std::filesystem::path& Path() const { return path_; }

 private:
  std::filesystem::path path_;
};

void WriteTextFile(const std::filesystem::path& path, const std::string& text) {
  std::ofstream output(path);
  output << text;
}

}  // namespace

TEST(IoAdaptersTest, DirSkipsDirectoriesWhenNotRecursive) {
  TempDirectoryGuard temp_directory;
  const auto nested = temp_directory.Path() / "nested";

  std::filesystem::create_directories(nested);
  WriteTextFile(temp_directory.Path() / "alpha.txt", "alpha");
  WriteTextFile(temp_directory.Path() / "beta.log", "beta");
  WriteTextFile(nested / "gamma.txt", "gamma");

  auto result = Dir(temp_directory.Path(), false) |
                Transform([](const std::filesystem::path& path) {
                  return path.filename().string();
                }) |
                AsVector();

  ASSERT_THAT(result, testing::UnorderedElementsAre("alpha.txt", "beta.log"));
}

TEST(IoAdaptersTest, DirOpenFilesAndSplitWorkTogether) {
  TempDirectoryGuard temp_directory;
  const auto nested = temp_directory.Path() / "nested";

  std::filesystem::create_directories(nested);
  WriteTextFile(temp_directory.Path() / "first.txt", "one two");
  WriteTextFile(nested / "second.txt", "three four");
  WriteTextFile(nested / "ignored.log", "five six");

  auto result = Dir(temp_directory.Path(), true) |
                Filter([](const std::filesystem::path& path) {
                  return path.extension() == ".txt";
                }) |
                OpenFiles() | Split(" ") | AsVector();

  ASSERT_THAT(result,
              testing::UnorderedElementsAre("one", "two", "three", "four"));
}

TEST(IoAdaptersTest, OutWritesEachElementOnNewLine) {
  std::vector<std::string> input = {"first", "second", "third"};
  std::stringstream output;

  AsDataFlow(input) | Out(output);

  ASSERT_EQ(output.str(), "first\nsecond\nthird\n");
}
