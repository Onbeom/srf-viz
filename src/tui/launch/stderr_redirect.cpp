#include "srf_viz/tui/launch/stderr_redirect.hpp"

#include <fcntl.h>
#include <unistd.h>

#include <utility>

namespace srf_viz::tui {

StderrRedirect::StderrRedirect(std::string path) : path_(std::move(path)), saved_(::dup(STDERR_FILENO)) {
  const int fd = ::open(path_.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd >= 0) {
    ::dup2(fd, STDERR_FILENO);
    ::close(fd);
  }
}

StderrRedirect::~StderrRedirect() {
  if (saved_ >= 0) {
    ::dup2(saved_, STDERR_FILENO);
    ::close(saved_);
  }
}

}  // namespace srf_viz::tui
