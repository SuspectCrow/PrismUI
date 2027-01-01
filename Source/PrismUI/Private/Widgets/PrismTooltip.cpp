#include "Widgets/PrismTooltip.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/VerticalBox.h"
#include "Slate/PrismTooltipArrow.h"
#include "Slate/SPrismShape.h"
#include "Slate/SPrismTooltipTrigger.h"
#include "Styles/PrismDefaultStyles.h"
#include "Styles/PrismTooltipStyle.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTooltipPresenter.h"
#include "Widgets/SNullWidget.h"

#define LOCTEXT_NAMESPACE "PrismUI"

bool UPrismTooltipWidget::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	return Super::Initialize();
}

void UPrismTooltipWidget::BuildDefaultWidgetTree()
{
	UPrismShape* NewPanel = WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("TooltipPanel"));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	UImage* NewIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IconImage"));
	UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Lines"));

	UPrismText* NewTitle = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("TitleText"));
	UPrismText* NewBody = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("BodyText"));
	UPrismText* NewHint = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("HintText"));

	Lines->AddChildToVerticalBox(NewTitle);
	Lines->AddChildToVerticalBox(NewBody);
	Lines->AddChildToVerticalBox(NewHint);

	if (UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(NewIcon))
	{
		IconSlot->SetVerticalAlignment(VAlign_Top);
	}
	Row->AddChildToHorizontalBox(Lines);

	NewPanel->SetContent(Row);
	WidgetTree->RootWidget = NewPanel;

	TooltipPanel = NewPanel;
	TitleText = NewTitle;
	BodyText = NewBody;
	HintText = NewHint;
	IconImage = NewIcon;
	ApplyStyle(*GetDefault<UPrismTooltipStyle>());
}

const UPrismTooltipStyle* UPrismTooltipWidget::GetActiveStyle() const
{
	return Style ? Style.Get() : NamedStyle.Get<UPrismTooltipStyle>();
}

void UPrismTooltipWidget::SetStyle(UPrismTooltipStyle* InStyle, FName InStyleName)
{
	const bool bHadStyle = GetActiveStyle() != nullptr;
	Style = InStyle;
	// A Blueprint has a design of its own, which only a style it was given replaces.
	NamedStyle.Resolve(*this, Style, InStyleName, PrismDefaultStyles::Get(*UPrismTooltipStyle::StaticClass()), PrismNativeTree::IsNativeClass(*this));
	const UPrismTooltipStyle* ActiveStyle = GetActiveStyle();
	// Again for the same asset too: it may have been edited since the tooltip was last shown.
	if (ActiveStyle || bHadStyle)
	{
		ApplyStyle(ActiveStyle ? *ActiveStyle : *GetDefault<UPrismTooltipStyle>());
	}
}

void UPrismTooltipWidget::ApplyStyle(const UPrismTooltipStyle& InStyle)
{
	if (TooltipPanel)
	{
		TooltipPanel->SetAppearance(InStyle.Panel);
		TooltipPanel->SetContentPadding(InStyle.Padding, InStyle.PaddingTokens);
	}
	const auto StyleText = [&InStyle](UPrismText* Text, FName Typography, const FPrismColor& Color)
	{
		if (Text)
		{
			Text->SetTypography(Typography);
			Text->SetTextColor(Color);
		}
	};
	StyleText(TitleText, InStyle.TitleTypography, InStyle.TitleColor);
	StyleText(BodyText, InStyle.BodyTypography, InStyle.BodyColor);
	StyleText(HintText, InStyle.HintTypography, InStyle.HintColor);
	if (BodyText)
	{
		// Not Auto Wrap Text as well: that wraps at the width the text was given, which rounding can make a hair less than
		// its own. The last word of a short text then drops to a second line, after the tooltip has been placed.
		BodyText->SetWrapTextAt(InStyle.MaxTextWidth);
	}
	if (IconImage)
	{
		IconImage->SetDesiredSizeOverride(FVector2D(InStyle.IconSize, InStyle.IconSize));
		if (UHorizontalBoxSlot* IconSlot = GetClass()->IsNative() ? Cast<UHorizontalBoxSlot>(IconImage->Slot) : nullptr)
		{
			IconSlot->SetPadding(FMargin(0.f, 0.f, InStyle.IconSpacing, 0.f));
		}
	}
}

bool UPrismTooltipWidget::HasArrow(EPrismTooltipPlacement Placement) const
{
	const UPrismTooltipStyle* ActiveStyle = GetActiveStyle();
	return ActiveStyle && ActiveStyle->bShowArrow && TooltipPanel && Placement != EPrismTooltipPlacement::Cursor;
}

void UPrismTooltipWidget::ReserveArrow(EPrismTooltipPlacement Placement)
{
	const bool bArrow = HasArrow(Placement);
	if (!bArrow && !PaddingWithoutArrow.IsSet())
	{
		return;
	}
	if (!PaddingWithoutArrow.IsSet())
	{
		PaddingWithoutArrow = GetPadding();
	}
	FMargin Room = PaddingWithoutArrow.GetValue();
	if (bArrow)
	{
		float& Side = Placement == EPrismTooltipPlacement::Top ? Room.Bottom : Placement == EPrismTooltipPlacement::Bottom ? Room.Top
			: Placement == EPrismTooltipPlacement::Left ? Room.Right : Room.Left;
		Side += GetActiveStyle()->ArrowLength;
	}
	SetPadding(Room);
}

