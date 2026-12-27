#include "Widgets/PrismProgressBar.h"

#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "Rendering/PrismShapeDesc.h"
#include "Slate/SPrismProgressBar.h"

#define LOCTEXT_NAMESPACE "PrismUI"

FPrismProgressBarLook::FPrismProgressBarLook()
{
	// A pill-shaped bar in the theme's colours. The buffer is the fill colour at a third of its strength.
	const FPrismCornerRadius Pill(FName(TEXT("Radius.Full")));
	Track = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Secondary"))), Pill);
	Fill = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Primary"))), Pill);
	Buffer = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Primary")), 0.35f), Pill);
}

UPrismProgressBar::UPrismProgressBar(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A progress bar shows something; it is not something to click.
	SetVisibilityInternal(ESlateVisibility::SelfHitTestInvisible);
}

const FPrismProgressBarLook& UPrismProgressBar::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

TSharedRef<SWidget> UPrismProgressBar::RebuildWidget()
{
	MyProgressBar = SNew(SPrismProgressBar);
	ThemeBinding.Bind(this);
	return MyProgressBar.ToSharedRef();
}

void UPrismProgressBar::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	if (!MyProgressBar.IsValid())
	{
		return;
	}
	ApplyLook();
	// Building the widget or editing a property is not progress: the value appears where it is.
	MyProgressBar->SetPercent(Percent);
	MyProgressBar->SetBufferPercent(BufferPercent);
	MyProgressBar->SetIndeterminate(bIndeterminate);
}

void UPrismProgressBar::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyProgressBar.Reset();
}

void UPrismProgressBar::ApplyLook()
{
	if (!MyProgressBar.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismProgressBarLook& Source = GetEffectiveLook();

	FPrismShapeDesc Desc;
	Source.Track.Resolve(Theme, Desc);
	MyProgressBar->SetTrackShape(Desc);
	Source.Fill.Resolve(Theme, Desc);
	MyProgressBar->SetFillShape(Desc);
	Source.Buffer.Resolve(Theme, Desc);
	MyProgressBar->SetBufferShape(Desc);

	FPrismProgressLayout Layout;
	Layout.Shape = Shape;
	Layout.Direction = Direction;
	Layout.Thickness = Source.Thickness.Resolve(Theme);
	Layout.Length = Shape == EPrismProgressShape::Ring ? Diameter : Length;
	Layout.FillPadding = Source.FillPaddingTokens.Resolve(Theme, Source.FillPadding);
	Layout.Segments = FMath::Max(Segments, 1);
	Layout.SegmentGap = Source.SegmentGap;
	Layout.MarqueeFraction = Source.MarqueeFraction;
	Layout.MarqueeDuration = PrismMotion::GetLoopTime(Source.MarqueeDuration);
	MyProgressBar->SetLayout(Layout);
}

void UPrismProgressBar::HandleThemeChanged()
{
	ApplyLook();
}

void UPrismProgressBar::SetPercent(float InPercent, bool bAnimate)
{
	const float NewPercent = FMath::Clamp(InPercent, 0.f, 1.f);
	const bool bChanged = Percent != NewPercent;
	Percent = NewPercent;
	if (MyProgressBar.IsValid())
	{
		FPrismResolvedTransition Transition;
		if (bAnimate)
		{
			GetEffectiveLook().ValueTransition.Resolve(FPrismThemeRegistry::ResolveTheme(this), Transition);
		}
		MyProgressBar->SetPercent(Percent, Transition);
	}
	if (bChanged)
	{
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::Percent);
	}
}

void UPrismProgressBar::SetPercentAnimated(float InPercent)
{
	SetPercent(InPercent);
}

void UPrismProgressBar::SetBufferPercent(float InPercent)
{
	BufferPercent = FMath::Clamp(InPercent, 0.f, 1.f);
	if (MyProgressBar.IsValid())
	{
		MyProgressBar->SetBufferPercent(BufferPercent);
	}
}

void UPrismProgressBar::SetIsIndeterminate(bool bInIndeterminate)
{
	bIndeterminate = bInIndeterminate;
	if (MyProgressBar.IsValid())
	{
		MyProgressBar->SetIndeterminate(bIndeterminate);
	}
}

void UPrismProgressBar::SetShape(EPrismProgressShape InShape)
{
	if (Shape != InShape)
	{
		Shape = InShape;
		ApplyLook();
	}
}

void UPrismProgressBar::SetDirection(EPrismProgressDirection InDirection)
{
	if (Direction != InDirection)
	{
		Direction = InDirection;
		ApplyLook();
	}
}

void UPrismProgressBar::SetSegments(int32 InSegments)
{
	InSegments = FMath::Max(InSegments, 1);
	if (Segments != InSegments)
	{
		Segments = InSegments;
		ApplyLook();
	}
}

void UPrismProgressBar::SetStyle(UPrismProgressBarStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		ApplyLook();
	}
}

void UPrismProgressBar::SetLook(const FPrismProgressBarLook& InLook)
{
	Look = InLook;
	ApplyLook();
}

void UPrismProgressBar::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		ApplyLook();
	}
}

#if WITH_EDITOR
const FText UPrismProgressBar::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
