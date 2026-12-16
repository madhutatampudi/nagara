#include "NagaraSwordStyle.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNagaraSwordStyleTest, "Nagara.Combat.SwordStyle.RoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNagaraSwordStyleTest::RunTest(const FString&)
{
    for (int32 Id = 0; Id <= 81; ++Id)
    {
        const auto Value = FNagaraSwordStyle::Unpack(Id);
        TestTrue(TEXT("All parts within inventory"), Value.Valid());
        TestEqual(TEXT("Appearance restored"), Value.Pack(), Id);
    }
    TestTrue(TEXT("Old or invalid style keeps original appearance"), FNagaraSwordStyle::Unpack(-1).bOriginal && FNagaraSwordStyle::Unpack(82).bOriginal);
    TestFalse(TEXT("Reject invalid option index"), (FNagaraSwordStyle{false,0,3,1,0}).Valid());
    return true;
}
#endif
