#include "file_descriptor.hpp"
#include <unistd.h>

namespace kv {

FileDescriptor::~FileDescriptor() {
    if (fd_ != -1)
        close(fd_);
}

FileDescriptor::FileDescriptor(FileDescriptor&& other) noexcept : fd_(other.fd_) {
    other.fd_ = -1;
}

FileDescriptor& FileDescriptor::operator=(FileDescriptor&& other) noexcept {
    if (this != &other) {
        if (fd_ >= 0) ::close(fd_);
        fd_ = other.fd_;
        other.fd_ = -1;
    }
    return *this;
}

int FileDescriptor::get() const {
    return fd_;
}

bool FileDescriptor::valid() const {
    return (fd_ != -1);
}

} // namespace kv