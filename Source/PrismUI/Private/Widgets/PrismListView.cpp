#include "Widgets/PrismListView.h"

#include "Core/PrismTheme.h"
#include "Slate/SPrismTableViews.h"
#include "Widgets/PrismScrollBarLook.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismListView::UPrismListView(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Moving with the d-pad or the left stick moves focus only; accept (a click) selects. Owner's choice, 2026-12-13.
	bSelectItemOnNavigation = false;
	// Coming back with keys or a gamepad, the focus goes to the chosen item. The engine leaves it on the list itself, which shows nothing.
	bReturnFocusToSelection = true;
}

const FPrismScrollLook& UPrismListView::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

EPrismWidgetState UPrismListView::GetThumbStateFlags() const
{
	return MyBar.IsValid() ? PrismScrollBarLook::GetThumbStates(*MyBar, GetIsEnabled()) : (GetIsEnabled() ? EPrismWidgetState::None : EPrismWidgetState::Disabled);
}

TSharedRef<STableViewBase> UPrismListView::RebuildListWidget()
{
	const TSharedRef<SPrismListView<UObject*>> ListWidget = ConstructListView<SPrismListView>();
	MyBar = ListWidget->GetPrismScrollBar();
	MyFrame = ListWidget->GetScrollFrame();
	MyBar->SetOnInteractionChanged(FSimpleDelegate::CreateUObject(this, &UPrismListView::HandleBarInteractionChanged));
	ThemeBinding.Bind(this);
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
	return ListWidget;
}

void UPrismListView::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
}

void UPrismListView::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyBar.Reset();
	MyFrame.Reset();
}

void UPrismListView::ApplyLook()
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

void UPrismListView::ApplyThumb(bool bAnimate)
{
	if (!MyBar.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	PrismScrollBarLook::ApplyThumb(*MyBar, GetEffectiveLook().Thumb, GetIsEnabled(), Theme, bAnimate);
}

void UPrismListView::HandleBarInteractionChanged()
{
	ApplyThumb(/*bAnimate*/ true);
}

void UPrismListView::HandleThemeChanged()
{
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
}

void UPrismListView::SetStyle(UPrismScrollStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		HandleThemeChanged();
	}
}

void UPrismListView::SetLook(const FPrismScrollLook& InLook)
{
	Look = InLook;
	HandleThemeChanged();
}

void UPrismListView::SetBarVisibility(EPrismScrollBarVisibility InVisibility)
{
	if (BarVisibility != InVisibility)
	{
		BarVisibility = InVisibility;
		ApplyLook();
	}
}

void UPrismListView::SetBarPlacement(EPrismScrollBarPlacement InPlacement)
{
	if (BarPlacement != InPlacement)
	{
		BarPlacement = InPlacement;
		ApplyLook();
	}
}

void UPrismListView::SetShowEdgeShadows(bool bInShow)
{
	if (bShowEdgeShadows != bInShow)
	{
		bShowEdgeShadows = bInShow;
		ApplyLook();
	}
}

void UPrismListView::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		HandleThemeChanged();
	}
}

#if WITH_EDITOR
const FText UPrismListView::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
