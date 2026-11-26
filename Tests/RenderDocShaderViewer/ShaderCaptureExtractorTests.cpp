#include <gtest/gtest.h>

#include "extract/ShaderCaptureExtractor.h"

class FakeAdapter final : public RenderDocSelectionAdapter
{
public:
    std::optional<ShaderCaptureSnapshot> ReadCurrentSnapshot() override
    {
        ShaderCaptureSnapshot snapshot;
        snapshot.captureName = "Frame 12";
        snapshot.stageName = "fragment";
        return snapshot;
    }
};

TEST(ShaderCaptureExtractor, ReturnsAdapterSnapshot)
{
    ShaderCaptureExtractor extractor(std::make_unique<FakeAdapter>());
    auto snapshot = extractor.Update();
    ASSERT_TRUE(snapshot.has_value());
    EXPECT_EQ(snapshot->captureName, "Frame 12");
}
