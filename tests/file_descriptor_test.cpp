#include <gtest/gtest.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include "file_descriptor.hpp"

TEST(FileDescriptorTest, ClosesOnDestruction) {
    int fds[2];
    ASSERT_EQ(pipe(fds), 0);

    {
        kv::FileDescriptor fd(fds[0]);
        EXPECT_TRUE(fd.valid());
        EXPECT_EQ(fd.get(), fds[0]);
    }

    EXPECT_EQ(fcntl(fds[0], F_GETFD), -1);
    EXPECT_EQ(errno, EBADF);

    close(fds[1]);
}

TEST(FileDescriptorTest, MoveTransfersOwnership) {
    int fds[2];
    ASSERT_EQ(pipe(fds), 0);

    {
        kv::FileDescriptor a(fds[0]);
        kv::FileDescriptor b = std::move(a);

        EXPECT_FALSE(a.valid());
        EXPECT_TRUE(b.valid());
        EXPECT_EQ(b.get(), fds[0]);
    }

    close(fds[1]);
}