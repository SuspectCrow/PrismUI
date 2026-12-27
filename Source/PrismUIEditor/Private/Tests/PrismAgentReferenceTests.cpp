#if WITH_DEV_AUTOMATION_TESTS

#include "Agent/PrismAgentReference.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Internationalization/Regex.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismAgentReferenceCurrentTest, "PrismUI.AgentGuide.Current",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismAgentReferenceCurrentTest::RunTest(const FString& Parameters)
{
	const TMap<FString, FString> Pages = PrismAgentReference::Build();
	const TArray<FString> Stale = PrismAgentReference::FindStale(Pages);
	TestTrue(TEXT("The reference has pages"), Pages.Num() > 0);
	TestEqual(TEXT("Pages to write again (Run.ps1 -Commandlet PrismAgentReference): ") + FString::Join(Stale, TEXT(", ")), Stale.Num(), 0);
	return true;
}

/** The guide is written by hand, so a renamed class would leave it pointing at nothing. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismAgentGuideNamesTest, "PrismUI.AgentGuide.Names",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismAgentGuideNamesTest::RunTest(const FString& Parameters)
{
	FString Guide;
	if (!TestTrue(TEXT("The guide is there"), FFileHelper::LoadFileToString(Guide, *(PrismAgentReference::GetFolder() / TEXT("GUIDE.md")))))
	{
		return false;
	}
	const TMap<FString, FString> Pages = PrismAgentReference::Build();
	FRegexMatcher Names(FRegexPattern(TEXT("`(Prism[A-Za-z]+)`")), Guide);
	int32 Found = 0;
	while (Names.FindNext())
	{
		++Found;
		const FString Name = Names.GetCaptureGroup(1);
		TestTrue(Name + TEXT(" in the guide has a page"), Pages.Contains(TEXT("Reference") / Name + TEXT(".md")));
	}
	TestTrue(TEXT("The guide names classes"), Found > 0);
	return true;
}

#endif
