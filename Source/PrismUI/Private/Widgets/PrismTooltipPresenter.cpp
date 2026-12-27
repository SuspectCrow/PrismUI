#include "Widgets/PrismTooltipPresenter.h"

#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Core/PrismFocusVisibility.h"
#include "Core/PrismMotion.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Types/ISlateMetaData.h"
#include "Widgets/SWidget.h"

namespace PrismTooltipPresenterPrivate
{
	/** The tooltip never comes closer to the screen's edge than this. */
	constexpr double ScreenMargin = 8.0;

	/** Hangs on a Slate widget and tells when that widget is destroyed. */
	class FSourceWatch : public ISlateMetaData
	{
	public:
		SLATE_METADATA_TYPE(FSourceWatch, ISlateMetaData)

		explicit FSourceWatch(FSimpleDelegate InOnDestroyed)
			: OnDestroyed(MoveTemp(InOnDestroyed))
		{
		}
		virtual ~FSourceWatch() override { OnDestroyed.ExecuteIfBound(); }

	private:
		FSimpleDelegate OnDestroyed;
	};

	bool IsVertical(EPrismTooltipPlacement Placement)
	{
		return Placement == EPrismTooltipPlacement::Top || Placement == EPrismTooltipPlacement::Bottom;
	}

	EPrismTooltipPlacement Opposite(EPrismTooltipPlacement Placement)
	{
		switch (Placement)
		{
		case EPrismTooltipPlacement::Top: return EPrismTooltipPlacement::Bottom;
		case EPrismTooltipPlacement::Bottom: return EPrismTooltipPlacement::Top;
		case EPrismTooltipPlacement::Left: return EPrismTooltipPlacement::Right;
		case EPrismTooltipPlacement::Right: return EPrismTooltipPlacement::Left;
		default: return Placement;
		}
	}

	/** Where a tooltip Size long starts along a side of its widget that goes from Min to Max. */
	double AlignOnSide(double Min, double Max, double Size, EPrismTooltipAlignment Alignment)
	{
		switch (Alignment)
		{
		case EPrismTooltipAlignment::Start: return Min;
		case EPrismTooltipAlignment::End: return Max - Size;
		default: return (Min + Max - Size) * 0.5;
		}
	}

	FVector2D PositionFor(const FBox2D& Anchor, FVector2D Size, EPrismTooltipPlacement Placement, double Offset, EPrismTooltipAlignment Alignment)
	{
		const double X = AlignOnSide(Anchor.Min.X, Anchor.Max.X, Size.X, Alignment);
		const double Y = AlignOnSide(Anchor.Min.Y, Anchor.Max.Y, Size.Y, Alignment);
		switch (Placement)
		{
		case EPrismTooltipPlacement::Bottom: return FVector2D(X, Anchor.Max.Y + Offset);
		case EPrismTooltipPlacement::Left: return FVector2D(Anchor.Min.X - Offset - Size.X, Y);
		case EPrismTooltipPlacement::Right: return FVector2D(Anchor.Max.X + Offset, Y);
		default: return FVector2D(X, Anchor.Min.Y - Offset - Size.Y);
		}
	}

	/** Does the tooltip fit on the screen along the axis its placement moves it on? */
	bool FitsOnMainAxis(FVector2D Position, FVector2D Size, FVector2D ScreenSize, EPrismTooltipPlacement Placement)
	{
		if (IsVertical(Placement))
		{
			return Position.Y >= ScreenMargin && Position.Y + Size.Y <= ScreenSize.Y - ScreenMargin;
		}
		return Position.X >= ScreenMargin && Position.X + Size.X <= ScreenSize.X - ScreenMargin;
	}
}

