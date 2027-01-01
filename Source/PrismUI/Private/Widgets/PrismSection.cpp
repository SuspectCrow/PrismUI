#include "Widgets/PrismSection.h"

#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/NamedSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "PrismUIModule.h"
#include "Styles/PrismDefaultStyles.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismReveal.h"
#include "Widgets/PrismSectionParts.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismSectionPrivate
{
	/** A designer stand-in text fades, so nobody takes it for what the player reads. */
	constexpr float DesignerPlaceholderOpacity = 0.6f;

	void SetTopPadding(UWidget* Widget, float Top)
	{
		if (UVerticalBoxSlot* Slot = Widget ? Cast<UVerticalBoxSlot>(Widget->Slot) : nullptr)
		{
			FMargin Padding = Slot->GetPadding();
			Padding.Top = Top;
			Slot->SetPadding(Padding);
		}
	}

	/** The gap above the content. In a reveal it is part of what closes, so a closed section ends below its header. */
	void SetContentGap(UNamedSlot* Content, UPrismReveal* Reveal, float Gap)
	{
		if (Content && Reveal && Content->GetParent() == Reveal)
		{
			FMargin Padding = Reveal->GetContentPadding();
			Padding.Top = Gap;
			FPrismSideTokens Tokens = Reveal->GetContentPaddingTokens();
			Tokens.Top = NAME_None;
			Reveal->SetContentPadding(Padding, Tokens);
		}
		else
		{
			SetTopPadding(Content, Gap);
		}
	}

	bool IsShown(const UWidget* Widget)
	{
		return Widget && Widget->GetVisibility() != ESlateVisibility::Collapsed;
	}
}

const FName UPrismSection::ContentSlotName(TEXT("Content"));

bool UPrismSection::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	const bool bInitializedNow = Super::Initialize();
	if (bInitializedNow && Toggle && !HasAnyFlags(RF_ClassDefaultObject))
	{
		Toggle->OnClicked().RemoveAll(this);
		Toggle->OnClicked().AddWeakLambda(this, [this] { ChangeExpanded(!bExpanded, /*bAnimate*/ true); });
	}
	return bInitializedNow;
}

void UPrismSection::BuildDefaultWidgetTree()
{
	// Background, then a column of the header and the content's slot in a reveal. The header is the texts and the arrow,
	// over the ground that takes the clicks. The look gives them their spacing.
	UPrismStateShape* NewBackground = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	NewBackground->SetContentAlignment(HAlign_Fill, VAlign_Fill);
	WidgetTree->RootWidget = NewBackground;
	Background = NewBackground;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	NewBackground->SetContent(Column);

	UOverlay* Header = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Header"));
	Column->AddChildToVerticalBox(Header);

	Toggle = WidgetTree->ConstructWidget<UPrismSectionToggle>(UPrismSectionToggle::StaticClass(), TEXT("Toggle"));
	UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HeaderRow"));
	HeaderRow->SetVisibility(ESlateVisibility::HitTestInvisible);
	for (UWidget* Layer : TArray<UWidget*>({ Toggle, HeaderRow }))
	{
		UOverlaySlot* LayerSlot = Header->AddChildToOverlay(Layer);
		LayerSlot->SetHorizontalAlignment(HAlign_Fill);
		LayerSlot->SetVerticalAlignment(VAlign_Fill);
	}

	UVerticalBox* Titles = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Titles"));
	UHorizontalBoxSlot* TitlesSlot = HeaderRow->AddChildToHorizontalBox(Titles);
	TitlesSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitlesSlot->SetVerticalAlignment(VAlign_Center);

	Arrow = WidgetTree->ConstructWidget<UPrismIndicator>(UPrismIndicator::StaticClass(), TEXT("Arrow"));
	Arrow->SetKind(EPrismIndicatorKind::Chevron);
	HeaderRow->AddChildToHorizontalBox(Arrow)->SetVerticalAlignment(VAlign_Center);

	TitleText = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("TitleText"));
	Titles->AddChildToVerticalBox(TitleText);

	DescriptionText = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("DescriptionText"));
	DescriptionText->SetAutoWrapText(true);
	Titles->AddChildToVerticalBox(DescriptionText);

	ContentReveal = WidgetTree->ConstructWidget<UPrismReveal>(UPrismReveal::StaticClass(), TEXT("ContentReveal"));
	Column->AddChildToVerticalBox(ContentReveal);

	Content = WidgetTree->ConstructWidget<UNamedSlot>(UNamedSlot::StaticClass(), ContentSlotName);
	ContentReveal->SetContent(Content);
}

