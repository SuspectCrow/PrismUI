#include "Widgets/PrismMenuRow.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Core/PrismTheme.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismKeyHint.h"
#include "Widgets/PrismMenu.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"

bool UPrismMenuRow::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	return Super::Initialize();
}

void UPrismMenuRow::BuildDefaultWidgetTree()
{
	Background = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	IconRoom = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("IconRoom"));
	UOverlay* Marks = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Marks"));
	Icon = WidgetTree->ConstructWidget<UPrismIcon>(UPrismIcon::StaticClass(), TEXT("Icon"));
	CheckMark = WidgetTree->ConstructWidget<UPrismIndicator>(UPrismIndicator::StaticClass(), TEXT("CheckMark"));
	Label = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("Label"));
	KeyHint = WidgetTree->ConstructWidget<UPrismKeyHint>(UPrismKeyHint::StaticClass(), TEXT("KeyHint"));
	Arrow = WidgetTree->ConstructWidget<UPrismIndicator>(UPrismIndicator::StaticClass(), TEXT("Arrow"));

	CheckMark->SetKind(EPrismIndicatorKind::Check);
	Arrow->SetKind(EPrismIndicatorKind::Chevron);
	Label->SetColorMode(EPrismTextColorMode::Inherit);

	const TArray<UWidget*> MarkWidgets = { Icon, CheckMark };
	for (UWidget* Mark : MarkWidgets)
	{
		UOverlaySlot* MarkSlot = Marks->AddChildToOverlay(Mark);
		MarkSlot->SetHorizontalAlignment(HAlign_Center);
		MarkSlot->SetVerticalAlignment(VAlign_Center);
	}
	IconRoom->SetContent(Marks);
	const TArray<UWidget*> Parts = { IconRoom, Label, KeyHint, Arrow };
	for (UWidget* Part : Parts)
	{
		UHorizontalBoxSlot* PartSlot = Row->AddChildToHorizontalBox(Part);
		PartSlot->SetVerticalAlignment(VAlign_Center);
		if (Part == Label)
		{
			PartSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	}
	Background->SetContent(Row);
	// The whole row is there for the pointer, not only its parts.
	Background->SetVisibility(ESlateVisibility::Visible);
	WidgetTree->RootWidget = Background;
}

void UPrismMenuRow::Setup(UPrismMenu& InMenu, UPrismMenuItem& InItem, int32 InIndex, bool bInKeepIconRoom)
{
	Menu = &InMenu;
	Item = &InItem;
	Index = InIndex;
	bKeepIconRoom = bInKeepIconRoom;
	if (InItem.InputAction)
	{
		KeyHint->SetInputAction(InItem.InputAction);
	}
	else
	{
		KeyHint->SetKey(InItem.Key);
	}
	Refresh();
}

void UPrismMenuRow::Refresh(bool bAnimate)
{
	const UPrismMenu* MyMenu = Menu.Get();
	if (!MyMenu || !Item || !Background)
	{
		return;
	}
	const FPrismMenuLook& Look = MyMenu->GetEffectiveLook();
	FPrismInteractiveLook RowLook = Look.Row;
	if (Item->bDanger)
	{
		RowLook.Normal.bSetContentColor = true;
		RowLook.Normal.ContentColor = Look.DangerColor;
	}
	Background->SetLook(RowLook);
	Background->SetContentPadding(Look.RowPadding, Look.RowPaddingTokens);
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	FPrismSizeConstraints Size = Background->GetSizeConstraints();
	Size.bOverrideMinHeight = true;
	Size.MinHeight = Look.RowMinHeight.Resolve(Theme);
	Background->SetSizeConstraints(Size);

	const bool bCheck = Item->Kind == EPrismMenuItemKind::Check;
	IconRoom->SetVisibility(bKeepIconRoom ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	IconRoom->SetMinDesiredWidth(Look.IconSize.Resolve(Theme));
	Icon->SetSize(Look.IconSize);
	Icon->SetIcon(bCheck ? NAME_None : Item->Icon);
	Icon->SetVisibility(bCheck ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	CheckMark->SetVisibility(bCheck ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	Label->SetTypography(Look.RowTypography);
	Label->SetText(Item->Text);
	CastChecked<UHorizontalBoxSlot>(Label->Slot)->SetPadding(FMargin(bKeepIconRoom ? Look.IconSpacing : 0.f, 0.f, 0.f, 0.f));

	const bool bSubmenu = Item->HasSubmenu();
	const bool bKey = !bSubmenu && (Item->InputAction || Item->Key.IsValid());
	if (Look.KeyHintStyle)
	{
		KeyHint->SetStyle(Look.KeyHintStyle);
	}
	KeyHint->SetVisibility(bKey ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	CastChecked<UHorizontalBoxSlot>(KeyHint->Slot)->SetPadding(FMargin(Look.KeySpacing, 0.f, 0.f, 0.f));
	Arrow->SetVisibility(bSubmenu ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	// The mark points down; a submenu opens to the side the text runs to.
	Arrow->SetRenderTransformAngle(GSlateFlowDirection == EFlowDirection::RightToLeft ? 90.f : -90.f);
	CastChecked<UHorizontalBoxSlot>(Arrow->Slot)->SetPadding(FMargin(Look.KeySpacing, 0.f, 0.f, 0.f));
	UpdateStates(bAnimate);
}

void UPrismMenuRow::SetHighlighted(bool bInHighlighted)
{
	if (bHighlighted != bInHighlighted)
	{
		bHighlighted = bInHighlighted;
		UpdateStates(/*bAnimate*/ true);
	}
}

void UPrismMenuRow::UpdateStates(bool bAnimate)
{
	EPrismWidgetState States = EPrismWidgetState::None;
	if (Item && Item->Kind == EPrismMenuItemKind::Check && Item->bChecked)
	{
		EnumAddFlags(States, EPrismWidgetState::Selected);
	}
	if (Item && !Item->bEnabled)
	{
		EnumAddFlags(States, EPrismWidgetState::Disabled);
	}
	CheckMark->SetStateFlags(States, bAnimate);
	Arrow->SetStateFlags(States, bAnimate);
	if (bHighlighted)
	{
		// A disabled look takes no hover, but the highlight still has to show where it is.
		EnumAddFlags(States, Item && !Item->bEnabled ? EPrismWidgetState::Focused : EPrismWidgetState::Hovered);
	}
	Background->SetStateFlags(States, bAnimate);
}

void UPrismMenuRow::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (UPrismMenu* MyMenu = Menu.Get())
	{
		MyMenu->PointAt(Index, FVector2D(InMouseEvent.GetScreenSpacePosition()));
	}
}

FReply UPrismMenuRow::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// A resting pointer did not take the highlight when the row came under it; it does once it moves.
	if (UPrismMenu* MyMenu = Menu.Get())
	{
		MyMenu->PointAt(Index, FVector2D(InMouseEvent.GetScreenSpacePosition()));
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UPrismMenuRow::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (UPrismMenu* MyMenu = Menu.Get(); MyMenu && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		MyMenu->PressRow(Index);
	}
	// On to the menu, which keeps the focus.
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UPrismMenuRow::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (UPrismMenu* MyMenu = Menu.Get(); MyMenu && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		MyMenu->ReleaseRow(Index);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}
