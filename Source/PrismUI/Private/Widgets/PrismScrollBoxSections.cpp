// Prism Scroll Box's sections: finding the Prism Sections inside, measuring them, telling which one is being read and
// scrolling to one. The bar and its look are in PrismScrollBox.cpp.

#include "Widgets/PrismScrollBox.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/PanelWidget.h"
#include "PrismUIModule.h"
#include "Slate/SPrismScrollBox.h"
#include "Widgets/PrismSection.h"

namespace PrismScrollBoxSectionsPrivate
{
	/**
	 * Adds the sections in a widget and everything inside it, in tree order. User widgets are looked into, so sections
	 * in a Blueprint of one's own, and in a section's Named Slot, are found. Another scroll box keeps its own sections.
	 */
	void Collect(UWidget* Widget, int32 Parent, TArray<TWeakObjectPtr<UPrismSection>>& OutSections, TArray<FPrismSectionSpan>& OutSpans)
	{
		if (!Widget || Widget->IsA<UPrismScrollBox>())
		{
			return;
		}
		if (UPrismSection* Section = Cast<UPrismSection>(Widget))
		{
			FPrismSectionSpan Span;
			Span.Parent = Parent;
			Span.bMeasured = false;
			OutSections.Add(Section);
			OutSpans.Add(Span);
			Parent = OutSections.Num() - 1;
		}
		if (const UPanelWidget* Panel = Cast<UPanelWidget>(Widget))
		{
			for (UWidget* Child : Panel->GetAllChildren())
			{
				Collect(Child, Parent, OutSections, OutSpans);
			}
		}
		else if (const UUserWidget* UserWidget = Cast<UUserWidget>(Widget))
		{
			if (UserWidget->WidgetTree)
			{
				Collect(UserWidget->WidgetTree->RootWidget, Parent, OutSections, OutSpans);
			}
		}
	}
}

void UPrismScrollBox::OnSlotAdded(UPanelSlot* InSlot)
{
	Super::OnSlotAdded(InSlot);
	if (MyPrismScrollBox.IsValid())
	{
		MyPrismScrollBox->KeepEndSpaceLast();
	}
	bSectionsDirty = true;
}

void UPrismScrollBox::OnSlotRemoved(UPanelSlot* InSlot)
{
	Super::OnSlotRemoved(InSlot);
	bSectionsDirty = true;
}

void UPrismScrollBox::RefreshSections()
{
	bSectionsDirty = true;
	EnsureSections();
	AnnounceSections(/*bForce*/ true);
}

void UPrismScrollBox::EnsureSections() const
{
	if (!bSectionsDirty)
	{
		return;
	}
	bSectionsDirty = false;
	bSectionsMeasured = false;
	Sections.Reset();
	Spans.Reset();
	for (UWidget* Child : GetAllChildren())
	{
		PrismScrollBoxSectionsPrivate::Collect(Child, INDEX_NONE, Sections, Spans);
	}
}

void UPrismScrollBox::AnnounceSections(bool bForce)
{
	if (!bForce && Sections == AnnouncedSections)
	{
		return;
	}
	for (const TWeakObjectPtr<UPrismSection>& Gone : AnnouncedSections)
	{
		if (UPrismSection* Section = Gone.Get(); Section && !Sections.Contains(Gone))
		{
			Section->SetSectionActive(false, /*bAnimate*/ false);
		}
	}
	for (TWeakObjectPtr<UPrismSection>* Held : { &PinnedSection, &PendingSection, &ScrollTarget })
	{
		if (Held->IsValid() && !Sections.Contains(*Held))
		{
			Held->Reset();
		}
	}
	if (bScrollingToSection && !ScrollTarget.IsValid())
	{
		StopSectionScroll();
	}
	const bool bActiveGone = ActiveSection.IsValid() && !Sections.Contains(ActiveSection);
	AnnouncedSections = Sections;
	UE_LOG(LogPrismUI, Verbose, TEXT("[ScrollBox] SectionsChanged Box=%s Sections=%d"), *GetName(), Sections.Num());
	SectionsChangedNative.Broadcast();
	OnSectionsChanged.Broadcast();
	if (bActiveGone)
	{
		ChangeActiveSection(nullptr);
	}
}

