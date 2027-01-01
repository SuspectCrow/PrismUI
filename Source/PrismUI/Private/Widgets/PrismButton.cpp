#include "Widgets/PrismButton.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismDefaultStyles.h"
#include "Styles/PrismSpinnerStyle.h"
#include "Styles/PrismStyleAsset.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismLoadingFill.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismSpinner.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismButtonPrivate
{
	/** Replace: a ring about the height of a medium label, in the label's colour over a faint track of it. */
	constexpr float ReplaceRingSize = 18.f;
	constexpr float ReplaceRingThickness = 2.f;
	constexpr float ReplaceTrackOpacity = 0.25f;
	/** Beside: small dots that brighten in place, so the label's line stays still. */
	constexpr float BesideDotSize = 5.f;
	constexpr float BesideDotGap = 3.f;
	/** Beside: space between the label and the dots. */
	constexpr float BesideSpacing = 8.f;
	/** Between an icon and the label, without a style asset. */
	constexpr float IconSpacing = 8.f;
	/** How long the fill of a hold takes to go back from full: the theme's token, or this many seconds. */
	const FName RewindToken(TEXT("Duration.Slow"));
	constexpr float FallbackRewindTime = 0.3f;

	FPrismSpinnerLook MakeDefaultSpinnerLook(EPrismButtonBusyMode Mode)
	{
		FPrismSpinnerLook Look;
		Look.bUseContentColor = true;
		if (Mode == EPrismButtonBusyMode::Beside)
		{
			Look.Kind = EPrismSpinnerKind::Dots;
			Look.DotMotion = EPrismDotsMotion::Fade;
			Look.DotSize = FPrismScalar(BesideDotSize);
			Look.DotGap = FPrismScalar(BesideDotGap);
		}
		else
		{
			Look.Kind = EPrismSpinnerKind::Ring;
			Look.Size = FPrismScalar(ReplaceRingSize);
			Look.Thickness = FPrismScalar(ReplaceRingThickness);
			Look.TrackColor = FPrismColor(FLinearColor(1.f, 1.f, 1.f, ReplaceTrackOpacity));
		}
		return Look;
	}

	/** What a button's size decides. */
	struct FMeasures
	{
		FMargin Padding;
		FPrismScalar MinHeight;
		FName Typography;
		FPrismScalar IconSize;
	};

	FMeasures GetMeasures(const UPrismButtonStyle* Style, EPrismControlSize Size, const UPrismTheme* Theme)
	{
		if (Style && Style->bSetSize)
		{
			return { Style->PaddingTokens.Resolve(Theme, Style->Padding), Style->MinHeight, Style->LabelTypography, Style->IconSize };
		}
		const FPrismControlMetrics Metrics = PrismBuiltInStyles::GetControlMetrics(Size);
		return { Metrics.Padding, FPrismScalar(Metrics.HeightToken, Metrics.FallbackHeight), Metrics.Typography, FPrismScalar(Metrics.IconToken, Metrics.FallbackIconSize) };
	}
}

UPrismButton::UPrismButton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A placeholder for the designer: invariant, so it never lands in a game's list of texts to translate.
	LabelText = INVTEXT("Button");
}

