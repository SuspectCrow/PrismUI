#include "Slate/SPrismCarousel.h"

#include "Core/PrismTheme.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/PrismFocusable.h"
#include "Slate/SPrismCarouselParts.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismCarouselStyle.h"

void SPrismCarousel::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
	OnTurn = InArgs._OnTurn;
	CanAdvance = InArgs._CanAdvance;
	OnStatesChanged = InArgs._OnStatesChanged;

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SAssignNew(Pages, SPrismCarouselPages).OnPageClicked(this, &SPrismCarousel::HandlePageAsked)
			]
			+ SOverlay::Slot()
			[
				SAssignNew(Frame, SPrismShape).Visibility(EVisibility::HitTestInvisible)
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Expose(PreviousSlot)
			[
				SAssignNew(PreviousArrow, SPrismCarouselArrow).PointsRight(false).OnInteractionChanged(OnStatesChanged).OnClicked(FSimpleDelegate::CreateSP(this, &SPrismCarousel::RequestStep, -1, true))
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Expose(NextSlot)
			[
				SAssignNew(NextArrow, SPrismCarouselArrow).PointsRight(true).OnInteractionChanged(OnStatesChanged).OnClicked(FSimpleDelegate::CreateSP(this, &SPrismCarousel::RequestStep, 1, true))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Expose(DotsSlot)
		[
			SAssignNew(Dots, SPrismCarouselDots).OnDotClicked(this, &SPrismCarousel::HandlePageAsked)
		]
	];
}

void SPrismCarousel::InsertPage(const TSharedRef<SWidget>& Page, int32 Index, int32 NewActivePage)
{
	Pages->InsertPage(Page, Index);
	if (Pages->GetActivePage() != NewActivePage)
	{
		Pages->SetActivePage(NewActivePage);
	}
	RefreshDots();
	UpdateTimer();
}

void SPrismCarousel::RemovePage(int32 Index, int32 NewActivePage)
{
	const FFocusedUsers Users = Index == Pages->GetActivePage() ? FindFocusedUsers() : FFocusedUsers();
	Pages->RemovePage(Index);
	Pages->SetActivePage(NewActivePage);
	if (SupportsKeyboardFocus())
	{
		MoveFocus(Users, /*bFromEnd*/ false);
	}
	RefreshDots();
	UpdateTimer();
}

void SPrismCarousel::SetLook(const FPrismCarouselLook& Look, const FPrismCarouselBehavior& InBehavior, const UPrismTheme* Theme, bool bFocusVisible, bool bAnimate)
{
	if (Behavior.AdvanceSeconds != InBehavior.AdvanceSeconds)
	{
		AdvanceElapsed = 0.f;
	}
	Behavior = InBehavior;
	Look.Transition.Resolve(Theme, PageTransition);

	FPrismCarouselLayout Layout;
	Layout.Peek = FMath::Max(Behavior.Peek, 0.f);
	Layout.Spacing = FMath::Max(Look.PageSpacing.Resolve(Theme), 0.f);
	Layout.NeighborOpacity = Look.NeighborOpacity;
	Layout.NeighborScale = Look.NeighborScale;
	Layout.bWrap = Behavior.bWrap;
	Pages->SetLayout(Layout);

	const bool bSeveral = Pages->GetNumPages() > 1;
	const float HeadSize = Look.ArrowHeadSize.Resolve(Theme);
	const float Inset = Look.ArrowInset.Resolve(Theme);
	for (const int32 Direction : { -1, 1 })
	{
		const TSharedPtr<SPrismCarouselArrow>& Arrow = GetArrow(Direction > 0);
		Arrow->SetVisibility(Behavior.bShowArrows && bSeveral ? EVisibility::Visible : EVisibility::Collapsed);
		Arrow->SetEnabled(GetStep(Direction) != INDEX_NONE);
		Arrow->SetLook(Look.Arrow, Look.ArrowSize, HeadSize, Theme, bAnimate);
	}
	PreviousSlot->SetPadding(FMargin(Inset, 0.f, 0.f, 0.f));
	NextSlot->SetPadding(FMargin(0.f, 0.f, Inset, 0.f));

	FPrismVisualState FrameState;
	Look.Frame.Resolve(bFocusVisible ? EPrismWidgetState::Focused : EPrismWidgetState::None, Theme, FrameState);
	FPrismResolvedTransition FrameTransition;
	if (bAnimate)
	{
		Look.Frame.Transition.Resolve(Theme, FrameTransition);
	}
	Frame->TransitionTo(FrameState, FrameTransition);

	FPrismCarouselDotsLook DotsLook;
	DotsLook.Size = Look.DotSize;
	DotsLook.ActiveWidth = Look.ActiveDotWidth;
	DotsLook.Spacing = Look.DotSpacing;
	DotsLook.Color = Look.DotColor.Resolve(Theme);
	DotsLook.HoveredColor = Look.HoveredDotColor.Resolve(Theme);
	DotsLook.ActiveColor = Look.ActiveDotColor.Resolve(Theme);
	Dots->SetLook(DotsLook);
	const bool bDots = Behavior.bShowDots && bSeveral;
	Dots->SetVisibility(bDots ? EVisibility::Visible : EVisibility::Collapsed);
	DotsSlot->SetPadding(FMargin(0.f, bDots ? Look.DotsGap.Resolve(Theme) : 0.f, 0.f, 0.f));
	RefreshDots();
	UpdateTimer();
}

void SPrismCarousel::SetActivePage(int32 Page, int32 Direction, bool bAnimate)
{
	const FFocusedUsers Users = bTurningAtEdge ? FFocusedUsers() : FindFocusedUsers();
	const bool bFromEnd = Direction < 0 || (Direction == 0 && Page < Pages->GetActivePage());
	Pages->SetActivePage(Page, Direction, bAnimate ? PageTransition : FPrismResolvedTransition());
	AdvanceElapsed = 0.f;
	MoveFocus(Users, bFromEnd);
	RefreshDots();
	UpdateTimer();
	OnStatesChanged.ExecuteIfBound();
}

//~ Focus

SPrismCarousel::FFocusedUsers SPrismCarousel::FindFocusedUsers() const
{
	FFocusedUsers Users;
	const TSharedPtr<SWidget> Holder = Pages->GetActiveHolder();
	if (Holder.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().ForEachUser([this, &Users, &Holder](FSlateUser& User)
		{
			const TSharedPtr<SWidget> Focused = User.GetFocusedWidget();
			if (Focused.IsValid() && (Focused.Get() == this || User.HasFocusedDescendants(Holder.ToSharedRef())))
			{
				FFocusedUser& Found = Users.AddDefaulted_GetRef();
				Found.Index = User.GetUserIndex();
				Found.Cause = Focused->HasUserFocus(Found.Index).Get(EFocusCause::SetDirectly);
			}
		});
	}
	return Users;
}

void SPrismCarousel::MoveFocus(const FFocusedUsers& Users, bool bFromEnd)
{
	for (const FFocusedUser& User : Users)
	{
		FSlateApplication::Get().SetUserFocus(User.Index, GetFocusTarget(bFromEnd), User.Cause);
	}
}

bool SPrismCarousel::SupportsKeyboardFocus() const
{
	return Pages.IsValid() && Pages->GetNumPages() > 0;
}

TSharedRef<SWidget> SPrismCarousel::GetFocusTarget(bool bFromEnd)
{
	if (const TSharedPtr<SWidget> Holder = Pages->GetActiveHolder())
	{
		TArray<TSharedRef<SWidget>> Focusable;
		PrismFocusable::Collect(Holder.ToSharedRef(), Focusable);
		if (!Focusable.IsEmpty())
		{
			return bFromEnd ? Focusable.Last() : Focusable[0];
		}
	}
	return AsShared();
}

FReply SPrismCarousel::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	// The carousel is the larger target, so the focus finds it first; it belongs to what is on the page.
	const TSharedRef<SWidget> Target = GetFocusTarget(/*bFromEnd*/ false);
	if (&Target.Get() != this)
	{
		return FReply::Handled().SetUserFocus(Target, InFocusEvent.GetCause());
	}
	OnStatesChanged.ExecuteIfBound();
	return FReply::Handled();
}

