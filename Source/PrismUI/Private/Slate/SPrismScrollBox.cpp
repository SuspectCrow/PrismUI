#include "Slate/SPrismScrollBox.h"

#include "Types/NavigationMetaData.h"
#include "Widgets/Layout/SSpacer.h"

namespace SPrismScrollBoxPrivate
{
	/** Adds the widgets under the widget that can take focus, in tree order. What is inside one of them is its own. */
	void CollectFocusable(const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SWidget>>& OutWidgets)
	{
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			const TSharedRef<SWidget> Child = Children->GetChildAt(Index);
			if (!Child->GetVisibility().IsVisible() || !Child->IsEnabled())
			{
				continue;
			}
			if (Child->SupportsKeyboardFocus())
			{
				OutWidgets.Add(Child);
				continue;
			}
			CollectFocusable(Child, OutWidgets);
		}
	}
}

void SPrismScrollBox::Construct(const SScrollBox::FArguments& InArgs)
{
	SScrollBox::Construct(InArgs);
}

float SPrismScrollBox::GetPhysicalOffset() const
{
	return ScrollPanel.IsValid() ? ScrollPanel->PhysicalOffset : 0.f;
}

void SPrismScrollBox::SetOffsetWithoutSmoothing(float NewOffset)
{
	// A wheel scroll leaves the engine easing towards every offset set after it; a Prism scroll is eased already.
	bAnimateScroll = false;
	SetScrollOffset(NewOffset);
}

void SPrismScrollBox::StartFromWhatIsShown()
{
	const float End = GetScrollOffsetOfEnd();
	if (GetScrollOffset() > End)
	{
		SetScrollOffset(End);
	}
}

FReply SPrismScrollBox::OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	StartFromWhatIsShown();
	// The wheel turns under a resting pointer too, which is then what the player looks at.
	LastPointerPosition = FVector2f(MouseEvent.GetScreenSpacePosition());
	OnPointerOverContent.ExecuteIfBound(LastPointerPosition);
	return SScrollBox::OnMouseWheel(MyGeometry, MouseEvent);
}

void SPrismScrollBox::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SScrollBox::OnMouseLeave(MouseEvent);
	LastPointerPosition.Reset();
	OnPointerOverContent.ExecuteIfBound(LastPointerPosition);
}

FReply SPrismScrollBox::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// A finger, or a drag with the right button, scrolls from here; a pointer passing over does not.
	if (MouseEvent.IsTouchEvent() || IsRightClickScrolling())
	{
		StartFromWhatIsShown();
	}
	const FVector2f Position(MouseEvent.GetScreenSpacePosition());
	if (!MouseEvent.IsTouchEvent() && (!LastPointerPosition.IsSet() || !LastPointerPosition->Equals(Position)))
	{
		LastPointerPosition = Position;
		OnPointerOverContent.ExecuteIfBound(LastPointerPosition);
	}
	return SScrollBox::OnMouseMove(MyGeometry, MouseEvent);
}

void SPrismScrollBox::SetEndSpace(float Space)
{
	Space = FMath::Max(Space, 0.f);
	if (FMath::IsNearlyEqual(Space, EndSpace))
	{
		return;
	}
	EndSpace = Space;
	if (Space <= 0.f)
	{
		if (EndSpacer.IsValid())
		{
			RemoveSlot(EndSpacer.ToSharedRef());
			EndSpacer.Reset();
		}
		return;
	}
	const FVector2D Size = Orientation == Orient_Vertical ? FVector2D(0.0, Space) : FVector2D(Space, 0.0);
	if (EndSpacer.IsValid())
	{
		EndSpacer->SetSize(Size);
		return;
	}
	AddSlot()
	[
		SAssignNew(EndSpacer, SSpacer).Size(Size)
	];
}

float SPrismScrollBox::GetLaidOutEndSpace() const
{
	if (!EndSpacer.IsValid())
	{
		return 0.f;
	}
	const FVector2f Desired = EndSpacer->GetDesiredSize();
	return Orientation == Orient_Vertical ? Desired.Y : Desired.X;
}

void SPrismScrollBox::KeepEndSpaceLast()
{
	if (EndSpacer.IsValid())
	{
		const TSharedRef<SSpacer> Spacer = EndSpacer.ToSharedRef();
		RemoveSlot(Spacer);
		AddSlot()[Spacer];
	}
}

float SPrismScrollBox::GetViewLength() const
{
	if (!ScrollPanel.IsValid())
	{
		return 0.f;
	}
	const FVector2f Size = FindChildGeometry(CachedGeometry, ScrollPanel.ToSharedRef()).GetLocalSize();
	return Orientation == Orient_Vertical ? Size.Y : Size.X;
}

void SPrismScrollBox::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SScrollBox::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	OnTicked.ExecuteIfBound(AllottedGeometry);
}

void SPrismScrollBox::OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent)
{
	// Called once for each focus path the box is in, so twice when focus moves inside it: telling twice is harmless.
	SScrollBox::OnFocusChanging(PreviousFocusPath, NewWidgetPath, InFocusEvent);
	if (InFocusEvent.GetCause() == EFocusCause::Navigation && NewWidgetPath.IsValid() && NewWidgetPath.ContainsWidget(this))
	{
		OnFocusNavigatedInside.ExecuteIfBound(NewWidgetPath);
	}
}

