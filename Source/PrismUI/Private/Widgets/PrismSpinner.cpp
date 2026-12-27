#include "Widgets/PrismSpinner.h"

#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "Slate/SPrismSpinner.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismSpinner::UPrismSpinner(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A spinner shows something; it is not something to click.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

const FPrismSpinnerLook& UPrismSpinner::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

TSharedRef<SWidget> UPrismSpinner::RebuildWidget()
{
	MySpinner = SNew(SPrismSpinner);
	ThemeBinding.Bind(this);
	return MySpinner.ToSharedRef();
}

void UPrismSpinner::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	if (!MySpinner.IsValid())
	{
		return;
	}
	ApplyLook();
	MySpinner->SetTiming(ShowDelay, MinShowTime);
	MySpinner->SetKeepSpaceWhenStopped(bKeepSpaceWhenStopped);
	// Building the widget or editing a property is not the work starting: a spinner set active shows at once.
	MySpinner->SetActiveImmediate(bActive);
}

void UPrismSpinner::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MySpinner.Reset();
}

void UPrismSpinner::ApplyLook()
{
	if (!MySpinner.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismSpinnerLook& Source = GetEffectiveLook();

	FPrismSpinnerParams Params;
	Params.Kind = Source.Kind;
	Params.Size = FMath::Max(Source.Size.Resolve(Theme), 0.f);
	Params.Color = Source.Color.Resolve(Theme);
	Params.TrackColor = Source.TrackColor.Resolve(Theme);
	Params.bUseContentColor = Source.bUseContentColor;
	Params.Height = FMath::Max(Source.Height.Resolve(Theme), 0.f);
	Params.BarLength = FMath::Max(Source.BarLength.Resolve(Theme), 0.f);
	Params.BarShape = Source.BarShape;
	Params.WaveHeight = FMath::Max(Source.WaveHeight.Resolve(Theme), 0.f);
	Params.WaveCount = FMath::Max(Source.WaveCount, 0.f);
	Params.Bend = Source.Bend.Resolve(Theme);
	Params.Thickness = FMath::Max(Source.Thickness.Resolve(Theme), 0.f);
	Params.OutlineShape = Source.OutlineShape;
	Params.CornerRadius = FMath::Max(Source.CornerRadius.Resolve(Theme), 0.f);
	Params.Sides = FMath::Clamp(Source.Sides, 3, 12);
	Params.Rotation = Source.Rotation;
	Params.ArcLength = Source.ArcLength;
	Params.ArcCount = FMath::Clamp(Source.ArcCount, 1, SPrismSpinner::MaxArcCount);
	Params.ArcGap = FMath::Max(Source.ArcGap, 0.f);
	Params.ArcMotion = Source.ArcMotion;
	Params.MinArcLength = Source.MinArcLength;
	Params.GrowCycleTime = PrismMotion::GetLoopTime(Source.GrowCycleTime);
	Params.bRoundCaps = Source.bRoundCaps;
	Params.RevolutionTime = PrismMotion::GetLoopTime(Source.RevolutionTime);
	Params.DotCount = FMath::Clamp(Source.DotCount, SPrismSpinner::MinDotCount, SPrismSpinner::MaxDotCount);
	Params.DotSize = FMath::Max(Source.DotSize.Resolve(Theme), 0.f);
	Params.DotGap = FMath::Max(Source.DotGap.Resolve(Theme), 0.f);
	Params.DotMotion = Source.DotMotion;
	Params.CycleTime = PrismMotion::GetLoopTime(Source.CycleTime);
	MySpinner->SetParams(Params);
}

void UPrismSpinner::HandleThemeChanged()
{
	ApplyLook();
}

void UPrismSpinner::SetActive(bool bInActive)
{
	bActive = bInActive;
	if (MySpinner.IsValid())
	{
		MySpinner->SetActive(bActive);
	}
}

void UPrismSpinner::SetActiveImmediately(bool bInActive)
{
	bActive = bInActive;
	if (MySpinner.IsValid())
	{
		MySpinner->SetActiveImmediate(bActive);
	}
}

bool UPrismSpinner::IsShown() const
{
	return MySpinner.IsValid() && MySpinner->IsShown();
}

void UPrismSpinner::SetKeepSpaceWhenStopped(bool bInKeepSpace)
{
	bKeepSpaceWhenStopped = bInKeepSpace;
	if (MySpinner.IsValid())
	{
		MySpinner->SetKeepSpaceWhenStopped(bKeepSpaceWhenStopped);
	}
}

void UPrismSpinner::SetStyle(UPrismSpinnerStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		ApplyLook();
	}
}

void UPrismSpinner::SetLook(const FPrismSpinnerLook& InLook)
{
	Look = InLook;
	ApplyLook();
}

void UPrismSpinner::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		ApplyLook();
	}
}

#if WITH_EDITOR
const FText UPrismSpinner::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