float UPrismScrollBox::AlongScroll(const FVector2f& Vector) const
{
	return GetOrientation() == Orient_Vertical ? Vector.Y : Vector.X;
}

FPrismScrollView UPrismScrollBox::MakeView() const
{
	FPrismScrollView View;
	if (MyPrismScrollBox.IsValid())
	{
		View.Offset = MyPrismScrollBox->GetPhysicalOffset();
		View.MaxOffset = FMath::Max(MyPrismScrollBox->GetScrollOffsetOfEnd(), 0.f);
		View.ContentLength = AlongScroll(FVector2f(MyPrismScrollBox->GetScrollPanelContentSize()));
	}
	return View;
}

int32 UPrismScrollBox::FindSection(const UPrismSection* Section) const
{
	return Section ? Sections.IndexOfByPredicate([Section](const TWeakObjectPtr<UPrismSection>& Each) { return Each.Get() == Section; }) : INDEX_NONE;
}

void UPrismScrollBox::MeasureSections(const FGeometry& ScrollBoxGeometry)
{
	// Where each section's widget is laid out, found the way the engine finds a widget to scroll into view. Positions
	// are kept from the start of the content, so scrolling does not change them and they are measured only when the
	// content changes.
	TArray<TSharedPtr<SWidget>> Widgets;
	TSet<TSharedRef<SWidget>> ToFind;
	for (const TWeakObjectPtr<UPrismSection>& Each : Sections)
	{
		const UPrismSection* Section = Each.Get();
		TSharedPtr<SWidget> Widget = Section ? Section->GetCachedWidget() : nullptr;
		Widgets.Add(Widget);
		if (Widget.IsValid())
		{
			ToFind.Add(Widget.ToSharedRef());
		}
	}
	TMap<TSharedRef<SWidget>, FArrangedWidget> Found;
	if (!ToFind.IsEmpty())
	{
		MyPrismScrollBox->FindDescendantGeometries(ScrollBoxGeometry, ToFind, Found);
	}

	const float Physical = MyPrismScrollBox->GetPhysicalOffset();
	for (int32 Index = 0; Index < Spans.Num(); ++Index)
	{
		FPrismSectionSpan& Span = Spans[Index];
		const FArrangedWidget* Arranged = Widgets[Index].IsValid() ? Found.Find(Widgets[Index].ToSharedRef()) : nullptr;
		Span.bMeasured = Arranged != nullptr;
		if (Arranged)
		{
			const FVector2f TopLeft = FVector2f(Arranged->Geometry.GetAbsolutePosition());
			const FVector2f BottomRight = TopLeft + FVector2f(Arranged->Geometry.GetAbsoluteSize());
			Span.Start = AlongScroll(ScrollBoxGeometry.AbsoluteToLocal(TopLeft)) + Physical;
			Span.End = AlongScroll(ScrollBoxGeometry.AbsoluteToLocal(BottomRight)) + Physical;
		}
	}
	bSectionsMeasured = true;
}

