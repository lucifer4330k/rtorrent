#pragma once
#include <string>
#include <map>
#include <cstdint>

namespace torrent {
namespace utils {

// Singleton for test state
class FileStatMock {
public:
  static FileStatMock& instance() {
    static FileStatMock s_instance;
    return s_instance;
  }

  std::map<std::string, uint32_t> files;

  void clear() {
    files.clear();
  }

  void set_file(const std::string& path, uint32_t mtime) {
    files[path] = mtime;
  }

  void remove_file(const std::string& path) {
    files.erase(path);
  }
};

class file_stat {
public:
  file_stat() : m_modified_time(0) {}

  bool update(const std::string& path) {
    auto& files = FileStatMock::instance().files;
    auto it = files.find(path);
    if (it == files.end()) {
      return false;
    }
    m_modified_time = it->second;
    return true;
  }

  uint32_t modified_time() const { return m_modified_time; }

private:
  uint32_t m_modified_time;
};

}
}
