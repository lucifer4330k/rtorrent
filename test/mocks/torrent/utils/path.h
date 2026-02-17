#pragma once
#include <string>

namespace torrent {
namespace utils {

inline std::string path_expand(const std::string& path) {
  if (path == "~") {
    return "/home/user";
  }
  return path;
}

}
}