FVector2D UPrismTooltipPresenter::ComputeTooltipPosition(const FBox2D& Anchor, FVector2D TooltipSize, FVector2D ScreenSize, EPrismTooltipPlacement Placement, float Offset, EPrismTooltipPlacement& OutPlacement, EPrismTooltipAlignment Alignment)
{
	using namespace PrismTooltipPresenterPrivate;

	OutPlacement = Placement;
	FVector2D Position;

	if (Placement == EPrismTooltipPlacement::Cursor)
	{
		// Below and to the right of the pointer, where the pointer itself does not cover it; each axis flips to the
		// other side of the pointer by itself when the screen ends.
		Position = Anchor.Max + FVector2D(Offset, Offset);
		if (Position.X + TooltipSize.X > ScreenSize.X - ScreenMargin)
		{
			Position.X = Anchor.Min.X - Offset - TooltipSize.X;
		}
		if (Position.Y + TooltipSize.Y > ScreenSize.Y - ScreenMargin)
		{
			Position.Y = Anchor.Min.Y - Offset - TooltipSize.Y;
		}
	}
	else
	{
		Position = PositionFor(Anchor, TooltipSize, Placement, Offset, Alignment);
		if (!FitsOnMainAxis(Position, TooltipSize, ScreenSize, Placement))
		{
			const EPrismTooltipPlacement Other = Opposite(Placement);
			const FVector2D OtherPosition = PositionFor(Anchor, TooltipSize, Other, Offset, Alignment);
			if (FitsOnMainAxis(OtherPosition, TooltipSize, ScreenSize, Other))
			{
				Position = OtherPosition;
				OutPlacement = Other;
			}
		}
	}

	// Whatever side it ended up on, it stays on the screen. A tooltip larger than the screen starts at the margin.
	Position.X = FMath::Max(FMath::Min(Position.X, ScreenSize.X - ScreenMargin - TooltipSize.X), ScreenMargin);
	Position.Y = FMath::Max(FMath::Min(Position.Y, ScreenSize.Y - ScreenMargin - TooltipSize.Y), ScreenMargin);
	return Position;
}

FBox2D UPrismTooltipPresenter::ReachEdges(const FBox2D& Source, const FBox2D& Around, EPrismTooltipPlacement Placement)
{
	FBox2D Result = Source;
	if (PrismTooltipPresenterPrivate::IsVertical(Placement))
	{
		Result.Min.Y = FMath::Min(Source.Min.Y, Around.Min.Y);
		Result.Max.Y = FMath::Max(Source.Max.Y, Around.Max.Y);
	}
	else
	{
		Result.Min.X = FMath::Min(Source.Min.X, Around.Min.X);
		Result.Max.X = FMath::Max(Source.Max.X, Around.Max.X);
	}
	return Result;
}

void UPrismTooltipPresenter::Attach(UWidget& InHost, const TSharedRef<SWidget>& InSource)
{
	Hide();
	Host = &InHost;
	Source = InSource;
	bHovered = false;
	bFocused = false;
	InSource->AddMetadata(MakeShared<PrismTooltipPresenterPrivate::FSourceWatch>(FSimpleDelegate::CreateUObject(this, &UPrismTooltipPresenter::HandleSourceDestroyed)));
}

void UPrismTooltipPresenter::SetSettings(const FPrismTooltipSettings& InSettings)
{
	Settings = InSettings;
	if (!bShown || !Tooltip)
	{
		return;
	}
	if (Settings.Content.IsEmpty())
	{
		Hide();
		return;
	}
	Tooltip->SetStyle(Settings.Style, Settings.StyleName);
	Tooltip->SetContent(Settings.Content);
	UpdatePosition();
}

void UPrismTooltipPresenter::Release()
{
	Hide();
	Source.Reset();
	Tooltip = nullptr;
}

void UPrismTooltipPresenter::SetHovered(bool bInHovered)
{
	bHovered = bInHovered;
	if (bHovered)
	{
		RequestShow(/*bFromFocus*/ false);
	}
	else if (!bFocused || !Settings.bShowOnFocus)
	{
		Hide();
	}
}

void UPrismTooltipPresenter::SetFocus(bool bWithin, EFocusCause Cause)
{
	// The rule of the focus ring: CommonUI focuses a screen's first control when it opens, and a mouse user should no
	// more get its tooltip than its ring. A click focuses the widget too, but then the pointer is there and hover decides.
	const UWidget* MyHost = Host.Get();
	bFocused = bWithin && MyHost && PrismFocusVisibility::ShouldShow(Cause, MyHost->GetOwningLocalPlayer());
	if (!Settings.bShowOnFocus)
	{
		return;
	}
	if (bFocused)
	{
		RequestShow(/*bFromFocus*/ true);
	}
	else if (!bHovered)
	{
		Hide();
	}
}