void UPrismTooltipWidget::PointArrow(EPrismTooltipPlacement Placement, float Along)
{
	ArrowPlacement = Placement;
	ArrowAlong = Along;
	if (const TSharedPtr<SWidget> Slate = GetCachedWidget())
	{
		Slate->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

int32 UPrismTooltipWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 MaxLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const TSharedPtr<SPrismShape> Shape = TooltipPanel ? TooltipPanel->GetSlateShape() : nullptr;
	if (!Shape || !HasArrow(ArrowPlacement))
	{
		return MaxLayer;
	}
	// The panel was painted just before, so its geometry is this frame's. The arrow's place counts from the tooltip's edge.
	const FGeometry& PanelGeometry = Shape->GetPaintSpaceGeometry();
	const FVector2f TooltipOrigin(PanelGeometry.AbsoluteToLocal(AllottedGeometry.GetAbsolutePosition()));
	const bool bOnHorizontalEdge = ArrowPlacement == EPrismTooltipPlacement::Top || ArrowPlacement == EPrismTooltipPlacement::Bottom;
	const float Along = ArrowAlong + (bOnHorizontalEdge ? TooltipOrigin.X : TooltipOrigin.Y);
	const UPrismTooltipStyle& ActiveStyle = *GetActiveStyle();
	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint() * GetColorAndOpacity();
	PrismTooltipArrow::Paint(OutDrawElements, MaxLayer + 1, PanelGeometry, Shape->GetShape(), ArrowPlacement, Along, ActiveStyle.ArrowLength, ActiveStyle.ArrowWidth, Tint);
	return MaxLayer + 1;
}

void UPrismTooltipWidget::SetContent(const FPrismTooltipContent& InContent)
{
	Content = InContent;

	// A line without text takes no room, so a tooltip with only a title is one line high.
	const auto Fill = [](UPrismText* TextWidget, const FText& Text)
	{
		if (TextWidget)
		{
			TextWidget->SetText(Text);
			TextWidget->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		}
	};
	Fill(TitleText, Content.Title);
	Fill(BodyText, Content.Body);
	Fill(HintText, Content.Hint);

	if (IconImage)
	{
		const bool bHasIcon = Content.Icon.GetResourceObject() != nullptr;
		IconImage->SetBrush(Content.Icon);
		IconImage->SetVisibility(bHasIcon ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	OnContentChanged(Content);
}

UPrismTooltipArea::UPrismTooltipArea(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsVariable = false;
}

TSharedRef<SWidget> UPrismTooltipArea::RebuildWidget()
{
	if (!Presenter)
	{
		Presenter = NewObject<UPrismTooltipPresenter>(this, NAME_None, RF_Transient);
	}
	UWidget* Child = GetChildrenCount() > 0 ? GetContentSlot()->Content : nullptr;
	MyTrigger = SNew(SPrismTooltipTrigger)
		.OnHoverChanged(FOnPrismTooltipTriggerHoverChanged::CreateUObject(Presenter.Get(), &UPrismTooltipPresenter::SetHovered))
		.OnFocusChanged(FOnPrismTooltipTriggerFocusChanged::CreateUObject(Presenter.Get(), &UPrismTooltipPresenter::SetFocus))
		[
			Child ? Child->TakeWidget() : SNullWidget::NullWidget
		];
	Presenter->Attach(*this, MyTrigger.ToSharedRef());
	return MyTrigger.ToSharedRef();
}

void UPrismTooltipArea::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplySettings();
}

void UPrismTooltipArea::ApplySettings()
{
	if (Presenter)
	{
		FPrismTooltipSettings Settings;
		Settings.Content = Content;
		Settings.TooltipClass = TooltipClass;
		Settings.Style = Style;
		Settings.StyleName = StyleName;
		Settings.Placement = Placement;
		Settings.Alignment = Alignment;
		Settings.Offset = Offset;
		Settings.ShowDelay = ShowDelay;
		Settings.Duration = Duration;
		Settings.FadeInTime = FadeInTime;
		Settings.bShowOnFocus = bShowOnFocus;
		Settings.ZOrder = ZOrder;
		Presenter->SetSettings(Settings);
	}
}

void UPrismTooltipArea::ReleaseSlateResources(bool bReleaseChildren)
{
	if (Presenter)
	{
		Presenter->Release();
	}
	Super::ReleaseSlateResources(bReleaseChildren);
	MyTrigger.Reset();
}

void UPrismTooltipArea::OnSlotAdded(UPanelSlot* InSlot)
{
	if (MyTrigger.IsValid() && InSlot)
	{
		MyTrigger->SetContent(InSlot->Content ? InSlot->Content->TakeWidget() : SNullWidget::NullWidget);
	}
}

void UPrismTooltipArea::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MyTrigger.IsValid())
	{
		MyTrigger->SetContent(SNullWidget::NullWidget);
	}
}

void UPrismTooltipArea::SetTooltipContent(const FPrismTooltipContent& InContent)
{
	Content = InContent;
	ApplySettings();
}

void UPrismTooltipArea::ShowTooltip()
{
	if (Presenter)
	{
		Presenter->Show();
	}
}

void UPrismTooltipArea::HideTooltip()
{
	if (Presenter)
	{
		Presenter->Hide();
	}
}

bool UPrismTooltipArea::IsTooltipVisible() const
{
	return Presenter && Presenter->IsShown();
}

UPrismTooltipWidget* UPrismTooltipArea::GetTooltipWidget() const
{
	return Presenter ? Presenter->GetTooltip() : nullptr;
}

#if WITH_EDITOR
const FText UPrismTooltipArea::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
