#include "Styles/PrismLook.h"

#include "Core/PrismStats.h"
#include "Rendering/PrismVisualState.h"

namespace PrismLookPrivate
{
	/** Visits the overrides of the active states in the order they stack. The one place that order is written down. */
	void ForEachActiveOverride(const FPrismInteractiveLook& Look, EPrismWidgetState States, TFunctionRef<void(const FPrismLookOverride&)> Visit)
	{
		const bool bDisabled = EnumHasAnyFlags(States, EPrismWidgetState::Disabled);
		if (EnumHasAnyFlags(States, EPrismWidgetState::Selected))
		{
			Visit(Look.Selected);
		}
		if (EnumHasAnyFlags(States, EPrismWidgetState::Error))
		{
			Visit(Look.Error);
		}
		if (EnumHasAnyFlags(States, EPrismWidgetState::Loading))
		{
			Visit(Look.Loading);
		}
		// A disabled widget does not react to the pointer, whatever the caller still reports.
		if (!bDisabled && EnumHasAnyFlags(States, EPrismWidgetState::Hovered))
		{
			Visit(Look.Hovered);
		}
		if (!bDisabled && EnumHasAnyFlags(States, EPrismWidgetState::Pressed))
		{
			Visit(Look.Pressed);
		}
		if (EnumHasAnyFlags(States, EPrismWidgetState::Focused))
		{
			Visit(Look.Focused);
		}
		if (bDisabled)
		{
			Visit(Look.Disabled);
		}
	}
}

void FPrismLook::Resolve(const UPrismTheme* Theme, FPrismVisualState& OutState) const
{
	Resolve(Theme, FPrismResolvedColorAdjust(), OutState);
}

void FPrismLook::Resolve(const UPrismTheme* Theme, const FPrismResolvedColorAdjust& StateAdjust, FPrismVisualState& OutState) const
{
	// Every look resolve ends here, the interactive looks' included: one marker counts them all.
	PRISM_SCOPE_CYCLE(STAT_PrismLookResolve, "PrismUI.LookResolve");
	INC_DWORD_STAT(STAT_PrismLookResolves);
	Shape.Resolve(Theme, StateAdjust, OutState.Shape);
	OutState.bHasContentColor = bSetContentColor;
	OutState.ContentColor = bSetContentColor ? ContentColor.Resolve(Theme) : FLinearColor::White;
	OutState.Scale = FMath::Max(Scale, 0.f);
	OutState.Translation = FVector2f(Translation);
	OutState.RotationDegrees = Rotation;
}

void FPrismLookOverride::ApplyTo(FPrismLook& Look) const
{
	if (bOverrideFills)
	{
		Look.Shape.Fills = Fills;
	}
	if (bOverrideStrokes)
	{
		Look.Shape.Strokes = Strokes;
	}
	Look.Shape.Strokes.Append(AddedStrokes);
	if (bOverrideShadows)
	{
		Look.Shape.ShadowPreset = ShadowPreset;
		Look.Shape.Shadows = Shadows;
	}
	if (bOverrideCornerRadius)
	{
		Look.Shape.CornerRadius = CornerRadius;
	}
	if (bOverrideOpacity)
	{
		Look.Shape.Opacity = Opacity;
	}
	if (bOverrideContentColor)
	{
		Look.bSetContentColor = true;
		Look.ContentColor = ContentColor;
	}
	if (bOverrideScale)
	{
		Look.Scale = Scale;
	}
	if (bOverrideTranslation)
	{
		Look.Translation = Translation;
	}
	if (bOverrideRotation)
	{
		Look.Rotation = Rotation;
	}
}

void FPrismInteractiveLook::BuildLook(EPrismWidgetState States, FPrismLook& OutLook) const
{
	OutLook = Normal;
	PrismLookPrivate::ForEachActiveOverride(*this, States, [&OutLook](const FPrismLookOverride& Override)
	{
		Override.ApplyTo(OutLook);
	});
}

void FPrismInteractiveLook::Resolve(EPrismWidgetState States, const UPrismTheme* Theme, FPrismVisualState& OutState) const
{
	if (States == EPrismWidgetState::None)
	{
		// The common case needs no copy of the look.
		Normal.Resolve(Theme, OutState);
		return;
	}
	FPrismLook Look = Normal;
	FPrismResolvedColorAdjust StateAdjust;
	PrismLookPrivate::ForEachActiveOverride(*this, States, [&Look, &StateAdjust, Theme](const FPrismLookOverride& Override)
	{
		Override.ApplyTo(Look);
		StateAdjust.Combine(Override.ColorAdjust.Resolve(Theme));
	});
	Look.Resolve(Theme, StateAdjust, OutState);
}
