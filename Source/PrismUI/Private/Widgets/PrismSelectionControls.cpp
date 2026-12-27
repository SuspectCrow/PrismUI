#include "Widgets/PrismSelectionControls.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Core/PrismTheme.h"
#include "Styles/PrismToggleStyle.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismText.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismSelectionControlsPrivate
{
	/** Space between the indicator and its label: a theme token, and the value used when the theme lacks it. */
	const FName LabelSpacingToken(TEXT("Spacing.2"));
	constexpr float FallbackLabelSpacing = 8.f;
}

UPrismIndicatorButton::UPrismIndicatorButton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bSelectable = true;
	Sounds.Click = TEXT("Sound.Toggle");
}

void UPrismIndicatorButton::BuildDefaultWidgetTree()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	UPrismIndicator* NewIndicator = WidgetTree->ConstructWidget<UPrismIndicator>(UPrismIndicator::StaticClass(), TEXT("Indicator"));
	UPrismText* NewLabel = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("Label"));

	NewIndicator->SetKind(IndicatorKind);

	if (UHorizontalBoxSlot* IndicatorSlot = Row->AddChildToHorizontalBox(NewIndicator))
	{
		IndicatorSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(NewLabel))
	{
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}

	WidgetTree->RootWidget = Row;
	Indicator = NewIndicator;
	Label = NewLabel;
}

bool UPrismIndicatorButton::UsesForegroundColor() const
{
	return !PrismNativeTree::IsNativeClass(*this);
}

const UPrismToggleStyle* UPrismIndicatorButton::GetActiveStyle() const
{
	return PrismStyle ? PrismStyle.Get() : NamedStyle.Get<UPrismToggleStyle>();
}

const FPrismButtonSounds& UPrismIndicatorButton::GetEffectiveSounds() const
{
	const UPrismToggleStyle* ActiveStyle = GetActiveStyle();
	return ActiveStyle && ActiveStyle->bSetSounds ? ActiveStyle->Sounds : Super::GetEffectiveSounds();
}

void UPrismIndicatorButton::SetPrismStyle(UPrismToggleStyle* InStyle)
{
	if (PrismStyle != InStyle)
	{
		PrismStyle = InStyle;
		RefreshStyle();
	}
}

void UPrismIndicatorButton::SetStyleName(FName InName)
{
	if (StyleName != InName)
	{
		StyleName = InName;
		RefreshStyle();
	}
}

void UPrismIndicatorButton::RefreshStyle()
{
	NamedStyle.Resolve(*this, PrismStyle ? NAME_None : StyleName, *UPrismToggleStyle::StaticClass());
	const UPrismToggleStyle* ActiveStyle = GetActiveStyle();
	// A Blueprint may have given its indicator a style: without one here, that stays.
	if (Indicator && (ActiveStyle || bGaveStyle))
	{
		bGaveStyle = ActiveStyle != nullptr;
		Indicator->SetToggleStyle(const_cast<UPrismToggleStyle*>(ActiveStyle));
	}
	if (!Label)
	{
		return;
	}
	Label->SetTypography(ActiveStyle ? ActiveStyle->LabelTypography : LabelTypography);
	ApplyLabelColor();
	Label->SetText(LabelText);
	Label->SetVisibility(LabelText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);

	// Only the row this class builds itself: a Blueprint's own layout keeps its own spacing.
	if (UHorizontalBoxSlot* LabelSlot = Cast<UHorizontalBoxSlot>(Label->Slot))
	{
		if (PrismNativeTree::IsNativeClass(*this))
		{
			const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
			const float Spacing = ActiveStyle ? ActiveStyle->LabelSpacing.Resolve(Theme)
				: Theme->GetNumber(PrismSelectionControlsPrivate::LabelSpacingToken, PrismSelectionControlsPrivate::FallbackLabelSpacing);
			LabelSlot->SetPadding(FMargin(Spacing, 0.f, 0.f, 0.f));
		}
	}
}

void UPrismIndicatorButton::ApplyStates(EPrismWidgetState States, bool bAnimate)
{
	if (Indicator)
	{
		Indicator->SetStateFlags(States, bAnimate);
	}

	const bool bDisabled = EnumHasAnyFlags(States, EPrismWidgetState::Disabled);
	if (Label && bLabelShownDisabled != bDisabled)
	{
		bLabelShownDisabled = bDisabled;
		ApplyLabelColor();
	}
}

void UPrismIndicatorButton::ApplyLabelColor()
{
	if (const UPrismToggleStyle* ActiveStyle = GetActiveStyle())
	{
		Label->SetTextColor(bLabelShownDisabled ? ActiveStyle->LabelDisabledColor : ActiveStyle->LabelColor);
		bGaveLabelColor = true;
	}
	else if (bLabelShownDisabled)
	{
		Label->SetTextColor(FPrismColor(FName(TEXT("Text.Disabled"))));
		bGaveLabelColor = true;
	}
	else if (bGaveLabelColor)
	{
		Label->SetColorMode(EPrismTextColorMode::Theme);
		bGaveLabelColor = false;
	}
}

void UPrismIndicatorButton::SetLabelText(const FText& InText)
{
	LabelText = InText;
	RefreshStyle();
}

UPrismCheckBox::UPrismCheckBox(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bToggleable = true;
	IndicatorKind = EPrismIndicatorKind::Check;
	LabelText = INVTEXT("Check Box");
}

void UPrismCheckBox::SetIsChecked(bool bInIsChecked)
{
	SetIsSelected(bInIsChecked, /*bGiveClickFeedback*/ false);
}

void UPrismCheckBox::NativeOnSelected(bool bBroadcast)
{
	Super::NativeOnSelected(bBroadcast);
	SyncChecked();
	if (bBroadcast)
	{
		OnCheckStateChanged.Broadcast(true);
	}
}

void UPrismCheckBox::NativeOnDeselected(bool bBroadcast)
{
	Super::NativeOnDeselected(bBroadcast);
	SyncChecked();
	if (bBroadcast)
	{
		OnCheckStateChanged.Broadcast(false);
	}
}

void UPrismCheckBox::SyncChecked()
{
	// Also for a change CommonUI makes quietly (Clear Selection): a binding shows the state, it is not an event.
	if (bChecked != GetSelected())
	{
		bChecked = GetSelected();
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::bChecked);
	}
}

UPrismSwitch::UPrismSwitch(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	IndicatorKind = EPrismIndicatorKind::Switch;
	LabelText = INVTEXT("Switch");
}

UPrismRadioButton::UPrismRadioButton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bToggleable = false;
	IndicatorKind = EPrismIndicatorKind::Radio;
	LabelText = INVTEXT("Option");
}

#undef LOCTEXT_NAMESPACE
