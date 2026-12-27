#include "Widgets/PrismScrollBox.h"

#include "Brushes/SlateNoResource.h"
#include "Components/ScrollBoxSlot.h"
#include "Core/PrismTheme.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismVisualState.h"
#include "Slate/SPrismScrollBar.h"
#include "Slate/SPrismScrollBox.h"
#include "Slate/SPrismScrollFrame.h"
#include "Widgets/PrismScrollBarLook.h"
#include "Widgets/Layout/SScrollBox.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismScrollBox::UPrismScrollBox(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetAnimateWheelScrolling(true);

	// The engine's own edge shadows are off: Prism draws its own.
	const FSlateNoResource None;
	FScrollBoxStyle NoShadows = GetWidgetStyle();
	NoShadows.SetTopShadowBrush(None).SetBottomShadowBrush(None).SetLeftShadowBrush(None).SetRightShadowBrush(None);
	SetWidgetStyle(NoShadows);
}

const FPrismScrollLook& UPrismScrollBox::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

EPrismWidgetState UPrismScrollBox::GetThumbStateFlags() const
{
	return MyBar.IsValid() ? PrismScrollBarLook::GetThumbStates(*MyBar, GetIsEnabled()) : (GetIsEnabled() ? EPrismWidgetState::None : EPrismWidgetState::Disabled);
}

TSharedRef<SWidget> UPrismScrollBox::RebuildWidget()
{
	const EOrientation ScrollOrientation = GetOrientation();
	MyBar = SNew(SPrismScrollBar)
		.Orientation(ScrollOrientation)
		.OnInteractionChanged(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleBarInteractionChanged));

	// Built as UScrollBox::RebuildWidget builds it; the differences are the external bar and the engine's box with a
	// call after each tick for the sections (SPrismScrollBox). What the engine pushes again in SynchronizeProperties
	// is left to it.
	MyPrismScrollBox = SNew(SPrismScrollBox)
		.Style(&GetWidgetStyle())
		.ScrollBarStyle(&GetWidgetBarStyle())
		.ExternalScrollbar(MyBar)
		.Orientation(ScrollOrientation)
		.ConsumeMouseWheel(GetConsumeMouseWheel())
		.NavigationDestination(GetNavigationDestination())
		.NavigationScrollPadding(GetNavigationScrollPadding())
		.ScrollWhenFocusChanges(GetScrollWhenFocusChanges())
		.BackPadScrolling(IsBackPadScrolling())
		.FrontPadScrolling(IsFrontPadScrolling())
		.AnimateWheelScrolling(IsAnimateWheelScrolling())
		.ScrollAnimationInterpSpeed(GetScrollAnimationInterpolationSpeed())
		.WheelScrollMultiplier(GetWheelScrollMultiplier())
		.EnableTouchScrolling(GetIsTouchScrollingEnabled())
		.ConsumePointerInput(GetConsumePointerInput())
		.OnUserScrolled(BIND_UOBJECT_DELEGATE(FOnUserScrolled, SlateHandleUserScrolled))
		.OnScrollBarVisibilityChanged(BIND_UOBJECT_DELEGATE(FOnScrollBarVisibilityChanged, SlateHandleScrollBarVisibilityChanged))
		.OnFocusReceived(BIND_UOBJECT_DELEGATE(FOnScrollBoxFocusReceived, SlateHandleFocusReceived))
		.OnFocusLost(BIND_UOBJECT_DELEGATE(FOnScrollBoxFocusLost, SlateHandleFocusLost))
		.OnFocusChanging(BIND_UOBJECT_DELEGATE(FOnScrollBoxFocusChanging, SlateHandleFocusChanging));
	MyPrismScrollBox->SetOnTicked(FPrismOnScrollBoxTicked::CreateUObject(this, &UPrismScrollBox::UpdateSections));
	MyPrismScrollBox->SetOnPointerOverContent(FPrismOnPointerOverContent::CreateUObject(this, &UPrismScrollBox::HandlePointerOverContent));
	MyPrismScrollBox->SetOnFocusNavigatedInside(FPrismOnFocusNavigatedInside::CreateUObject(this, &UPrismScrollBox::HandleFocusNavigatedInside));
	MyScrollBox = MyPrismScrollBox;
	// New Slate: the sections are found and measured again on its first tick.
	bSectionsDirty = true;
	MeasuredContentLength = -1.f;
	MeasuredViewLength = -1.f;

	for (UPanelSlot* PanelSlot : Slots)
	{
		if (UScrollBoxSlot* TypedSlot = Cast<UScrollBoxSlot>(PanelSlot))
		{
			TypedSlot->Parent = this;
			TypedSlot->BuildSlot(MyScrollBox.ToSharedRef());
		}
	}

	MyFrame = SNew(SPrismScrollFrame)
		.Content(MyScrollBox)
		.ScrollBar(MyBar)
		.OnScrollBy(FPrismOnScrollBy::CreateSPLambda(MyPrismScrollBox.ToSharedRef(), [WeakBox = MyPrismScrollBox.ToWeakPtr()](float Amount)
		{
			if (const TSharedPtr<SPrismScrollBox> Box = WeakBox.Pin())
			{
				Box->StartFromWhatIsShown();
				Box->SetScrollOffset(FMath::Clamp(Box->GetScrollOffset() + Amount, 0.f, Box->GetScrollOffsetOfEnd()));
			}
		}));
	ThemeBinding.Bind(this);
	return MyFrame.ToSharedRef();
}

