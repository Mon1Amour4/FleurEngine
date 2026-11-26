#include <gtest/gtest.h>

#include "filter/ShaderValueFilter.h"

TEST(ShaderValueFilter, HidesCompilerTemporariesByDefault)
{
    ShaderValueNode node;
    node.name = "%tmp42";
    node.userDeclared = false;

    EXPECT_FALSE(ShaderValueFilter::ShouldShow(node));
}

TEST(ShaderValueFilter, KeepsUserDeclaredValuesVisible)
{
    ShaderValueNode node;
    node.name = "albedo";
    node.userDeclared = true;

    EXPECT_TRUE(ShaderValueFilter::ShouldShow(node));
}
