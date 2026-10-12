#include <gtest/gtest.h>
#include "core.hpp"

TEST(VersionTest, DefaultVersion)
{
    std::string v = version();
    EXPECT_EQ(v, "0.1.0");
}