void UPrismScrollBox::SynchronizeProperties()
{
	// The engine pushes its own bar settings to the bar here; ApplyLook replaces them with Prism's right after.
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
}

void UPrismScrollBox::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	StopSectionScroll();
	MyBar.Reset();
	MyFrame.Reset();
	MyPrismScrollBox.Reset();
}

void UPrismScrollBox::ApplyLook()
{
	if (!MyFrame.IsValid())
	{
		return;
	}
	FPrismScrollFrameSettings Settings;
	Settings.Visibility = BarVisibility;
	Settings.Placement = BarPlacement;
	Settings.Gap = BarGap;
	Settings.bShowEdges = bShowEdgeShadows;
	Settings.bRightStick = bRightStickScroll;
	Settings.RightStickSpeed = RightStickSpeed;
	Settings.Orientation = GetOrientation();
	PrismScrollBarLook::ApplyFrame(*MyFrame, GetEffectiveLook(), Settings, FPrismThemeRegistry::ResolveTheme(this));
}

void UPrismScrollBox::SetShowEdgeShadows(bool bInShow)
{
	if (bShowEdgeShadows != bInShow)
	{
		bShowEdgeShadows = bInShow;
		ApplyLook();
	}
}

void UPrismScrollBox::ApplyThumb(bool bAnimate)
{
	if (!MyBar.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	PrismScrollBarLook::ApplyThumb(*MyBar, GetEffectiveLook().Thumb, GetIsEnabled(), Theme, bAnimate);
}

void UPrismScrollBox::HandleBarInteractionChanged()
{
	ApplyThumb(/*bAnimate*/ true);
}

void UPrismScrollBox::HandleThemeChanged()
{
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
}

void UPrismScrollBox::SetStyle(UPrismScrollStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		HandleThemeChanged();
	}
}

void UPrismScrollBox::SetLook(const FPrismScrollLook& InLook)
{
	Look = InLook;
	HandleThemeChanged();
}

void UPrismScrollBox::SetBarVisibility(EPrismScrollBarVisibility InVisibility)
{
	if (BarVisibility != InVisibility)
	{
		BarVisibility = InVisibility;
		ApplyLook();
	}
}

void UPrismScrollBox::SetBarPlacement(EPrismScrollBarPlacement InPlacement)
{
	BarPlacement = InPlacement;
	if (MyFrame.IsValid())
	{
		MyFrame->SetPlacement(BarPlacement, BarGap, GetOrientation());
	}
}

void UPrismScrollBox::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		HandleThemeChanged();
	}
}

#if WITH_EDITOR
const FText UPrismScrollBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
