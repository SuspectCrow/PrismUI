#include "Core/PrismMotion.h"
#include "Core/PrismTextScale.h"
#include "Misc/AutomationTest.h"
#include "PrismPlaySwitches.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPlaySwitchesTest, "PrismUI.Editor.PlaySwitches",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismPlaySwitchesTest::RunTest(const FString& Parameters)
{
	const bool bReducedBefore = PrismMotion::IsReduced();
	const float ScaleBefore = PrismTextScale::Get();
	PrismMotion::SetReduced(false);
	PrismTextScale::Set(1.25f);

	FPrismPlaySwitches Switches;
	Switches.HandlePlayStarting(false);
	PrismMotion::SetReduced(true);
	PrismTextScale::Set(1.5f);
	Switches.HandlePlayEnded(false);
	TestFalse(TEXT("Reduced motion of the game does not stay in the editor"), PrismMotion::IsReduced());
	TestEqual(TEXT("...nor its text size: what the editor had is back"), PrismTextScale::Get(), 1.25f);

	PrismTextScale::Set(1.5f);
	Switches.HandlePlayEnded(false);
	TestEqual(TEXT("Without a game nothing is put back"), PrismTextScale::Get(), 1.5f);

	PrismMotion::SetReduced(bReducedBefore);
	PrismTextScale::Set(ScaleBefore);
	return true;
}

#endif
