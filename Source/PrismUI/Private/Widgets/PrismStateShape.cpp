#include "Widgets/PrismStateShape.h"

#include "Core/PrismTheme.h"
#include "Rendering/PrismVisualState.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismStyleAsset.h"

UPrismStateShape::UPrismStateShape(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Visible and reacting from the start: a surface panel that lights up on hover and shows a focus ring.
	Look.Normal.Shape.Fills.Emplace(FPrismColor(FName(TEXT("Surface"))));
	Look.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Md")));
	Look.Hovered.bOverrideFills = true;
	Look.Hovered.Fills.Emplace(FPrismColor(FName(TEXT("Surface.Hover"))));
	FPrismStroke FocusRing(FPrismColor(FName(TEXT("Focus"))), 2.f, EPrismStrokeAlignment::Outside);
	FocusRing.Width = FPrismScalar(FName(TEXT("Border.Thick")), 2.f);
	Look.Focused.AddedStrokes.Add(FocusRing);
}

const FPrismInteractiveLook& UPrismStateShape::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

void UPrismStateShape::SynchronizeProperties()
{
#if WITH_EDITORONLY_DATA
	if (IsDesignTime())
	{
		States = static_cast<EPrismWidgetState>(PreviewStates);
	}
#endif
	Super::SynchronizeProperties();
}

void UPrismStateShape::ApplyAppearance(bool bAnimate)
{
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismInteractiveLook& Source = GetEffectiveLook();

	FPrismVisualState Target;
	Source.Resolve(States, Theme, Target);

	if (bAnimate)
	{
		FPrismResolvedTransition Transition;
		Source.Transition.Resolve(Theme, Transition);
		MyShape->TransitionTo(Target, Transition);
	}
	else
	{
		MyShape->SetVisualState(Target);
	}
}

void UPrismStateShape::SetStyle(UPrismInteractiveStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		RefreshAppearance(/*bAnimate*/ false);
	}
}

void UPrismStateShape::SetLook(const FPrismInteractiveLook& InLook)
{
	Look = InLook;
	RefreshAppearance(/*bAnimate*/ false);
}

void UPrismStateShape::SetStateFlags(EPrismWidgetState InStates, bool bAnimate)
{
	if (States != InStates)
	{
		States = InStates;
		RefreshAppearance(bAnimate);
	}
}

void UPrismStateShape::SetState(EPrismWidgetState State, bool bActive, bool bAnimate)
{
	EPrismWidgetState NewStates = States;
	if (bActive)
	{
		EnumAddFlags(NewStates, State);
	}
	else
	{
		EnumRemoveFlags(NewStates, State);
	}
	SetStateFlags(NewStates, bAnimate);
}

void UPrismStateShape::SetStates(int32 InStates, bool bAnimate)
{
	SetStateFlags(static_cast<EPrismWidgetState>(InStates), bAnimate);
}

bool UPrismStateShape::HasState(EPrismWidgetState State) const
{
	return EnumHasAllFlags(States, State);
}
