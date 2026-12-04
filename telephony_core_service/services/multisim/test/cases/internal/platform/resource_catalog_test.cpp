#include "sim_test.h"
using namespace SimGuard;
TEST(ResourceModel, FourIndependentResourcesDoNotImplyLegacyFourCardSupport)
{
    ResourceCatalog resources;
    resources.Declare("A", {ResourceForm::Removable, 0, std::nullopt, "", 3});
    resources.Declare("B", {ResourceForm::Removable, 3, std::nullopt, "", 0});
    resources.Declare("C", {ResourceForm::EmbeddedProfile, std::nullopt, 2, "profile-C", 1});
    resources.Declare("D", {ResourceForm::Virtual, std::nullopt, std::nullopt, "", 2, "endpoint-D"});
    EXPECT_EQ(resources.Size(), 4u);
    EXPECT_EQ(resources.At("B").simLocation_.simPhysicalSlot_, 3);
    EXPECT_EQ(resources.At("C").simLocation_.simPort_, 2);
    EXPECT_FALSE(resources.At("C").simLocation_.simPhysicalSlot_.has_value());
    EXPECT_EQ(resources.At("C").simLocation_.simProfile_,"profile-C");
    EXPECT_TRUE(resources.At("C").simLocation_.simVirtualEndpoint_.empty());
    EXPECT_EQ(resources.At("D").simLocation_.simModem_, 2);
    EXPECT_EQ(resources.At("D").simLocation_.simVirtualEndpoint_, "endpoint-D");
    EXPECT_TRUE(resources.At("D").simLocation_.simProfile_.empty());
    EXPECT_THROW(resources.Declare("A", {ResourceForm::Virtual, {}, {}, "", {}}), std::invalid_argument);
    RecordProperty("verification_level", "resource_model_only_not_Legacy_business");
}