void UPrismSection::GetSlotNames(TArray<FName>& SlotNames) const
{
	Super::GetSlotNames(SlotNames);
	// Without a Blueprint the slot exists only once the widget builds its tree, which a designer's template never does;
	// the designer asks this to offer the slot, so it is named here from the start.
	if (PrismNativeTree::IsNativeClass(*this))
	{
		SlotNames.AddUnique(ContentSlotName);
	}
}

TSharedRef<SWidget> UPrismSection::RebuildWidget()
{
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	ThemeBinding.Bind(this);
	ApplyLook();
	return Result;
}

void UPrismSection::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyLook();
}

void UPrismSection::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

void UPrismSection::HandleThemeChanged()
{
	ApplyLook();
}

void UPrismSection::SetTitle(const FText& InTitle)
{
	Title = InTitle;
	ApplyTexts();
}

void UPrismSection::SetDescription(const FText& InDescription)
{
	Description = InDescription;
	ApplyTexts();
}

void UPrismSection::SetStyle(UPrismSectionStyle* InStyle)
{
	Style = InStyle;
	ApplyLook();
}

void UPrismSection::SetStyleName(FName InName)
{
	if (StyleName != InName)
	{
		StyleName = InName;
		ApplyLook();
	}
}

void UPrismSection::SetLook(const FPrismSectionLook& InLook)
{
	Look = InLook;
	ApplyLook();
}

const FPrismSectionLook& UPrismSection::GetEffectiveLook() const
{
	if (Style)
	{
		return Style->Look;
	}
	const UPrismSectionStyle* Named = NamedStyle.Get<UPrismSectionStyle>();
	return Named ? Named->Look : Look;
}

void UPrismSection::SetSectionActive(bool bInActive, bool bAnimate)
{
	if (bSectionActive == bInActive)
	{
		return;
	}
	bSectionActive = bInActive;
	ApplyActiveState(bAnimate);
	BP_OnActiveChanged(bSectionActive);
}

void UPrismSection::SetCollapsible(bool bInCollapsible)
{
	if (bCollapsible != bInCollapsible)
	{
		bCollapsible = bInCollapsible;
		ApplyExpanded(/*bAnimate*/ false);
	}
}

void UPrismSection::SetExpanded(bool bInExpanded)
{
	ChangeExpanded(bInExpanded, /*bAnimate*/ true);
}

void UPrismSection::ChangeExpanded(bool bInExpanded, bool bAnimate)
{
	if (bExpanded == bInExpanded)
	{
		return;
	}
	bExpanded = bInExpanded;
	ApplyExpanded(bAnimate);
	UE_LOG(LogPrismUI, Verbose, TEXT("[Section] ExpandedChanged Section=%s Expanded=%d"), *GetName(), bExpanded ? 1 : 0);
	BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::bExpanded);
	OnExpandedChanged.Broadcast(bExpanded);
}

bool UPrismSection::OpenNow()
{
	const bool bWasMoving = ContentReveal && ContentReveal->IsOpeningOrClosing();
	if (IsContentShown() && !bWasMoving)
	{
		return false;
	}
	if (IsContentShown())
	{
		ApplyExpanded(/*bAnimate*/ false);
	}
	else
	{
		ChangeExpanded(true, /*bAnimate*/ false);
	}
	return true;
}