void UPrismScrollBox::UpdateSections(const FGeometry& ScrollBoxGeometry)
{
	// The designer shows the sections' Preview Active instead; nothing there is read.
	if (IsDesignTime() || !MyPrismScrollBox.IsValid())
	{
		return;
	}

	// Content that changed size may have gained or lost sections, and moved the ones it has.
	const float ContentLength = AlongScroll(FVector2f(MyPrismScrollBox->GetScrollPanelContentSize()));
	const float ViewLength = AlongScroll(ScrollBoxGeometry.GetLocalSize());
	if (ContentLength != MeasuredContentLength || ViewLength != MeasuredViewLength)
	{
		MeasuredContentLength = ContentLength;
		MeasuredViewLength = ViewLength;
		bSectionsDirty = true;
	}
	EnsureSections();
	AnnounceSections();
	if (Sections.IsEmpty())
	{
		MyPrismScrollBox->SetEndSpace(0.f);
		return;
	}
	if (!bSectionsMeasured)
	{
		MeasureSections(ScrollBoxGeometry);
		UpdateEndSpace();
	}

	if (UPrismSection* Pending = PendingSection.Get())
	{
		PendingSection.Reset();
		StartScrollToSection(Pending, bPendingAnimate);
		// The box has ticked already: the content moves on its next tick, so where it is now says nothing.
		return;
	}
	// While Scroll To Section moves the content its target is the active section already: the ones passed are not reported.
	if (bScrollingToSection)
	{
		return;
	}

	// The offset asked for, not the one drawn: a wheel scroll still easing in is not a new scroll.
	if (PinnedSection.IsValid())
	{
		if (FMath::Abs(MyPrismScrollBox->GetScrollOffset() - PinnedOffset) <= PrismScrollSections::Tolerance)
		{
			return;
		}
		PinnedSection.Reset();
	}
	const FPrismScrollView View = MakeView();
	int32 Active = INDEX_NONE;
	if (PointerPosition.IsSet())
	{
		// Asked every tick, as the content also moves under a resting pointer.
		Active = PrismScrollSections::FindAt(Spans, AlongScroll(ScrollBoxGeometry.AbsoluteToLocal(*PointerPosition)) + View.Offset);
		if (Active == INDEX_NONE && ActiveSection.IsValid())
		{
			return;
		}
	}
	if (Active == INDEX_NONE)
	{
		Active = PrismScrollSections::FindActive(Spans, View, SectionOffset);
	}
	ChangeActiveSection(Sections.IsValidIndex(Active) ? Sections[Active].Get() : nullptr);
}

void UPrismScrollBox::HandlePointerOverContent(const TOptional<FVector2f>& ScreenPosition)
{
	if (!bActiveSectionFollowsPointer || IsDesignTime())
	{
		return;
	}
	if (ScreenPosition.IsSet())
	{
		PointerPosition = ScreenPosition;
		PinnedSection.Reset();
	}
	else if (PointerPosition.IsSet())
	{
		PinSection(ActiveSection.Get());
	}
}

void UPrismScrollBox::PinSection(UPrismSection* Section)
{
	PointerPosition.Reset();
	ChangeActiveSection(Section);
	PinnedSection = Section;
	PinnedOffset = MyPrismScrollBox.IsValid() ? MyPrismScrollBox->GetScrollOffset() : GetScrollOffset();
}

void UPrismScrollBox::SetActiveSection(UPrismSection* Section)
{
	EnsureSections();
	if (Section && FindSection(Section) == INDEX_NONE)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[ScrollBox] SetActiveSection Box=%s Section=%s Result=NotInThisBox"), *GetName(), *GetNameSafe(Section));
		return;
	}
	StopSectionScroll();
	PendingSection.Reset();
	if (Section)
	{
		PinSection(Section);
		return;
	}
	// The next tick finds the section being read.
	PointerPosition.Reset();
	PinnedSection.Reset();
}

void UPrismScrollBox::SetActiveSectionFollowsPointer(bool bInFollows)
{
	if (bActiveSectionFollowsPointer != bInFollows)
	{
		bActiveSectionFollowsPointer = bInFollows;
		PointerPosition.Reset();
	}
}

void UPrismScrollBox::UpdateEndSpace()
{
	// The space needed for the last section's start to reach Section Offset. The content as laid out may hold some end
	// space already: what is measured without it is what the content needs.
	float Space = 0.f;
	if (bEndSpaceForSections)
	{
		float LastStart = -1.f;
		for (const FPrismSectionSpan& Span : Spans)
		{
			LastStart = Span.bMeasured ? FMath::Max(LastStart, Span.Start) : LastStart;
		}
		const float Content = AlongScroll(FVector2f(MyPrismScrollBox->GetScrollPanelContentSize())) - MyPrismScrollBox->GetLaidOutEndSpace();
		const float ViewLength = MyPrismScrollBox->GetViewLength();
		if (LastStart >= 0.f && Content > ViewLength + PrismScrollSections::Tolerance)
		{
			Space = FMath::CeilToFloat(FMath::Max(LastStart - SectionOffset + ViewLength - Content, 0.f));
		}
	}
	// A new size changes the content's length, so the next tick measures again and arrives at the same size.
	MyPrismScrollBox->SetEndSpace(Space);
}

