#include <gtest/gtest.h>

#include "ui/ShaderTreeModel.h"

TEST(ShaderTreeModel, StoresRoots)
{
    ShaderTreeModel model;
    model.SetRoots({ShaderValueNode{.name = "albedo", .userDeclared = true}});
    ASSERT_EQ(model.Roots().size(), 1u);
    EXPECT_EQ(model.Roots()[0].name, "albedo");
}