void UPrismTooltipPresenter::HandleSourceDestroyed()
{
	// Slate tells a widget that is taken away neither that the pointer left nor that the focus did. Not for a source
	// that Attach has replaced: then there is a new one.
	if (!Source.IsValid())
	{
		bHovered = false;
		bFocused = false;
		Hide();
	}
}

void UPrismTooltipPresenter::RequestShow(bool bFromFocus)
{
	const TSharedPtr<SWidget> MySource = Source.Pin();
	const UWidget* MyHost = Host.Get();
	if (!MySource || !MyHost || MyHost->IsDesignTime() || bShown || Settings.Content.IsEmpty())
	{
		return;
	}
	bShownForFocus = bFromFocus;

	if (Settings.ShowDelay <= 0.f)
	{
		Show();
	}
	else if (!ShowTimer.IsValid())
	{
		ShowTimer = MySource->RegisterActiveTimer(Settings.ShowDelay, FWidgetActiveTimerDelegate::CreateWeakLambda(this, [this](double, float)
		{
			ShowTimer.Reset();
			Show();
			return EActiveTimerReturnType::Stop;
		}));
	}
}

void UPrismTooltipPresenter::Show()
{
	const TSharedPtr<SWidget> MySource = Source.Pin();
	const UWidget* MyHost = Host.Get();
	if (bShown || !MySource || !MyHost || MyHost->IsDesignTime())
	{
		return;
	}
	CancelTimers();

	if (!Tooltip)
	{
		const TSubclassOf<UPrismTooltipWidget> ClassToUse = Settings.TooltipClass ? Settings.TooltipClass : TSubclassOf<UPrismTooltipWidget>(UPrismTooltipWidget::StaticClass());
		// Owned by the host's player, so split-screen players get their own; themed from the host.
		APlayerController* OwningPlayer = MyHost->GetOwningPlayer();
		Tooltip = OwningPlayer ? CreateWidget<UPrismTooltipWidget>(OwningPlayer, ClassToUse) : CreateWidget<UPrismTooltipWidget>(MyHost->GetWorld(), ClassToUse);
		if (!Tooltip)
		{
			return;
		}
		Tooltip->SetThemeParent(MyHost);
		// The tooltip is something to read, never something to click or focus.
		Tooltip->SetVisibility(ESlateVisibility::HitTestInvisible);
		Tooltip->SetAlignmentInViewport(FVector2D::ZeroVector);
	}

	Tooltip->SetStyle(Settings.Style, Settings.StyleName);
	Tooltip->SetContent(Settings.Content);
	const float FadeInTime = PrismMotion::GetChangeTime(Settings.FadeInTime);
	Tooltip->SetRenderOpacity(FadeInTime > 0.f ? 0.f : 1.f);
	Tooltip->AddToViewport(Settings.ZOrder);
	bShown = true;
	UpdatePosition();

	if (FadeInTime > 0.f)
	{
		FadeElapsed = 0.f;
		FadeTimer = MySource->RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateWeakLambda(this, [this, FadeInTime](double, float DeltaTime)
		{
			if (!Tooltip || !bShown)
			{
				return EActiveTimerReturnType::Stop;
			}
			FadeElapsed += DeltaTime;
			const float Alpha = FMath::Clamp(FadeElapsed / FadeInTime, 0.f, 1.f);
			Tooltip->SetRenderOpacity(Alpha);
			if (Alpha < 1.f)
			{
				return EActiveTimerReturnType::Continue;
			}
			FadeTimer.Reset();
			return EActiveTimerReturnType::Stop;
		}));
	}
	if (Settings.Duration > 0.f)
	{
		HideTimer = MySource->RegisterActiveTimer(Settings.Duration, FWidgetActiveTimerDelegate::CreateWeakLambda(this, [this](double, float)
		{
			HideTimer.Reset();
			Hide();
			return EActiveTimerReturnType::Stop;
		}));
	}
	if (Settings.Placement == EPrismTooltipPlacement::Cursor && !bShownForFocus)
	{
		// Only while such a tooltip is on screen: not every Slate widget passes the pointer's moves on.
		FollowTimer = MySource->RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateWeakLambda(this, [this](double, float)
		{
			UWidget* Widget = Host.Get();
			if (!bShown || !Widget)
			{
				return EActiveTimerReturnType::Stop;
			}
			if (!UWidgetLayoutLibrary::GetMousePositionOnViewport(Widget).Equals(FollowedPosition))
			{
				UpdatePosition();
			}
			return EActiveTimerReturnType::Continue;
		}));
	}
}

