#include "Widgets/PrismTileView.h"

#include "Core/PrismTheme.h"
#include "Slate/SPrismDropMark.h"
#include "Slate/SPrismTableViews.h"
#include "Styles/PrismDefaultStyles.h"
#include "Widgets/PrismItemCarry.h"
#include "Widgets/PrismScrollBarLook.h"
#include "Widgets/PrismTooltipPresenter.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismTileView::UPrismTileView(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Moving with the d-pad or the left stick moves focus only; accept (a click) selects. Right at the end of a line
	// goes on to the next line's first tile, left at its start back to the line before. Owner's choices, 2026-12-13.
	bSelectItemOnNavigation = false;
	bWrapHorizontalNavigation = true;
	// Coming back with keys or a gamepad, the focus goes to the chosen item. The engine leaves it on the list itself, which shows nothing.
	bReturnFocusToSelection = true;
}

const FPrismScrollLook& UPrismTileView::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

EPrismWidgetState UPrismTileView::GetThumbStateFlags() const
{
	return MyBar.IsValid() ? PrismScrollBarLook::GetThumbStates(*MyBar, GetIsEnabled()) : (GetIsEnabled() ? EPrismWidgetState::None : EPrismWidgetState::Disabled);
}

TSharedRef<STableViewBase> UPrismTileView::RebuildListWidget()
{
	const TSharedRef<SPrismTileView<UObject*>> TileWidget = ConstructTileView<SPrismTileView>();
	// The engine's tile view never reads this argument (UE 5.8: STileView::Construct), only its list and tree do.
	TileWidget->SetReturnFocusToSelection(bReturnFocusToSelection);
	MyBar = TileWidget->GetPrismScrollBar();
	MyFrame = TileWidget->GetScrollFrame();
	MyBar->SetOnInteractionChanged(FSimpleDelegate::CreateUObject(this, &UPrismTileView::HandleBarInteractionChanged));
	if (UsesItemDrag() && !IsDesignTime())
	{
		TileWidget->AddOverlay(SAssignNew(DropMark, SPrismDropMark));
		TileWidget->SetOnViewKey(FPrismOnViewKey::CreateUObject(this, &UPrismTileView::HandleViewKey));
		FPrismItemCarry::AddView(*this);
	}
	ThemeBinding.Bind(this);
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
	return TileWidget;
}

void UPrismTileView::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
}

void UPrismTileView::ReleaseSlateResources(bool bReleaseChildren)
{
	FPrismItemCarry::HandleViewReleased(*this);
	if (DropReason)
	{
		DropReason->Release();
		DropReason = nullptr;
	}
	DropMark.Reset();
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyBar.Reset();
	MyFrame.Reset();
}

void UPrismTileView::ApplyLook()
{
	if (!MyFrame.IsValid())
	{
		return;
	}
	if (UsesItemDrag())
	{
		NamedDragStyle.Resolve(*this, DragStyle, DragStyleName, PrismDefaultStyles::Get(*UPrismDragStyle::StaticClass()));
	}
	else
	{
		NamedDragStyle.Reset();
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

void UPrismTileView::ApplyThumb(bool bAnimate)
{
	if (!MyBar.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	PrismScrollBarLook::ApplyThumb(*MyBar, GetEffectiveLook().Thumb, GetIsEnabled(), Theme, bAnimate);
}

void UPrismTileView::HandleBarInteractionChanged()
{
	ApplyThumb(/*bAnimate*/ true);
}

void UPrismTileView::HandleThemeChanged()
{
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
}

void UPrismTileView::SetStyle(UPrismScrollStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		HandleThemeChanged();
	}
}

void UPrismTileView::SetLook(const FPrismScrollLook& InLook)
{
	Look = InLook;
	HandleThemeChanged();
}

void UPrismTileView::SetBarVisibility(EPrismScrollBarVisibility InVisibility)
{
	if (BarVisibility != InVisibility)
	{
		BarVisibility = InVisibility;
		ApplyLook();
	}
}

void UPrismTileView::SetBarPlacement(EPrismScrollBarPlacement InPlacement)
{
	if (BarPlacement != InPlacement)
	{
		BarPlacement = InPlacement;
		ApplyLook();
	}
}

void UPrismTileView::SetShowEdgeShadows(bool bInShow)
{
	if (bShowEdgeShadows != bInShow)
	{
		bShowEdgeShadows = bInShow;
		ApplyLook();
	}
}

void UPrismTileView::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		HandleThemeChanged();
	}
}

#if WITH_EDITOR
const FText UPrismTileView::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