void UPrismSection::ApplyExpanded(bool bAnimate)
{
	const bool bShown = IsContentShown();
	if (Toggle)
	{
		Toggle->SetVisibility(bCollapsible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (!bShown && Toggle && Content)
	{
		// Focus inside content that goes would be lost, and with it the gamepad's place on the screen.
		const TSharedPtr<SWidget> ContentSlate = Content->GetCachedWidget();
		if (ContentSlate.IsValid() && ContentSlate->HasFocusedDescendants())
		{
			Toggle->SetFocus();
		}
	}
	if (Arrow)
	{
		Arrow->SetVisibility(bCollapsible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		Arrow->SetStateFlags(bShown ? EPrismWidgetState::Selected : EPrismWidgetState::None, bAnimate);
	}
	if (ContentReveal)
	{
		ContentReveal->SetOpen(bShown, bAnimate);
	}
	else if (Content && bContentHidden == bShown)
	{
		bContentHidden = !bShown;
		Content->SetVisibility(bShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UPrismSection::ApplyLook()
{
	NamedStyle.Resolve(*this, Style, StyleName, PrismDefaultStyles::Get(*UPrismSectionStyle::StaticClass()), FPrismNamedStyle::IsUntouched(Look, GetDefault<UPrismSection>()->Look));
	const FPrismSectionLook& Effective = GetEffectiveLook();
	if (Background)
	{
		Background->SetLook(Effective.Background);
		Background->SetContentPadding(Effective.Padding, Effective.PaddingTokens);
	}
	if (TitleText)
	{
		TitleText->SetTypography(Effective.TitleTypography);
	}
	if (DescriptionText)
	{
		DescriptionText->SetTypography(Effective.DescriptionTypography);
		DescriptionText->SetColorMode(EPrismTextColorMode::Custom);
		DescriptionText->SetTextColor(Effective.DescriptionColor);
	}
	if (UPrismSectionToggle* OwnToggle = Cast<UPrismSectionToggle>(Toggle))
	{
		OwnToggle->SetLook(Effective.Header);
		FPrismButtonSounds ToggleSounds;
		ToggleSounds.Click = Effective.ToggleSound;
		OwnToggle->SetSounds(ToggleSounds);
		if (UOverlaySlot* ToggleSlot = Cast<UOverlaySlot>(OwnToggle->Slot))
		{
			const FMargin Outset = Effective.HeaderOutsetTokens.Resolve(FPrismThemeRegistry::ResolveTheme(this), Effective.HeaderOutset);
			ToggleSlot->SetPadding(FMargin(-Outset.Left, -Outset.Top, -Outset.Right, -Outset.Bottom));
		}
	}
	if (UHorizontalBoxSlot* ArrowSlot = Arrow ? Cast<UHorizontalBoxSlot>(Arrow->Slot) : nullptr)
	{
		ArrowSlot->SetPadding(FMargin(Effective.ArrowSpacing, 0.f, 0.f, 0.f));
	}
	if (ContentReveal)
	{
		ContentReveal->SetTransition(Effective.ExpandTransition);
	}
	ApplyTexts();
	ApplyActiveState(/*bAnimate*/ false);
	ApplyExpanded(/*bAnimate*/ false);
}

void UPrismSection::ApplyTexts()
{
	using namespace PrismSectionPrivate;
	if (TitleText)
	{
		// In the designer an untitled section still shows where its title goes.
		const bool bPlaceholder = Title.IsEmpty() && IsDesignTime();
		TitleText->SetText(bPlaceholder ? INVTEXT("[Title]") : Title);
		TitleText->SetRenderOpacity(bPlaceholder ? DesignerPlaceholderOpacity : 1.f);
		TitleText->SetVisibility(Title.IsEmpty() && !bPlaceholder ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (DescriptionText)
	{
		DescriptionText->SetText(Description);
		DescriptionText->SetVisibility(Description.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}

	// Spacing only between parts that show, so a section with no title has no gap above its content.
	const FPrismSectionLook& Effective = GetEffectiveLook();
	SetTopPadding(DescriptionText, IsShown(TitleText) ? Effective.DescriptionSpacing : 0.f);
	SetContentGap(Content, ContentReveal, IsShown(TitleText) || IsShown(DescriptionText) ? Effective.ContentSpacing : 0.f);
}

void UPrismSection::ApplyActiveState(bool bAnimate)
{
	bool bShowActive = bSectionActive;
#if WITH_EDITORONLY_DATA
	bShowActive |= bPreviewActive && IsDesignTime();
#endif
	if (Background)
	{
		Background->SetStateFlags(bShowActive ? EPrismWidgetState::Selected : EPrismWidgetState::None, bAnimate);
	}
}

#if WITH_EDITOR
const FText UPrismSection::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