void UPrismTooltipPresenter::Hide()
{
	CancelTimers();
	if (bShown)
	{
		bShown = false;
		if (Tooltip)
		{
			Tooltip->RemoveFromParent();
		}
	}
}

void UPrismTooltipPresenter::CancelTimers()
{
	if (const TSharedPtr<SWidget> MySource = Source.Pin())
	{
		for (TWeakPtr<FActiveTimerHandle>* Timer : { &ShowTimer, &HideTimer, &FadeTimer, &FollowTimer })
		{
			if (const TSharedPtr<FActiveTimerHandle> Handle = Timer->Pin())
			{
				MySource->UnRegisterActiveTimer(Handle.ToSharedRef());
			}
		}
	}
	ShowTimer.Reset();
	HideTimer.Reset();
	FadeTimer.Reset();
	FollowTimer.Reset();
}

void UPrismTooltipPresenter::UpdatePosition()
{
	const TSharedPtr<SWidget> MySource = Source.Pin();
	UWidget* WorldContext = Host.Get();
	if (!Tooltip || !MySource || !WorldContext)
	{
		return;
	}
	const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(WorldContext);
	if (ViewportScale <= 0.f)
	{
		return;
	}
	// Everything below is in viewport units: pixels divided by the DPI scale, the units widgets are laid out in.
	const FVector2D ScreenSize = UWidgetLayoutLibrary::GetViewportSize(WorldContext) / ViewportScale;

	const bool bCursorPlacement = Settings.Placement == EPrismTooltipPlacement::Cursor;
	const EPrismTooltipPlacement Wanted = (bCursorPlacement && bShownForFocus) ? EPrismTooltipPlacement::Bottom : Settings.Placement;

	// The arrow's room is part of the size. On the opposite side, should it end up there, it is as much.
	Tooltip->ReserveArrow(Wanted);
	Tooltip->ForceLayoutPrepass();
	const FVector2D TooltipSize = Tooltip->GetDesiredSize();

	const auto GetRectangle = [WorldContext](const SWidget& Widget)
	{
		const FGeometry& Geometry = Widget.GetCachedGeometry();
		FVector2D PixelPosition;
		FVector2D TopLeft;
		FVector2D BottomRight;
		USlateBlueprintLibrary::LocalToViewport(WorldContext, Geometry, FVector2D::ZeroVector, PixelPosition, TopLeft);
		USlateBlueprintLibrary::LocalToViewport(WorldContext, Geometry, FVector2D(Geometry.GetLocalSize()), PixelPosition, BottomRight);
		return FBox2D(TopLeft, BottomRight);
	};
	FBox2D Anchor;
	if (bCursorPlacement && !bShownForFocus)
	{
		const FVector2D PointerPosition = UWidgetLayoutLibrary::GetMousePositionOnViewport(WorldContext);
		Anchor = FBox2D(PointerPosition, PointerPosition);
		FollowedPosition = PointerPosition;
	}
	else
	{
		Anchor = GetRectangle(*MySource);
		if (const TSharedPtr<SWidget> Around = Surrounding.Pin())
		{
			Anchor = ReachEdges(Anchor, GetRectangle(*Around), Wanted);
		}
	}

	EPrismTooltipPlacement UsedPlacement;
	const FVector2D Position = ComputeTooltipPosition(Anchor, TooltipSize, ScreenSize, Wanted, Settings.Offset, UsedPlacement, Settings.Alignment);
	if (UsedPlacement != Wanted)
	{
		Tooltip->ReserveArrow(UsedPlacement);
	}
	const FVector2D Aim = Anchor.GetCenter() - Position;
	Tooltip->PointArrow(UsedPlacement, static_cast<float>(PrismTooltipPresenterPrivate::IsVertical(UsedPlacement) ? Aim.X : Aim.Y));
	Tooltip->SetPositionInViewport(Position, /*bRemoveDPIScale*/ false);
}
