#include "Widgets/PrismLayeredBar.h"

#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "PrismUIModule.h"
#include "Slate/SPrismLayeredBar.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismLayeredBarWidgetPrivate
{
	/** Bar lengths per second: across the whole bar in any frame. */
	constexpr float InstantTrailSpeed = 1.e6f;

	FPrismBarMarkerSetup ResolveMarker(const FPrismBarMarkerLook& Source, const UPrismTheme* Theme)
	{
		FPrismBarMarkerSetup Setup;
		Source.Look.Resolve(Theme, Setup.Shape);
		Setup.Width = Source.Width;
		Setup.Overhang = Source.Overhang;
		return Setup;
	}
}

UPrismLayeredBar::UPrismLayeredBar(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A bar shows something; it is not something to click.
	SetVisibilityInternal(ESlateVisibility::SelfHitTestInvisible);
}

const FPrismLayeredBarLook& UPrismLayeredBar::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

int32 UPrismLayeredBar::FindLayerIndex(FName Layer) const
{
	return GetEffectiveLook().Layers.IndexOfByPredicate([Layer](const FPrismBarLayer& Entry) { return Entry.Name == Layer; });
}

int32 UPrismLayeredBar::FindMarkerIndex(FName Marker) const
{
	return GetEffectiveLook().Markers.IndexOfByPredicate([Marker](const FPrismBarMarker& Entry) { return Entry.Name == Marker; });
}

TSharedRef<SWidget> UPrismLayeredBar::RebuildWidget()
{
	MyLayeredBar = SNew(SPrismLayeredBar);
	ThemeBinding.Bind(this);
	return MyLayeredBar.ToSharedRef();
}

void UPrismLayeredBar::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	if (!MyLayeredBar.IsValid())
	{
		return;
	}
	ApplyLook();
	// Building the widget or editing a property is not a hit: values appear where they are, with no trail.
	ApplyValues(/*bAnimate*/ false);
	MyLayeredBar->SnapTrails();
}

void UPrismLayeredBar::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyLayeredBar.Reset();
}

void UPrismLayeredBar::ApplyLook()
{
	if (!MyLayeredBar.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismLayeredBarLook& Source = GetEffectiveLook();

	FPrismShapeDesc Desc;
	Source.Track.Resolve(Theme, Desc);
	MyLayeredBar->SetTrackShape(Desc);

	TArray<FPrismBarLayerSetup, TInlineAllocator<8>> Setups;
	Setups.SetNum(Source.Layers.Num());
	for (int32 Index = 0; Index < Source.Layers.Num(); ++Index)
	{
		const FPrismBarLayer& Layer = Source.Layers[Index];
		FPrismBarLayerSetup& Setup = Setups[Index];
		Setup.Rule.Kind = Layer.Kind;
		Setup.Rule.Side = Layer.Side;
		Setup.Rule.Target = (Layer.Kind == EPrismBarLayerKind::Attached || Layer.Kind == EPrismBarLayerKind::Trail) ? FindLayerIndex(Layer.Target) : INDEX_NONE;
		Layer.Look.Resolve(Theme, Setup.Shape);
		Setup.bOwnShape = Layer.bOwnShape;
		Setup.bHasIcon = Layer.Icon.GetResourceObject() != nullptr && Layer.Icon.DrawAs != ESlateBrushDrawType::NoDrawType;
		Setup.Icon = Layer.Icon;
		Setup.IconColor = Layer.IconColor.Resolve(Theme);
		Setup.IconPlacement = Layer.IconPlacement;
		Setup.bPulse = Layer.bPulse;
		Setup.PulseMinOpacity = Layer.PulseMinOpacity;
		Setup.PulsePeriod = PrismMotion::GetLoopTime(Layer.PulsePeriod);
		Setup.TrailDelay = Layer.TrailDelay;
		// With reduced motion the trail still waits, because it shows what was lost, and then goes at once.
		Setup.TrailSpeed = PrismMotion::IsReduced() ? PrismLayeredBarWidgetPrivate::InstantTrailSpeed : Layer.TrailSpeed;
	}
	MyLayeredBar->SetLayers(Setups);
	MyLayeredBar->SetLayerGap(Source.LayerGap);
	MyLayeredBar->SetIconSpacing(Source.IconSpacing);

	MyLayeredBar->SetTicks(ToShare(Source.TickInterval), PrismLayeredBarWidgetPrivate::ResolveMarker(Source.TickLook, Theme));
	TArray<FPrismBarMarkerSetup, TInlineAllocator<4>> MarkerSetups;
	for (const FPrismBarMarker& Marker : Source.Markers)
	{
		MarkerSetups.Add(PrismLayeredBarWidgetPrivate::ResolveMarker(Marker.Look, Theme));
	}
	MyLayeredBar->SetMarkers(MarkerSetups);

	FPrismProgressLayout Layout;
	Layout.Direction = Direction;
	Layout.Thickness = Source.Thickness.Resolve(Theme);
	Layout.Length = Length;
	Layout.FillPadding = Source.FillPaddingTokens.Resolve(Theme, Source.FillPadding);
	Layout.Segments = FMath::Max(Segments, 1);
	Layout.SegmentGap = Source.SegmentGap;
	MyLayeredBar->SetLayout(Layout);
}

void UPrismLayeredBar::ApplyValues(bool bAnimate)
{
	if (!MyLayeredBar.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = bAnimate ? FPrismThemeRegistry::ResolveTheme(this) : nullptr;
	const TArray<FPrismBarLayer>& Layers = GetEffectiveLook().Layers;
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		FPrismResolvedTransition Transition;
		if (bAnimate)
		{
			Layers[Index].ValueTransition.Resolve(Theme, Transition);
		}
		MyLayeredBar->SetLayerValue(Index, ToShare(Values.FindRef(Layers[Index].Name)), Transition);
	}

	const TArray<FPrismBarMarker>& Markers = GetEffectiveLook().Markers;
	for (int32 Index = 0; Index < Markers.Num(); ++Index)
	{
		MyLayeredBar->SetMarkerValue(Index, ToShare(MarkerValues.FindRef(Markers[Index].Name)));
	}
}

void UPrismLayeredBar::HandleThemeChanged()
{
	// Also called when a style asset is edited: a layer added or renamed there picks up its value.
	ApplyLook();
	ApplyValues(/*bAnimate*/ false);
}

void UPrismLayeredBar::SetLayerValue(FName Layer, float Value, bool bAnimate)
{
	Values.Add(Layer, Value);
	if (!MyLayeredBar.IsValid())
	{
		return;
	}
	const int32 Index = FindLayerIndex(Layer);
	if (Index == INDEX_NONE)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[LayeredBar] SetLayerValue Widget=%s Layer=%s Result=NoSuchLayer"), *GetName(), *Layer.ToString());
		return;
	}
	FPrismResolvedTransition Transition;
	if (bAnimate)
	{
		GetEffectiveLook().Layers[Index].ValueTransition.Resolve(FPrismThemeRegistry::ResolveTheme(this), Transition);
	}
	MyLayeredBar->SetLayerValue(Index, Max > 0.f ? Value / Max : 0.f, Transition);
}