void UPrismButton::BuildDefaultWidgetTree()
{
	UPrismStateShape* NewBackground = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	UPrismText* NewLabel = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("Label"));
	UPrismSpinner* NewSpinner = WidgetTree->ConstructWidget<UPrismSpinner>(UPrismSpinner::StaticClass(), TEXT("Spinner"));
	UPrismLoadingFill* NewFill = WidgetTree->ConstructWidget<UPrismLoadingFill>(UPrismLoadingFill::StaticClass(), TEXT("LoadingFill"));
	UOverlay* Content = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Content"));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	UPrismIcon* NewLeadingIcon = WidgetTree->ConstructWidget<UPrismIcon>(UPrismIcon::StaticClass(), TEXT("LeadingIcon"));
	UPrismIcon* NewTrailingIcon = WidgetTree->ConstructWidget<UPrismIcon>(UPrismIcon::StaticClass(), TEXT("TrailingIcon"));

	// The label follows the content colour of the button's look, state by state.
	NewLabel->SetColorMode(EPrismTextColorMode::Inherit);
	NewLabel->SetJustification(ETextJustify::Center);

	// The fill covers the whole background, so the background has no padding of its own: the row carries it instead.
	NewBackground->SetContentAlignment(HAlign_Fill, VAlign_Fill);
	NewBackground->SetContent(Content);
	if (UOverlaySlot* FillSlot = Content->AddChildToOverlay(NewFill))
	{
		FillSlot->SetHorizontalAlignment(HAlign_Fill);
		FillSlot->SetVerticalAlignment(VAlign_Fill);
	}
	if (UOverlaySlot* RowSlot = Content->AddChildToOverlay(Row))
	{
		RowSlot->SetHorizontalAlignment(HAlign_Center);
		RowSlot->SetVerticalAlignment(VAlign_Center);
	}
	// The icons take the content colour as the label does, a Prism Icon's default.
	for (UWidget* Part : { static_cast<UWidget*>(NewLeadingIcon), static_cast<UWidget*>(NewLabel), static_cast<UWidget*>(NewTrailingIcon) })
	{
		if (UHorizontalBoxSlot* PartSlot = Row->AddChildToHorizontalBox(Part))
		{
			PartSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	if (UOverlaySlot* SpinnerSlot = Content->AddChildToOverlay(NewSpinner))
	{
		SpinnerSlot->SetHorizontalAlignment(HAlign_Center);
		SpinnerSlot->SetVerticalAlignment(VAlign_Center);
	}

	WidgetTree->RootWidget = NewBackground;
	Background = NewBackground;
	Label = NewLabel;
	LeadingIcon = NewLeadingIcon;
	TrailingIcon = NewTrailingIcon;
	Spinner = NewSpinner;
	LoadingFill = NewFill;
	NativeContent = Content;
	NativeRow = Row;
}

bool UPrismButton::UsesForegroundColor() const
{
	// The label inherits the foreground, but the background shape gives its content the state's Content Color. State
	// overrides can change that colour but never take it away, so when Normal gives one every state does.
	return !PrismNativeTree::IsNativeClass(*this) || !GetActiveLook().Normal.bSetContentColor;
}

#if WITH_EDITOR
bool UPrismButton::CanEditChange(const FProperty* InProperty) const
{
	if (InProperty && InProperty->GetFName() == GET_MEMBER_NAME_CHECKED(UPrismButton, ControlSize))
	{
		const UPrismButtonStyle* ActiveStyle = GetActiveStyle();
		if (ActiveStyle && ActiveStyle->bSetSize)
		{
			return false;
		}
	}
	return Super::CanEditChange(InProperty);
}
#endif

const UPrismButtonStyle* UPrismButton::GetActiveStyle() const
{
	return PrismStyle ? PrismStyle.Get() : NamedStyle.Get<UPrismButtonStyle>();
}

const FPrismInteractiveLook& UPrismButton::GetActiveLook() const
{
	const UPrismButtonStyle* ActiveStyle = GetActiveStyle();
	return ActiveStyle ? ActiveStyle->Look : PrismBuiltInStyles::GetButtonLook(Variant);
}

void UPrismButton::RefreshStyle()
{
	NamedStyle.Resolve(*this, PrismStyle, VariantName, PrismDefaultStyles::GetButton(Variant));
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const UPrismButtonStyle* ActiveStyle = GetActiveStyle();
	const PrismButtonPrivate::FMeasures Measures = PrismButtonPrivate::GetMeasures(ActiveStyle, ControlSize, Theme);
	const FMargin& ContentPadding = Measures.Padding;
	const bool bNativeTree = NativeRow && NativeContent;

	if (Background)
	{
		Background->SetLook(GetActiveLook());
		// A button without a Blueprint pads its row instead, so the loading fill can reach the background's edges.
		Background->SetContentPadding(bNativeTree ? FMargin(0.f) : ContentPadding);

		const float MinHeightValue = Measures.MinHeight.Resolve(Theme);
		const float MinWidthValue = ActiveStyle ? ActiveStyle->MinWidth : 0.f;
		// Minimums only: a button grows with its label, and a Fill slot can still stretch it.
		FPrismSizeConstraints Constraints = Background->GetSizeConstraints();
		Constraints.bOverrideMinHeight = MinHeightValue > 0.f;
		Constraints.MinHeight = MinHeightValue;
		Constraints.bOverrideMinWidth = MinWidthValue > 0.f;
		Constraints.MinWidth = MinWidthValue;
		Background->SetSizeConstraints(Constraints);
	}

	if (Label)
	{
		Label->SetTypography(Measures.Typography);
		Label->SetText(LabelText);
	}
	ApplyIcons();

	if (bNativeTree)
	{
		if (UOverlaySlot* RowSlot = Cast<UOverlaySlot>(NativeRow->Slot))
		{
			RowSlot->SetPadding(ContentPadding);
			const EPrismContentAlignment Wanted = ActiveStyle && ActiveStyle->bSetContentAlignment ? ActiveStyle->ContentAlignment : ContentAlignment;
			RowSlot->SetHorizontalAlignment(Wanted == EPrismContentAlignment::Left ? HAlign_Left : Wanted == EPrismContentAlignment::Right ? HAlign_Right : HAlign_Center);
			if (Label)
			{
				// For a label of several lines.
				Label->SetJustification(Wanted == EPrismContentAlignment::Left ? ETextJustify::Left : Wanted == EPrismContentAlignment::Right ? ETextJustify::Right : ETextJustify::Center);
			}
		}
		ArrangeNativeSpinner();
	}
	else if (Spinner && LoadingSpinnerStyle)
	{
		Spinner->SetStyle(LoadingSpinnerStyle);
	}

	if (LoadingFill)
	{
		LoadingFill->SetShapeSource(Background);
	}
	ApplyLoadingParts(IsLoadingShown());
}

void UPrismButton::ApplyIcons()
{
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const UPrismButtonStyle* ActiveStyle = GetActiveStyle();
	const FPrismScalar IconSize = PrismButtonPrivate::GetMeasures(ActiveStyle, ControlSize, Theme).IconSize;
	const float IconSpacing = ActiveStyle ? ActiveStyle->IconSpacing.Resolve(Theme) : PrismButtonPrivate::IconSpacing;
	// A button with only an icon has no gap beside it, so the icon sits in the middle.
	const float Gap = LabelText.IsEmpty() ? 0.f : IconSpacing;

	const bool bNativeTree = NativeRow != nullptr;
	if (bNativeTree && Label)
	{
		// Empty text is still a pixel wide, which would push a lone icon off the middle.
		Label->SetVisibility(LabelText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	const auto Apply = [&IconSize, bNativeTree](UPrismIcon* Widget, FName Icon, const FMargin& SlotPadding)
	{
		if (!Widget)
		{
			return;
		}
		Widget->SetSize(IconSize);
		Widget->SetIcon(Icon);
		// Collapsed, the slot's padding goes too: a button without icons is as wide as its label.
		Widget->SetVisibility(Icon.IsNone() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		// A Blueprint lays its icons out itself.
		if (UHorizontalBoxSlot* IconSlot = bNativeTree ? Cast<UHorizontalBoxSlot>(Widget->Slot) : nullptr)
		{
			IconSlot->SetPadding(SlotPadding);
		}
	};
	Apply(LeadingIcon, LeadingIconName, FMargin(0.f, 0.f, Gap, 0.f));
	Apply(TrailingIcon, TrailingIconName, FMargin(Gap, 0.f, 0.f, 0.f));
}

void UPrismButton::ArrangeNativeSpinner()
{
	using namespace PrismButtonPrivate;
	if (!Spinner)
	{
		return;
	}

	const bool bBeside = BusyMode == EPrismButtonBusyMode::Beside;
	// Over the row for Replace (label and icons make way, the size stays); after it for Beside, taking room only while shown.
	UPanelWidget* WantedParent = bBeside ? static_cast<UPanelWidget*>(NativeRow) : static_cast<UPanelWidget*>(NativeContent);
	if (Spinner->GetParent() != WantedParent)
	{
		Spinner->RemoveFromParent();
		if (bBeside)
		{
			if (UHorizontalBoxSlot* SpinnerSlot = NativeRow->AddChildToHorizontalBox(Spinner))
			{
				SpinnerSlot->SetPadding(FMargin(BesideSpacing, 0.f, 0.f, 0.f));
				SpinnerSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		else if (UOverlaySlot* SpinnerSlot = NativeContent->AddChildToOverlay(Spinner))
		{
			SpinnerSlot->SetHorizontalAlignment(HAlign_Center);
			SpinnerSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	Spinner->SetKeepSpaceWhenStopped(!bBeside);
	if (UOverlaySlot* SpinnerSlot = Cast<UOverlaySlot>(Spinner->Slot))
	{
		// The row's padding, so the spinner is centred over it.
		SpinnerSlot->SetPadding(GetMeasures(GetActiveStyle(), ControlSize, FPrismThemeRegistry::ResolveTheme(this)).Padding);
	}

	if (LoadingSpinnerStyle)
	{
		Spinner->SetStyle(LoadingSpinnerStyle);
	}
	else
	{
		Spinner->SetStyle(nullptr);
		Spinner->SetLook(MakeDefaultSpinnerLook(BusyMode));
	}
}

void UPrismButton::ApplyLoadingParts(bool bLoadingShown)
{
	const bool bReplace = bLoadingShown && BusyMode == EPrismButtonBusyMode::Replace;
	const bool bSpinner = bLoadingShown && (BusyMode == EPrismButtonBusyMode::Replace || BusyMode == EPrismButtonBusyMode::Beside);
	bFillShowsLoading = bLoadingShown && BusyMode == EPrismButtonBusyMode::Fill;

	for (UWidget* Part : { static_cast<UWidget*>(Label), static_cast<UWidget*>(LeadingIcon), static_cast<UWidget*>(TrailingIcon) })
	{
		if (Part)
		{
			// Transparent, not hidden: the content still sizes the button, so it does not change size while loading.
			Part->SetRenderOpacity(bReplace ? 0.f : 1.f);
		}
	}
	if (Spinner && Spinner->IsActive() != bSpinner)
	{
		// The button has already waited for its delay; the spinner shows at once.
		Spinner->SetActiveImmediately(bSpinner);
	}
	ApplyFill();
}

void UPrismButton::ApplyFill()
{
	if (!LoadingFill)
	{
		return;
	}
	const bool bFillShowsHold = !bFillShowsLoading && ShownHold > 0.f;
	if (bFillShowsHold)
	{
		const UPrismButtonStyle* ActiveStyle = GetActiveStyle();
		const UPrismButtonStyle* Look = ActiveStyle ? ActiveStyle : GetDefault<UPrismButtonStyle>();
		TOptional<FLinearColor> Color;
		if (!Look->bHoldFillUsesContentColor)
		{
			Color = Look->HoldFillColor.Resolve(FPrismThemeRegistry::ResolveTheme(this));
		}
		LoadingFill->SetLookOverride(Color, Look->HoldFillOpacity);
	}
	else
	{
		LoadingFill->ClearLookOverride();
	}
	LoadingFill->SetProgress(bFillShowsHold ? ShownHold : LoadingProgress);
	LoadingFill->SetVisibility(bFillShowsLoading || bFillShowsHold ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

const FPrismButtonSounds& UPrismButton::GetEffectiveSounds() const
{
	const UPrismButtonStyle* ActiveStyle = GetActiveStyle();
	return ActiveStyle && ActiveStyle->bSetSounds ? ActiveStyle->Sounds : Sounds;
}

void UPrismButton::ShowHoldProgress(float Progress)
{
	// A hold that is done leaves at once: the click is the answer. One let go early goes back the way it came.
	const bool bDone = HoldProgress >= 1.f && Progress <= 0.f;
	HoldProgress = Progress;
	ShownHold = bDone ? 0.f : FMath::Max(ShownHold, HoldProgress);
	ApplyFill();
	UpdateRewindTimer();
}

void UPrismButton::AdvanceHoldRewind(float DeltaTime)
{
	using namespace PrismButtonPrivate;
	const float Seconds = PrismMotion::GetChangeTime(FPrismScalar(RewindToken, FallbackRewindTime).Resolve(FPrismThemeRegistry::ResolveTheme(this)));
	ShownHold = Seconds > UE_KINDA_SMALL_NUMBER ? FMath::Max(HoldProgress, ShownHold - DeltaTime / Seconds) : HoldProgress;
	ApplyFill();
}

void UPrismButton::UpdateRewindTimer()
{
	const TSharedPtr<SWidget> Widget = GetCachedWidget();
	if (ShownHold > HoldProgress && !RewindTimer.IsValid() && Widget.IsValid())
	{
		RewindTimer = Widget->RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateWeakLambda(this, [this](double CurrentTime, float DeltaTime)
		{
			AdvanceHoldRewind(DeltaTime);
			if (ShownHold > HoldProgress)
			{
				return EActiveTimerReturnType::Continue;
			}
			RewindTimer.Reset();
			return EActiveTimerReturnType::Stop;
		}));
	}
}

void UPrismButton::NativeDestruct()
{
	Super::NativeDestruct();
	// Nobody sees the way back of a closed screen, and it must not go on when the screen opens again.
	ShownHold = HoldProgress;
	ApplyFill();
}

void UPrismButton::ApplyStates(EPrismWidgetState States, bool bAnimate)
{
	if (Background)
	{
		Background->SetStateFlags(States, bAnimate);
	}
	ApplyLoadingParts(EnumHasAnyFlags(States, EPrismWidgetState::Loading));
}

void UPrismButton::SetContentAlignment(EPrismContentAlignment InAlignment)
{
	if (ContentAlignment != InAlignment)
	{
		ContentAlignment = InAlignment;
		RefreshStyle();
	}
}

void UPrismButton::SetBusyMode(EPrismButtonBusyMode InMode)
{
	if (BusyMode != InMode)
	{
		BusyMode = InMode;
		RefreshStyle();
	}
}

void UPrismButton::SetLoadingProgress(float InProgress)
{
	LoadingProgress = FMath::Clamp(InProgress, 0.f, 1.f);
	ApplyFill();
}

void UPrismButton::SetLabelText(const FText& InText)
{
	LabelText = InText;
	if (Label)
	{
		Label->SetText(LabelText);
	}
	ApplyIcons();
}

void UPrismButton::SetLeadingIconName(FName InIcon)
{
	if (LeadingIconName != InIcon)
	{
		LeadingIconName = InIcon;
		ApplyIcons();
	}
}

void UPrismButton::SetTrailingIconName(FName InIcon)
{
	if (TrailingIconName != InIcon)
	{
		TrailingIconName = InIcon;
		ApplyIcons();
	}
}

void UPrismButton::SetPrismStyle(UPrismButtonStyle* InStyle)
{
	if (PrismStyle != InStyle)
	{
		PrismStyle = InStyle;
		RefreshStyle();
	}
}

void UPrismButton::SetVariantName(FName InName)
{
	if (VariantName != InName)
	{
		VariantName = InName;
		RefreshStyle();
	}
}

void UPrismButton::SetVariant(EPrismButtonVariant InVariant)
{
	if (Variant != InVariant)
	{
		Variant = InVariant;
		RefreshStyle();
	}
}

void UPrismButton::SetControlSize(EPrismControlSize InSize)
{
	if (ControlSize != InSize)
	{
		ControlSize = InSize;
		RefreshStyle();
	}
}

#undef LOCTEXT_NAMESPACE