void SPrismCarousel::OnFocusLost(const FFocusEvent& InFocusEvent)
{
	SCompoundWidget::OnFocusLost(InFocusEvent);
	OnStatesChanged.ExecuteIfBound();
}

FNavigationReply SPrismCarousel::OnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent)
{
	const EUINavigation Navigation = InNavigationEvent.GetNavigationType();
	const int32 Direction = Navigation == EUINavigation::Left ? -1 : Navigation == EUINavigation::Right ? 1 : 0;
	if (Direction != 0 && GetStep(Direction) != INDEX_NONE)
	{
		return FNavigationReply::CustomBoundary(FNavigationDelegate::CreateSP(this, &SPrismCarousel::HandleEdge));
	}
	return SCompoundWidget::OnNavigation(MyGeometry, InNavigationEvent);
}

TSharedPtr<SWidget> SPrismCarousel::HandleEdge(EUINavigation Navigation)
{
	const int32 Direction = Navigation == EUINavigation::Left ? -1 : 1;
	TGuardValue<bool> Guard(bTurningAtEdge, true);
	RequestStep(Direction, /*bByPlayer*/ true);
	return GetFocusTarget(Direction < 0);
}

//~ Pages

int32 SPrismCarousel::GetStep(int32 Direction) const
{
	const int32 Num = Pages->GetNumPages();
	const int32 Page = Pages->GetActivePage() + Direction;
	if (Num < 2)
	{
		return INDEX_NONE;
	}
	if (Behavior.bWrap)
	{
		return (Page + Num) % Num;
	}
	return Page >= 0 && Page < Num ? Page : INDEX_NONE;
}

