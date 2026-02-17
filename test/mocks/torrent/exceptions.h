#pragma once
#include <stdexcept>
#include <string>

namespace torrent {

class input_error : public std::runtime_error {
public:
  input_error(const std::string& msg) : std::runtime_error(msg) {}
};

}