float UPrismLayeredBar::GetLayerValue(FName Layer) const
{
	return Values.FindRef(Layer);
}

void UPrismLayeredBar::SetMax(float InMax)
{
	InMax = FMath::Max(InMax, 0.f);
	if (Max != InMax)
	{
		Max = InMax;
		// A new maximum rescales every layer, tick and marker; it is not a hit, so nothing animates.
		ApplyLook();
		ApplyValues(/*bAnimate*/ false);
	}
}

void UPrismLayeredBar::SetMarkerValue(FName Marker, float Value)
{
	MarkerValues.Add(Marker, Value);
	if (!MyLayeredBar.IsValid())
	{
		return;
	}
	const int32 Index = FindMarkerIndex(Marker);
	if (Index == INDEX_NONE)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[LayeredBar] SetMarkerValue Widget=%s Marker=%s Result=NoSuchMarker"), *GetName(), *Marker.ToString());
		return;
	}
	MyLayeredBar->SetMarkerValue(Index, ToShare(Value));
}

float UPrismLayeredBar::GetMarkerValue(FName Marker) const
{
	return MarkerValues.FindRef(Marker);
}

void UPrismLayeredBar::SetDirection(EPrismProgressDirection InDirection)
{
	if (Direction != InDirection)
	{
		Direction = InDirection;
		ApplyLook();
	}
}

void UPrismLayeredBar::SetSegments(int32 InSegments)
{
	InSegments = FMath::Max(InSegments, 1);
	if (Segments != InSegments)
	{
		Segments = InSegments;
		ApplyLook();
	}
}

void UPrismLayeredBar::SetStyle(UPrismLayeredBarStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		ApplyLook();
		ApplyValues(/*bAnimate*/ false);
	}
}

void UPrismLayeredBar::SetLook(const FPrismLayeredBarLook& InLook)
{
	Look = InLook;
	ApplyLook();
	ApplyValues(/*bAnimate*/ false);
}

void UPrismLayeredBar::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		ApplyLook();
	}
}

#if WITH_EDITOR
const FText UPrismLayeredBar::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