void SPrismCarousel::RequestStep(int32 Direction, bool bByPlayer)
{
	const int32 Page = GetStep(Direction);
	if (Page != INDEX_NONE)
	{
		OnTurn.ExecuteIfBound(Page, Direction, bByPlayer);
	}
}

void SPrismCarousel::HandlePageAsked(int32 Page)
{
	if (Page != Pages->GetActivePage())
	{
		OnTurn.ExecuteIfBound(Page, 0, /*bByPlayer*/ true);
	}
}

//~ Time

void SPrismCarousel::SetAdvanceStopped(bool bStopped)
{
	bAdvanceStopped = bStopped;
	AdvanceElapsed = 0.f;
	RefreshDots();
	UpdateTimer();
}

bool SPrismCarousel::IsAdvancing() const
{
	return Behavior.AdvanceSeconds > 0.f && !bAdvanceStopped && Pages->GetNumPages() > 1;
}

bool SPrismCarousel::IsAdvanceWaiting() const
{
	return IsHovered() || HasAnyUserFocusOrFocusedDescendants() || (CanAdvance.IsBound() && !CanAdvance.Execute());
}

void SPrismCarousel::AdvanceTime(float DeltaTime)
{
	Pages->Advance(DeltaTime);
	if (IsAdvancing() && !IsAdvanceWaiting())
	{
		AdvanceElapsed += FMath::Max(DeltaTime, 0.f);
		if (AdvanceElapsed >= Behavior.AdvanceSeconds)
		{
			AdvanceElapsed = 0.f;
			// After the last page the time goes back to the first one, also where the player's arrows end.
			const int32 Next = GetStep(1);
			OnTurn.ExecuteIfBound(Next == INDEX_NONE ? 0 : Next, Next == INDEX_NONE ? 0 : 1, /*bByPlayer*/ false);
		}
	}
	RefreshDots();
}

void SPrismCarousel::RefreshDots()
{
	TOptional<float> Progress;
	if (IsAdvancing())
	{
		Progress = AdvanceElapsed / Behavior.AdvanceSeconds;
	}
	Dots->SetPosition(Pages->GetNumPages(), Pages->GetPosition(), Behavior.bWrap, Progress);
}

void SPrismCarousel::UpdateTimer()
{
	if (!Timer.IsValid() && (Pages->IsMoving() || IsAdvancing()))
	{
		Timer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismCarousel::HandleTimer));
	}
}

EActiveTimerReturnType SPrismCarousel::HandleTimer(double CurrentTime, float DeltaTime)
{
	AdvanceTime(DeltaTime);
	if (Pages->IsMoving() || IsAdvancing())
	{
		return EActiveTimerReturnType::Continue;
	}
	// Forgotten now, not when Slate lets it go: a turn in between starts a new one.
	Timer.Reset();
	return EActiveTimerReturnType::Stop;
}