FNavigationReply SPrismScrollBox::OnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent)
{
	// The engine moves focus one slot of the box at a time, to the first focusable widget of the next slot. A section is
	// one slot holding a whole column of buttons, so every button after its first was skipped. Along the scroll the
	// nearest widget in the content is taken instead, scrolled out of view or not. Across the scroll, and when a
	// navigation method was chosen (Details > Navigation > Navigation Method), the engine decides as before.
	const TSharedPtr<FNavigationMetaData> Navigation = GetMetaData<FNavigationMetaData>();
	const bool bMethodChosen = Navigation.IsValid() && Navigation->GetNavigationMethodStruct().IsValid();
	const int32 Step = GetStepAlongScroll(InNavigationEvent.GetNavigationType());
	if (bMethodChosen || Step == 0 || !ScrollPanel.IsValid())
	{
		return SScrollBox::OnNavigation(MyGeometry, InNavigationEvent);
	}

	bool bFocusInside = false;
	if (const TSharedPtr<SWidget> Next = FindNextAlongScroll(MyGeometry, InNavigationEvent.GetUserIndex(), Step, bFocusInside))
	{
		InternalScrollDescendantIntoView(MyGeometry, Next, false, NavigationDestination, NavigationScrollPadding);
		return FNavigationReply::Explicit(Next);
	}
	// Nothing further inside the box: the widget beyond it in that direction, as the engine does past its last slot.
	return bFocusInside ? SCompoundWidget::OnNavigation(MyGeometry, InNavigationEvent) : SScrollBox::OnNavigation(MyGeometry, InNavigationEvent);
}

int32 SPrismScrollBox::GetStepAlongScroll(EUINavigation Direction) const
{
	if (Orientation == Orient_Vertical)
	{
		return Direction == EUINavigation::Down ? 1 : Direction == EUINavigation::Up ? -1 : 0;
	}
	return Direction == EUINavigation::Right ? 1 : Direction == EUINavigation::Left ? -1 : 0;
}

TSharedPtr<SWidget> SPrismScrollBox::FindNextAlongScroll(const FGeometry& MyGeometry, int32 UserIndex, int32 Step, bool& bOutFocusInside) const
{
	using namespace SPrismScrollBoxPrivate;

	TArray<TSharedRef<SWidget>> Candidates;
	CollectFocusable(ScrollPanel.ToSharedRef(), Candidates);
	const TSharedRef<SWidget>* Focused = Candidates.FindByPredicate([UserIndex](const TSharedRef<SWidget>& Each)
	{
		return Each->HasUserFocus(UserIndex).IsSet() || Each->HasUserFocusedDescendants(UserIndex);
	});
	bOutFocusInside = Focused != nullptr;
	if (!Focused)
	{
		return nullptr;
	}

	// Where each one is laid out, scrolled out of view or not, in the box's own space. One not laid out (inside a
	// switcher's hidden page, say) is left out.
	TMap<TSharedRef<SWidget>, FArrangedWidget> Found;
	FindChildGeometries(MyGeometry, TSet<TSharedRef<SWidget>>(Candidates), Found);
	const bool bVertical = Orientation == Orient_Vertical;
	TArray<TSharedRef<SWidget>> Laid;
	TArray<FPrismNavigationSpan> Spans;
	int32 From = INDEX_NONE;
	for (const TSharedRef<SWidget>& Candidate : Candidates)
	{
		const FArrangedWidget* Arranged = Found.Find(Candidate);
		if (!Arranged)
		{
			continue;
		}
		const FVector2f TopLeft = MyGeometry.AbsoluteToLocal(FVector2f(Arranged->Geometry.GetAbsolutePosition()));
		const FVector2f BottomRight = MyGeometry.AbsoluteToLocal(FVector2f(Arranged->Geometry.GetAbsolutePosition() + Arranged->Geometry.GetAbsoluteSize()));
		FPrismNavigationSpan& Span = Spans.AddDefaulted_GetRef();
		Span.Start = bVertical ? TopLeft.Y : TopLeft.X;
		Span.End = bVertical ? BottomRight.Y : BottomRight.X;
		Span.Cross = bVertical ? (TopLeft.X + BottomRight.X) * 0.5f : (TopLeft.Y + BottomRight.Y) * 0.5f;
		From = Candidate == *Focused ? Laid.Num() : From;
		Laid.Add(Candidate);
	}
	const int32 Next = PrismScrollNavigation::PickNext(Spans, From, Step);
	return Laid.IsValidIndex(Next) ? Laid[Next].ToSharedPtr() : nullptr;
}

int32 PrismScrollNavigation::PickNext(TConstArrayView<FPrismNavigationSpan> Spans, int32 From, int32 Step)
{
	if (!Spans.IsValidIndex(From) || Step == 0)
	{
		return INDEX_NONE;
	}
	const FPrismNavigationSpan& Origin = Spans[From];
	int32 Best = INDEX_NONE;
	float BestGap = TNumericLimits<float>::Max();
	float BestCross = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Spans.Num(); ++Index)
	{
		const FPrismNavigationSpan& Span = Spans[Index];
		const float Gap = Step > 0 ? Span.Start - Origin.End : Origin.Start - Span.End;
		if (Index == From || Gap < -EdgeTolerance)
		{
			continue;
		}
		const float CrossDistance = FMath::Abs(Span.Cross - Origin.Cross);
		const bool bNearerRow = Gap < BestGap - EdgeTolerance;
		if (bNearerRow || (Gap <= BestGap + EdgeTolerance && CrossDistance < BestCross))
		{
			Best = Index;
			BestGap = bNearerRow ? Gap : FMath::Min(Gap, BestGap);
			BestCross = CrossDistance;
		}
	}
	return Best;
}
