#include "Widgets/PrismScrollBarLook.h"

#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismVisualState.h"
#include "Slate/SPrismScrollBar.h"
#include "Slate/SPrismScrollFrame.h"
#include "Styles/PrismScrollStyle.h"

void PrismScrollBarLook::ApplyFrame(SPrismScrollFrame& Frame, const FPrismScrollLook& Look, const FPrismScrollFrameSettings& Settings, const UPrismTheme* Theme)
{
	if (const TSharedPtr<SPrismScrollBar> Bar = Frame.GetScrollBar())
	{
		ApplyBar(*Bar, Look, Theme, Settings.Visibility);
	}

	// Designed for the top edge; a horizontal widget's start is its left edge.
	const bool bVertical = Settings.Orientation == Orient_Vertical;
	FPrismShapeDesc Start;
	FPrismShapeDesc End;
	FaceEdge(Look.EdgeShadow, bVertical ? 0 : 270).Resolve(Theme, Start);
	FaceEdge(Look.EdgeShadow, bVertical ? 180 : 90).Resolve(Theme, End);
	Frame.GetEdges()->SetEdges(Settings.bShowEdges, Start, End, FMath::Max(Look.EdgeShadowSize.Resolve(Theme), 0.f), Settings.Orientation);
	Frame.GetEdges()->SetFade(Look.EdgeEffect == EPrismScrollEdgeEffect::Fade);

	Frame.SetPlacement(Settings.Placement, Settings.Gap, Settings.Orientation);
	Frame.SetRightStick(Settings.bRightStick, Settings.RightStickSpeed);
}

FPrismShapeAppearance PrismScrollBarLook::FaceEdge(const FPrismShapeAppearance& TopEdge, int32 RotationDegrees)
{
	const int32 QuarterTurns = ((RotationDegrees / 90) % 4 + 4) % 4;
	FPrismShapeAppearance Result = TopEdge;
	if (QuarterTurns == 0)
	{
		return Result;
	}
	for (FPrismFill& Fill : Result.Fills)
	{
		if (Fill.Type == EPrismFillType::LinearGradient || Fill.Type == EPrismFillType::AngularGradient)
		{
			Fill.Angle = FMath::Fmod(Fill.Angle + 90.f * static_cast<float>(QuarterTurns), 360.f);
		}
		if (Fill.Type == EPrismFillType::RadialGradient || Fill.Type == EPrismFillType::AngularGradient)
		{
			// A quarter turn clockwise on screen (y down) around the middle: up goes right, right goes down.
			for (int32 Turn = 0; Turn < QuarterTurns; ++Turn)
			{
				const FVector2D FromMiddle = Fill.Center - FVector2D(0.5, 0.5);
				Fill.Center = FVector2D(0.5 - FromMiddle.Y, 0.5 + FromMiddle.X);
				Fill.Radius = FVector2D(Fill.Radius.Y, Fill.Radius.X);
			}
		}
	}
	// Radii run top-left, top-right, bottom-right, bottom-left: a quarter turn clockwise takes each one to the next.
	const FVector4 Radii = TopEdge.CornerRadius.Radii;
	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		Result.CornerRadius.Radii[Corner] = Radii[(Corner + 4 - QuarterTurns) % 4];
	}
	for (int32 Turn = 0; Turn < QuarterTurns; ++Turn)
	{
		Result.CornerRadius.CornerTokens = Result.CornerRadius.CornerTokens.GetTurned();
	}
	return Result;
}

void PrismScrollBarLook::ApplyBar(SPrismScrollBar& Bar, const FPrismScrollLook& Look, const UPrismTheme* Theme, EPrismScrollBarVisibility Visibility)
{
	FPrismShapeDesc Desc;
	Look.Track.Resolve(Theme, Desc);
	Bar.SetTrackShape(Desc);

	FPrismScrollBarLayout Layout;
	Layout.Thickness = FMath::Max(Look.Thickness.Resolve(Theme), 0.f);
	const float Hover = Look.HoverThickness.Resolve(Theme);
	Layout.HoverThickness = Hover > 0.f ? Hover : Layout.Thickness;
	Layout.Padding = Look.PaddingTokens.Resolve(Theme, Look.Padding);
	Layout.Visibility = Visibility;
	Layout.AutoHideDelay = FMath::Max(Look.AutoHideDelay, 0.f);
	Look.Transition.Resolve(Theme, Layout.Transition);
	Bar.SetLayout(Layout);
}

EPrismWidgetState PrismScrollBarLook::GetThumbStates(const SPrismScrollBar& Bar, bool bEnabled)
{
	EPrismWidgetState States = EPrismWidgetState::None;
	if (!bEnabled)
	{
		States |= EPrismWidgetState::Disabled;
	}
	if (Bar.IsHovered())
	{
		States |= EPrismWidgetState::Hovered;
	}
	if (Bar.IsDraggingThumb())
	{
		States |= EPrismWidgetState::Pressed;
	}
	return States;
}

void PrismScrollBarLook::ApplyThumb(SPrismScrollBar& Bar, const FPrismInteractiveLook& Thumb, bool bEnabled, const UPrismTheme* Theme, bool bAnimate)
{
	FPrismVisualState Target;
	Thumb.Resolve(GetThumbStates(Bar, bEnabled), Theme, Target);
	FPrismResolvedTransition Transition;
	if (bAnimate)
	{
		Thumb.Transition.Resolve(Theme, Transition);
	}
	Bar.SetThumbState(Target, Transition);
}
