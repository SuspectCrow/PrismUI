#include "Core/PrismScrollSections.h"
#include "Slate/SPrismScrollBox.h"
#include "Tests/PrismTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismScrollSectionsTestsPrivate
{
	FPrismSectionSpan Span(float Start, float End, int32 Parent = INDEX_NONE)
	{
		FPrismSectionSpan Result;
		Result.Start = Start;
		Result.End = End;
		Result.Parent = Parent;
		return Result;
	}

	/**
	 * A settings page 1000 long in a view 200 long: Graphics (with Display and Quality inside, a gap between them and
	 * rows after Quality), a gap, Audio, and a short Controls at the very end that never reaches the top of the view.
	 */
	TArray<FPrismSectionSpan> MakePage()
	{
		return {
			Span(0.f, 500.f),           // 0 Graphics
			Span(40.f, 200.f, 0),       // 1 Display
			Span(220.f, 420.f, 0),      // 2 Quality
			Span(520.f, 900.f),         // 3 Audio
			Span(900.f, 1000.f),        // 4 Controls
		};
	}

	FPrismScrollView View(float Offset, float MaxOffset = 800.f, float ContentLength = 1000.f)
	{
		FPrismScrollView Result;
		Result.Offset = Offset;
		Result.MaxOffset = MaxOffset;
		Result.ContentLength = ContentLength;
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollSectionRulesTest, "PrismUI.Scroll.SectionRules", PrismTests::Flags)
bool FPrismScrollSectionRulesTest::RunTest(const FString& Parameters)
{
	using namespace PrismScrollSectionsTestsPrivate;
	namespace Rules = PrismScrollSections;
	const TArray<FPrismSectionSpan> Page = MakePage();

	// The active section is the last one whose start the reading line has passed, at any depth.
	TestEqual(TEXT("At the top, Graphics"), Rules::FindActive(Page, View(0.f), 0.f), 0);
	TestEqual(TEXT("In Display, Display (not its parent)"), Rules::FindActive(Page, View(50.f), 0.f), 1);
	TestEqual(TEXT("Between Display and Quality, still Display (not its parent again)"), Rules::FindActive(Page, View(205.f), 0.f), 1);
	TestEqual(TEXT("In the rows after Quality, still Quality"), Rules::FindActive(Page, View(430.f), 0.f), 2);
	TestEqual(TEXT("In the gap after Graphics, still Quality (the last one started)"), Rules::FindActive(Page, View(505.f), 0.f), 2);
	TestEqual(TEXT("In Audio, Audio"), Rules::FindActive(Page, View(600.f), 0.f), 3);
	TestEqual(TEXT("The line sits Line Offset into the view"), Rules::FindActive(Page, View(0.f), 100.f), 1);

	// Controls starts at 900 but the content stops at 800: past Audio's start (520, the last one the line can reach)
	// the line walks down the view to the end of the content, so Controls is read for a stretch before the end.
	TestEqual(TEXT("At Audio's start the line is still at the top of the view"), Rules::GetReadingLine(Page, View(520.f), 0.f), 520.5f, 0.01f);
	TestEqual(TEXT("Halfway to the end, halfway down the view"), Rules::GetReadingLine(Page, View(660.f), 0.f), 830.5f, 0.01f);
	TestEqual(TEXT("At the end, at the end of the content"), Rules::GetReadingLine(Page, View(800.f), 0.f), 999.5f, 0.01f);
	TestEqual(TEXT("A little after Audio's start, Audio"), Rules::FindActive(Page, View(690.f), 0.f), 3);
	TestEqual(TEXT("Before the end, Controls, which never reaches the top"), Rules::FindActive(Page, View(760.f), 0.f), 4);
	TestEqual(TEXT("Scrolled to the end, the short last section"), Rules::FindActive(Page, View(800.f), 0.f), 4);
	TestEqual(TEXT("...within the tolerance of the end too"), Rules::FindActive(Page, View(799.6f), 0.f), 4);
	TestEqual(TEXT("Content that fits (nothing to scroll) is not 'at the end': the first section"), Rules::FindActive(Page, View(0.f, 0.f, 150.f), 0.f), 0);

	// Two short sections that never reach the top: scrolling from the top to the end reads every section in turn.
	TArray<FPrismSectionSpan> Tail = MakePage();
	Tail[3].End = 850.f;
	Tail.Add(Span(950.f, 1000.f));
	Tail[4].End = 950.f;
	TArray<int32> Read;
	for (float Offset = 0.f; Offset <= 800.f; Offset += 1.f)
	{
		const int32 Active = Rules::FindActive(Tail, View(Offset), 0.f);
		if (Read.IsEmpty() || Read.Last() != Active)
		{
			Read.Add(Active);
		}
	}
	TestTrue(TEXT("Scrolling one unit at a time reads each section once: Graphics, Display, Quality, Audio, Controls, then the last"),
		Read == TArray<int32>({ 0, 1, 2, 3, 4, 5 }));

	// With end space the content scrolls until the last section's start reaches the line: no walk down the view.
	const FPrismScrollView Padded = View(850.f, 900.f, 1100.f);
	TestEqual(TEXT("End space: the line stays at the top of the view"), Rules::GetReadingLine(Page, Padded, 0.f), 850.5f, 0.01f);
	TestEqual(TEXT("...Audio until Controls reaches it"), Rules::FindActive(Page, Padded, 0.f), 3);
	TestEqual(TEXT("...and Controls at the end"), Rules::FindActive(Page, View(900.f, 900.f, 1100.f), 0.f), 4);

	TArray<FPrismSectionSpan> Later = { Span(100.f, 300.f), Span(300.f, 500.f) };
	TestEqual(TEXT("Before the first section, the first one"), Rules::FindActive(Later, View(0.f), 0.f), 0);
	for (FPrismSectionSpan& Section : Later)
	{
		Section.bMeasured = false;
	}
	TestEqual(TEXT("Sections not laid out are never active"), Rules::FindActive(Later, View(150.f), 0.f), INDEX_NONE);
	TestEqual(TEXT("No sections, none active"), Rules::FindActive({}, View(0.f), 0.f), INDEX_NONE);

	// Scrolling to a section puts its start on the line, as far as the content allows; it is then the active one.
	TestEqual(TEXT("Quality's target is its start"), Rules::GetTargetOffset(Page[2], View(0.f), 0.f), 220.f);
	TestEqual(TEXT("...minus Line Offset"), Rules::GetTargetOffset(Page[2], View(0.f), 20.f), 200.f);
	TestEqual(TEXT("Graphics with Line Offset stops at the start"), Rules::GetTargetOffset(Page[0], View(500.f), 20.f), 0.f);
	TestEqual(TEXT("Controls stops at the end of the content"), Rules::GetTargetOffset(Page[4], View(0.f), 0.f), 800.f);
	for (int32 Index = 0; Index < Page.Num(); ++Index)
	{
		const float Target = Rules::GetTargetOffset(Page[Index], View(0.f), 20.f);
		TestEqual(FString::Printf(TEXT("Scrolled to section %d, it is the active one"), Index), Rules::FindActive(Page, View(Target), 20.f), Index);
	}

	// The section at a place in the content, as the pointer asks for it.
	TestEqual(TEXT("In Display, Display (not its parent)"), Rules::FindAt(Page, 50.f), 1);
	TestEqual(TEXT("After Display, before Quality: the parent they are in"), Rules::FindAt(Page, 210.f), 0);
	TestEqual(TEXT("Between Graphics and Audio, none"), Rules::FindAt(Page, 510.f), INDEX_NONE);
	TestEqual(TEXT("On Audio's start, Audio"), Rules::FindAt(Page, 520.f), 3);

	// Levels, and top-level numbers (a tab's index).
	TestEqual(TEXT("Graphics is at the top level"), Rules::GetDepth(Page, 0), 0);
	TestEqual(TEXT("Quality is one level in"), Rules::GetDepth(Page, 2), 1);
	TestEqual(TEXT("Quality's top-level section is Graphics"), Rules::GetTopLevel(Page, 2), 0);
	TestEqual(TEXT("Quality counts as top-level number 0"), Rules::GetTopLevelNumber(Page, 2), 0);
	TestEqual(TEXT("Audio is number 1"), Rules::GetTopLevelNumber(Page, 3), 1);
	TestEqual(TEXT("Controls is number 2"), Rules::GetTopLevelNumber(Page, 4), 2);
	TestEqual(TEXT("Number 1 is Audio"), Rules::FindTopLevelByNumber(Page, 1), 3);
	TestEqual(TEXT("No number 3"), Rules::FindTopLevelByNumber(Page, 3), INDEX_NONE);
	TestEqual(TEXT("No number -1"), Rules::FindTopLevelByNumber(Page, -1), INDEX_NONE);
	TestEqual(TEXT("A bad index has no top level"), Rules::GetTopLevel(Page, 7), INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollNavigationTest, "PrismUI.Scroll.Navigation", PrismTests::Flags)
bool FPrismScrollNavigationTest::RunTest(const FString& Parameters)
{
	namespace Nav = PrismScrollNavigation;
	auto Span = [](float Start, float End, float Cross)
	{
		FPrismNavigationSpan Result;
		Result.Start = Start;
		Result.End = End;
		Result.Cross = Cross;
		return Result;
	};

	// Buttons of a settings page, each section's column one after the other, then a two-column grid at the end.
	const TArray<FPrismNavigationSpan> Page = {
		Span(40.f, 80.f, 50.f),     // 0 Resolution (Display)
		Span(90.f, 130.f, 50.f),    // 1 Window Mode
		Span(140.f, 180.f, 50.f),   // 2 VSync
		Span(240.f, 280.f, 50.f),   // 3 Textures (Quality)
		Span(400.f, 440.f, 50.f),   // 4 Master Volume (Audio)
		Span(500.f, 540.f, 25.f),   // 5 grid, left
		Span(500.f, 540.f, 75.f),   // 6 grid, right
		Span(550.f, 590.f, 25.f),   // 7 grid, left
		Span(550.f, 590.f, 75.f),   // 8 grid, right
	};
	TestEqual(TEXT("Down from a section's first button, its second (not the next section)"), Nav::PickNext(Page, 0, 1), 1);
	TestEqual(TEXT("Down from a section's last button, the next section's first"), Nav::PickNext(Page, 2, 1), 3);
	TestEqual(TEXT("Up from it, back to the last one"), Nav::PickNext(Page, 3, -1), 2);
	TestEqual(TEXT("Down into a row of two in line with neither, the first"), Nav::PickNext(Page, 4, 1), 5);
	TestEqual(TEXT("Down in the grid's right column, the right one below"), Nav::PickNext(Page, 6, 1), 8);
	TestEqual(TEXT("Up in it, the right one above"), Nav::PickNext(Page, 8, -1), 6);
	TestEqual(TEXT("A neighbour in the same row is not along the scroll"), Nav::PickNext(Page, 7, -1), 5);
	TestEqual(TEXT("Nothing past the last button"), Nav::PickNext(Page, 8, 1), INDEX_NONE);
	TestEqual(TEXT("Nothing before the first"), Nav::PickNext(Page, 0, -1), INDEX_NONE);
	TestEqual(TEXT("No focused widget, no move"), Nav::PickNext(Page, INDEX_NONE, 1), INDEX_NONE);
	return true;
}

#endif
