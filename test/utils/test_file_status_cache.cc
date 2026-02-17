#include <gtest/gtest.h>
#include "utils/file_status_cache.h"
#include <torrent/exceptions.h>
#include <torrent/utils/file_stat.h>

using namespace utils;

class FileStatusCacheTest : public ::testing::Test {
protected:
  void SetUp() override {
    torrent::utils::FileStatMock::instance().clear();
  }
};

TEST_F(FileStatusCacheTest, Insert_UpdateFails_NoThrow) {
  FileStatusCache cache;
  EXPECT_FALSE(cache.insert("nonexistent", false));
  EXPECT_TRUE(cache.empty());
}

TEST_F(FileStatusCacheTest, Insert_UpdateFails_Throw) {
  FileStatusCache cache;
  EXPECT_THROW(cache.insert("nonexistent", true), torrent::input_error);
  EXPECT_TRUE(cache.empty());
}

TEST_F(FileStatusCacheTest, Insert_UpdateSuccess_ShouldThrow_NoCache) {
  torrent::utils::FileStatMock::instance().set_file("exists", 100);

  FileStatusCache cache;
  // insert returns true but doesn't cache if shouldThrow is true
  EXPECT_TRUE(cache.insert("exists", true));
  EXPECT_TRUE(cache.empty());
}

TEST_F(FileStatusCacheTest, Insert_NewFile) {
  torrent::utils::FileStatMock::instance().set_file("file1", 100);

  FileStatusCache cache;
  EXPECT_TRUE(cache.insert("file1", false));
  EXPECT_EQ(cache.size(), 1u);

  auto it = cache.find("file1");
  ASSERT_NE(it, cache.end());
  EXPECT_EQ(it->second.m_mtime, 100u);
  EXPECT_EQ(it->second.m_flags, 0);
}

TEST_F(FileStatusCacheTest, Insert_ExistingFile_SameMtime) {
  torrent::utils::FileStatMock::instance().set_file("file1", 100);

  FileStatusCache cache;
  EXPECT_TRUE(cache.insert("file1", false));

  // Re-insert same file, same mtime -> returns false (no change)
  EXPECT_FALSE(cache.insert("file1", false));
  EXPECT_EQ(cache.size(), 1u);
  EXPECT_EQ(cache["file1"].m_mtime, 100u);
}

TEST_F(FileStatusCacheTest, Insert_ExistingFile_DiffMtime) {
  torrent::utils::FileStatMock::instance().set_file("file1", 100);

  FileStatusCache cache;
  EXPECT_TRUE(cache.insert("file1", false));

  // Update mtime
  torrent::utils::FileStatMock::instance().set_file("file1", 200);

  // Re-insert -> returns true (updated)
  EXPECT_TRUE(cache.insert("file1", false));
  EXPECT_EQ(cache.size(), 1u);
  EXPECT_EQ(cache["file1"].m_mtime, 200u);
}

TEST_F(FileStatusCacheTest, Prune_RemovedFile) {
  torrent::utils::FileStatMock::instance().set_file("file1", 100);

  FileStatusCache cache;
  cache.insert("file1", false);

  // Remove file
  torrent::utils::FileStatMock::instance().remove_file("file1");

  cache.prune();
  EXPECT_TRUE(cache.empty());
}

TEST_F(FileStatusCacheTest, Prune_ModifiedFile) {
  torrent::utils::FileStatMock::instance().set_file("file1", 100);

  FileStatusCache cache;
  cache.insert("file1", false);

  // Change mtime
  torrent::utils::FileStatMock::instance().set_file("file1", 200);

  cache.prune();
  // Prune removes modified files too!
  EXPECT_TRUE(cache.empty());
}

TEST_F(FileStatusCacheTest, Prune_UnchangedFile) {
  torrent::utils::FileStatMock::instance().set_file("file1", 100);

  FileStatusCache cache;
  cache.insert("file1", false);

  cache.prune();
  EXPECT_EQ(cache.size(), 1u);
}