void UPrismScrollBox::HandleFocusNavigatedInside(const FWidgetPath& NewFocusPath)
{
	if (IsDesignTime() || !MyPrismScrollBox.IsValid())
	{
		return;
	}
	EnsureSections();
	// The deepest section on the path, from the focused widget up.
	UPrismSection* Found = nullptr;
	for (int32 PathIndex = NewFocusPath.Widgets.Num() - 1; PathIndex >= 0 && !Found; --PathIndex)
	{
		const TSharedRef<SWidget>& Widget = NewFocusPath.Widgets[PathIndex].Widget;
		if (&Widget.Get() == MyPrismScrollBox.Get())
		{
			break;
		}
		for (const TWeakObjectPtr<UPrismSection>& Each : Sections)
		{
			UPrismSection* Section = Each.Get();
			if (Section && Section->GetCachedWidget() == Widget)
			{
				Found = Section;
				break;
			}
		}
	}
	if (!Found)
	{
		return;
	}
	// Navigation scrolled the focused widget into view already (SPrismScrollBox::OnNavigation): the section stays active
	// at that offset, until the wheel, the bar or the stick moves the content.
	StopSectionScroll();
	PendingSection.Reset();
	PinSection(Found);
}

UPrismSection* UPrismScrollBox::GetParentSection(const UPrismSection* Section) const
{
	EnsureSections();
	const int32 Index = FindSection(Section);
	const int32 Parent = Spans.IsValidIndex(Index) ? Spans[Index].Parent : INDEX_NONE;
	return Sections.IsValidIndex(Parent) ? Sections[Parent].Get() : nullptr;
}

void UPrismScrollBox::ChangeActiveSection(UPrismSection* Section)
{
	if (ActiveSection.Get() == Section)
	{
		return;
	}
	ActiveSection = Section;

	// The section and every section it sits in are active: a category stays lit while a sub-category in it is read.
	TArray<bool, TInlineAllocator<16>> OnPath;
	OnPath.Init(false, Sections.Num());
	for (int32 Index = FindSection(Section); Sections.IsValidIndex(Index); Index = Spans[Index].Parent)
	{
		OnPath[Index] = true;
	}
	for (int32 Index = 0; Index < Sections.Num(); ++Index)
	{
		if (UPrismSection* Each = Sections[Index].Get())
		{
			Each->SetSectionActive(OnPath[Index]);
		}
	}

	const int32 Number = GetActiveSectionIndex();
	UE_LOG(LogPrismUI, Verbose, TEXT("[ScrollBox] ActiveSectionChanged Box=%s Section=%s Index=%d"), *GetName(), Section ? *Section->GetName() : TEXT("None"), Number);
	ActiveSectionChangedNative.Broadcast(Section, Number);
	OnActiveSectionChanged.Broadcast(Section, Number);
}

TArray<UPrismSection*> UPrismScrollBox::GetSections(bool bIncludeSubSections) const
{
	EnsureSections();
	TArray<UPrismSection*> Result;
	for (int32 Index = 0; Index < Sections.Num(); ++Index)
	{
		UPrismSection* Section = Sections[Index].Get();
		if (Section && (bIncludeSubSections || Spans[Index].Parent == INDEX_NONE))
		{
			Result.Add(Section);
		}
	}
	return Result;
}

UPrismSection* UPrismScrollBox::GetActiveSection() const
{
	return ActiveSection.Get();
}

int32 UPrismScrollBox::GetActiveSectionIndex() const
{
	EnsureSections();
	return PrismScrollSections::GetTopLevelNumber(Spans, FindSection(ActiveSection.Get()));
}

void UPrismScrollBox::ScrollToSection(UPrismSection* Section, bool bAnimate)
{
	if (!IsValid(Section))
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[ScrollBox] ScrollToSection Box=%s Result=NoSection"), *GetName());
		return;
	}
	// A closed section, or one inside a closed section, is opened first. At once, not over time: how far the content can
	// scroll depends on its height.
	EnsureSections();
	for (int32 Index = FindSection(Section); Sections.IsValidIndex(Index); Index = Spans[Index].Parent)
	{
		if (UPrismSection* Each = Sections[Index].Get(); Each && Each->OpenNow())
		{
			bSectionsMeasured = false;
		}
	}
	// Not laid out yet (or its content just changed): the next tick measures the sections and then scrolls.
	if (!MyPrismScrollBox.IsValid() || bSectionsDirty || !bSectionsMeasured)
	{
		PendingSection = Section;
		bPendingAnimate = bAnimate;
		return;
	}
	StartScrollToSection(Section, bAnimate);
}

