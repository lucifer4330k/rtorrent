#include <gtest/gtest.h>
#include <string>

#include "rpc/parse.h"
#include <torrent/exceptions.h>
#include <torrent/object.h>

TEST(ParseRecursionTest, StackOverflowProtection) {
  std::string input;
  int         depth = 100; // > 64, should trigger the limit
  for (int i = 0; i < depth; ++i)
    input += "{";
  for (int i = 0; i < depth; ++i)
    input += "}";

  torrent::Object dest;
  // We expect an input_error due to recursion depth
  ASSERT_THROW(
    {
      rpc::parse_whole_list(input.c_str(), input.c_str() + input.size(), &dest);
    },
    torrent::input_error);
}

TEST(ParseRecursionTest, NormalDepth) {
  std::string     input = "{a,{b}}";
  torrent::Object dest;
  // Should not throw
  rpc::parse_whole_list(input.c_str(), input.c_str() + input.size(), &dest);
}