void UPrismScrollBox::ScrollToSectionIndex(int32 SectionIndex, bool bAnimate)
{
	EnsureSections();
	const int32 Index = PrismScrollSections::FindTopLevelByNumber(Spans, SectionIndex);
	if (!Sections.IsValidIndex(Index))
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[ScrollBox] ScrollToSectionIndex Box=%s Index=%d Sections=%d Result=NoSuchSection"), *GetName(), SectionIndex, GetSections().Num());
		return;
	}
	ScrollToSection(Sections[Index].Get(), bAnimate);
}

void UPrismScrollBox::StartScrollToSection(UPrismSection* Section, bool bAnimate)
{
	const int32 Index = FindSection(Section);
	if (!Spans.IsValidIndex(Index) || !Spans[Index].bMeasured || !MyPrismScrollBox.IsValid())
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[ScrollBox] ScrollToSection Box=%s Section=%s Result=%s"), *GetName(), *GetNameSafe(Section),
			Index == INDEX_NONE ? TEXT("NotInThisBox") : TEXT("NotLaidOut"));
		return;
	}
	const FPrismScrollView View = MakeView();
	const float Target = PrismScrollSections::GetTargetOffset(Spans[Index], View, SectionOffset);

	StopSectionScroll();
	PointerPosition.Reset();
	ChangeActiveSection(Section);
	FPrismResolvedTransition Motion;
	ScrollTransition.Resolve(FPrismThemeRegistry::ResolveTheme(this), Motion);
	if (!bAnimate || Motion.IsInstant() || FMath::Abs(View.Offset - Target) <= PrismScrollSections::Tolerance)
	{
		MyPrismScrollBox->SetOffsetWithoutSmoothing(Target);
		PinnedSection = Section;
		PinnedOffset = Target;
		return;
	}

	PinnedSection.Reset();
	bScrollingToSection = true;
	ScrollTarget = Section;
	ScrollFrom = View.Offset;
	ScrollTo = Target;
	ScrollElapsed = 0.f;
	ScrollMotion = Motion;
	// From where the content is drawn now, which also stops a wheel scroll still easing towards its own offset.
	MyPrismScrollBox->SetOffsetWithoutSmoothing(ScrollFrom);
	ScrollLastSet = ScrollFrom;
	// A timer left from a scroll stopped this frame is still running and carries this one on.
	if (!ScrollTimer.IsValid())
	{
		ScrollTimer = MyPrismScrollBox->RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateUObject(this, &UPrismScrollBox::HandleSectionScrollTimer));
	}
}

void UPrismScrollBox::AdvanceSectionScroll(float DeltaSeconds)
{
	if (!bScrollingToSection || !MyPrismScrollBox.IsValid())
	{
		return;
	}
	// Another offset than the one asked for: the wheel, the bar, the stick or focus moved the content. It stays there.
	if (FMath::Abs(MyPrismScrollBox->GetScrollOffset() - ScrollLastSet) > PrismScrollSections::Tolerance)
	{
		StopSectionScroll();
		return;
	}
	ScrollElapsed += DeltaSeconds;
	const bool bDone = ScrollMotion.IsFinished(ScrollElapsed);
	const float Offset = bDone ? ScrollTo : FMath::Lerp(ScrollFrom, ScrollTo, ScrollMotion.Evaluate(ScrollElapsed));
	MyPrismScrollBox->SetOffsetWithoutSmoothing(Offset);
	ScrollLastSet = Offset;
	if (bDone)
	{
		UPrismSection* Target = ScrollTarget.Get();
		StopSectionScroll();
		PinnedSection = Target;
		PinnedOffset = ScrollTo;
	}
}

void UPrismScrollBox::StopSectionScroll()
{
	// The timer is not removed here: it may be the caller. It stops itself on its next call.
	bScrollingToSection = false;
	ScrollTarget.Reset();
}

EActiveTimerReturnType UPrismScrollBox::HandleSectionScrollTimer(double CurrentTime, float DeltaTime)
{
	AdvanceSectionScroll(DeltaTime);
	return bScrollingToSection ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
}
