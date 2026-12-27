#include "Widgets/PrismStepper.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Core/PrismSounds.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/NavigationConfig.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "PrismUIModule.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismSelectParts.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismStepperParts.h"
#include "Widgets/PrismText.h"

namespace PrismStepperPrivate
{
	bool IsSideways(EUINavigation Direction)
	{
		return Direction == EUINavigation::Left || Direction == EUINavigation::Right;
	}
}

UPrismStepper::UPrismStepper(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A click on the value does nothing, so it is not heard. Steps are, by the look's Step Sound.
	Sounds.Click = NAME_None;
}

bool UPrismStepper::Initialize()
{
	const bool bInitializedNow = Super::Initialize();
	if (bInitializedNow && !HasAnyFlags(RF_ClassDefaultObject))
	{
		BindParts();
	}
	return bInitializedNow;
}

void UPrismStepper::NativeOnHovered()
{
	// Past the button base's hover sound: the field takes no clicks and does not light up, its arrows do both. Focus
	// arriving is still heard.
	UCommonButtonBase::NativeOnHovered();
}

void UPrismStepper::BuildDefaultWidgetTree()
{
	UPrismStateShape* NewBackground = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	UPrismStepperArrow* NewPrevious = WidgetTree->ConstructWidget<UPrismStepperArrow>(UPrismStepperArrow::StaticClass(), TEXT("PreviousButton"));
	UOverlay* Value = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Value"));
	UPrismText* NewValueText = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("ValueText"));
	UPrismStepperPips* NewPips = WidgetTree->ConstructWidget<UPrismStepperPips>(UPrismStepperPips::StaticClass(), TEXT("Pips"));
	UPrismStepperArrow* NewNext = WidgetTree->ConstructWidget<UPrismStepperArrow>(UPrismStepperArrow::StaticClass(), TEXT("NextButton"));

	NewValueText->SetColorMode(EPrismTextColorMode::Inherit);
	NewValueText->SetJustification(ETextJustify::Center);

	// The dots lie at the field's lower edge, so the value stays level with the arrows and with other fields' texts.
	if (UOverlaySlot* TextSlot = Value->AddChildToOverlay(NewValueText))
	{
		TextSlot->SetHorizontalAlignment(HAlign_Center);
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UOverlaySlot* PipsSlot = Value->AddChildToOverlay(NewPips))
	{
		PipsSlot->SetHorizontalAlignment(HAlign_Center);
		PipsSlot->SetVerticalAlignment(VAlign_Bottom);
	}

	if (UHorizontalBoxSlot* PreviousSlot = Row->AddChildToHorizontalBox(NewPrevious))
	{
		PreviousSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(Value))
	{
		ValueSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (UHorizontalBoxSlot* NextSlot = Row->AddChildToHorizontalBox(NewNext))
	{
		NextSlot->SetVerticalAlignment(VAlign_Center);
	}
	NewBackground->SetContentAlignment(HAlign_Fill, VAlign_Fill);
	NewBackground->SetContent(Row);

	WidgetTree->RootWidget = NewBackground;
	Background = NewBackground;
	PreviousButton = NewPrevious;
	NextButton = NewNext;
	ValueText = NewValueText;
	Pips = NewPips;
}

void UPrismStepper::BindParts()
{
	// Focus stays on the stepper: the arrows are only for the pointer, left and right work without them.
	const auto Bind = [this](UPrismButtonBase* Button, bool bForward)
	{
		if (Button)
		{
			Button->SetIsFocusable(false);
			Button->OnClicked().RemoveAll(this);
			Button->OnClicked().AddWeakLambda(this, [this, bForward] { StepByInput(bForward); });
		}
	};
	Bind(PreviousButton, false);
	Bind(NextButton, true);
	if (UPrismStepperArrow* Arrow = Cast<UPrismStepperArrow>(NextButton))
	{
		Arrow->SetPointsRight(true);
	}
}

bool UPrismStepper::UsesForegroundColor() const
{
	// The value takes the field's content colour, never the foreground.
	return !PrismNativeTree::IsNativeClass(*this);
}

//~ Appearance

const FPrismStepperLook& UPrismStepper::GetEffectiveLook() const
{
	return PrismStyle ? PrismStyle->Look : Look;
}

void UPrismStepper::SetPrismStyle(UPrismStepperStyle* InStyle)
{
	if (PrismStyle != InStyle)
	{
		PrismStyle = InStyle;
		RefreshStyle();
	}
}

void UPrismStepper::SetLook(const FPrismStepperLook& InLook)
{
	Look = InLook;
	RefreshStyle();
}

void UPrismStepper::SynchronizeProperties()
{
	// In the designer every edit comes through here, so the default options are rebuilt to show the edit.
	if (IsDesignTime())
	{
		Items.Reset();
		SelectedItem = nullptr;
		bDefaultsApplied = false;
	}
	if (!bDefaultsApplied)
	{
		bDefaultsApplied = true;
		const int32 FirstDefault = Items.Num();
		for (const FText& OptionLabel : DefaultOptions)
		{
			AddOption(OptionLabel);
		}
		// An option selected before the stepper was on screen wins over the default one.
		if (!SelectedItem && DefaultOptions.IsValidIndex(DefaultSelectedIndex))
		{
			SetSelectedIndex(FirstDefault + DefaultSelectedIndex);
		}
	}
	Super::SynchronizeProperties();
}

void UPrismStepper::RefreshStyle()
{
	const FPrismStepperLook& Effective = GetEffectiveLook();
	if (Background)
	{
		Background->SetLook(Effective.Field);
		Background->SetContentPadding(Effective.Padding, Effective.PaddingTokens);
		FPrismSizeConstraints Constraints = Background->GetSizeConstraints();
		Constraints.bOverrideMinHeight = true;
		Constraints.MinHeight = Effective.MinHeight.Resolve(FPrismThemeRegistry::ResolveTheme(this));
		Background->SetSizeConstraints(Constraints);
	}
	for (UPrismButtonBase* Button : { PreviousButton.Get(), NextButton.Get() })
	{
		if (UPrismStepperArrow* Arrow = Cast<UPrismStepperArrow>(Button))
		{
			Arrow->HandleThemeChanged();
		}
	}
	if (ValueText)
	{
		ValueText->SetTypography(Effective.Typography);
		// The widgets are told of a new theme or text size in no order, and the width below is measured in this font.
		ValueText->HandleThemeChanged();
		// Only in the row this class builds itself: a Blueprint's own layout keeps its own spacing.
		UHorizontalBoxSlot* ValueSlot = ValueText->GetParent() ? Cast<UHorizontalBoxSlot>(ValueText->GetParent()->Slot) : nullptr;
		if (ValueSlot && PrismNativeTree::IsNativeClass(*this))
		{
			ValueSlot->SetPadding(FMargin(Effective.ValueSpacing, 0.f));
		}
	}
	if (Pips)
	{
		Pips->ApplyLook(Effective);
	}
	RefreshValue();
	RefreshArrows();
}

void UPrismStepper::ApplyStates(EPrismWidgetState States, bool bAnimate)
{
	if (Background)
	{
		Background->SetStateFlags(States, bAnimate);
	}
	if (Pips)
	{
		Pips->SetRenderOpacity(EnumHasAnyFlags(States, EPrismWidgetState::Disabled) ? GetEffectiveLook().DisabledPipOpacity.Resolve(FPrismThemeRegistry::ResolveTheme(this)) : 1.f);
	}
	RefreshArrows();
}

//~ Options

UPrismSelectOption* UPrismStepper::AddOption(FText Label, FName Value)
{
	UPrismSelectOption* Option = NewObject<UPrismSelectOption>(this);
	Option->Label = Label;
	Option->Value = Value;
	AddItem(Option);
	return Option;
}

void UPrismStepper::AddItem(UObject* Item)
{
	if (Item && !Items.Contains(Item))
	{
		Items.Add(Item);
		RefreshValue();
		RefreshArrows();
	}
}

void UPrismStepper::SetItems(const TArray<UObject*>& InItems)
{
	Items.Reset(InItems.Num());
	for (UObject* Item : InItems)
	{
		if (Item)
		{
			Items.AddUnique(Item);
		}
	}
	const bool bLostSelection = SelectedItem && !Items.Contains(SelectedItem);
	if (bLostSelection)
	{
		SelectedItem = nullptr;
	}
	FinishSelectionChange(bLostSelection);
}

void UPrismStepper::RemoveItem(UObject* Item)
{
	if (Item && Items.Contains(Item))
	{
		TArray<UObject*> Left(Items);
		Left.Remove(Item);
		SetItems(Left);
	}
}

void UPrismStepper::ClearItems()
{
	SetItems(TArray<UObject*>());
}

UObject* UPrismStepper::GetItemAt(int32 Index) const
{
	return Items.IsValidIndex(Index) ? Items[Index].Get() : nullptr;
}

UPrismSelectOption* UPrismStepper::FindOption(FName Value) const
{
	for (UObject* Item : Items)
	{
		UPrismSelectOption* Option = Cast<UPrismSelectOption>(Item);
		if (Option && Option->Value == Value)
		{
			return Option;
		}
	}
	return nullptr;
}

FText UPrismStepper::GetItemText_Implementation(UObject* Item) const
{
	if (const UPrismSelectOption* Option = Cast<UPrismSelectOption>(Item))
	{
		return Option->Label;
	}
	return Item ? FText::FromString(Item->GetName()) : FText::GetEmpty();
}

//~ Selection

int32 UPrismStepper::GetSelectedIndex() const
{
	return SelectedItem ? Items.IndexOfByKey(SelectedItem) : INDEX_NONE;
}

void UPrismStepper::SetSelectedItem(UObject* Item)
{
	if (Item && !Items.Contains(Item))
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Stepper] SetSelectedItem Stepper=%s Item=%s Result=NotAnItem"), *GetName(), *Item->GetName());
		return;
	}
	if (SelectedItem != Item)
	{
		SelectedItem = Item;
		FinishSelectionChange(true);
	}
}

void UPrismStepper::SetSelectedIndex(int32 Index)
{
	SetSelectedItem(GetItemAt(Index));
}

bool UPrismStepper::SelectNext()
{
	return Step(true);
}

bool UPrismStepper::SelectPrevious()
{
	return Step(false);
}

void UPrismStepper::SetPlaceholder(FText InPlaceholder)
{
	Placeholder = InPlaceholder;
	RefreshValueWidth();
	RefreshValue();
}

void UPrismStepper::SetWrapAround(bool bInWrapAround)
{
	bWrapAround = bInWrapAround;
	RefreshArrows();
}

int32 UPrismStepper::FindStepTarget(bool bForward) const
{
	const int32 Current = GetSelectedIndex();
	const int32 Last = Items.Num() - 1;
	if (Current == INDEX_NONE)
	{
		// Nothing selected lies outside the options: the first step enters them from its own side.
		return bForward && Last >= 0 ? 0 : Last;
	}
	const int32 Target = Current + (bForward ? 1 : -1);
	if (Items.IsValidIndex(Target))
	{
		return Target;
	}
	return bWrapAround && Last > 0 ? (bForward ? 0 : Last) : INDEX_NONE;
}

bool UPrismStepper::Step(bool bForward)
{
	const int32 Target = FindStepTarget(bForward);
	if (Target == INDEX_NONE)
	{
		return false;
	}
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	SetSelectedIndex(Target);
	if (PrismSounds::GetPlayCount() == PlayedBefore)
	{
		PrismSounds::Play(*this, GetEffectiveLook().StepSound);
	}
	return true;
}

void UPrismStepper::StepByInput(bool bForward)
{
	if (IsInteractionEnabled() && !(IsLoading() && bBlockClicksWhileLoading))
	{
		Step(bForward);
	}
}

void UPrismStepper::FinishSelectionChange(bool bSelectionChanged)
{
	// Shown first, so a listener that reads the stepper sees it as it now is.
	RefreshValue();
	RefreshArrows();

	// The same option can have a new index, when the options around it changed.
	const int32 Current = GetSelectedIndex();
	if (SelectedIndex != Current)
	{
		SelectedIndex = Current;
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::SelectedIndex);
	}
	if (bSelectionChanged)
	{
		OnSelectionChanged.Broadcast(GetSelectedIndex(), SelectedItem);
	}
}

//~ What it shows

FText UPrismStepper::GetDisplayText() const
{
	return SelectedItem ? GetItemText(SelectedItem) : Placeholder;
}

void UPrismStepper::RefreshValue()
{
	if (ValueText)
	{
		// Also when only the selection changed: the scale the text is laid out at can be another one by now.
		RefreshValueWidth();
		ValueText->SetText(GetDisplayText());
		if (SelectedItem)
		{
			ValueText->SetColorMode(EPrismTextColorMode::Inherit);
		}
		else
		{
			ValueText->SetTextColor(GetEffectiveLook().PlaceholderColor);
		}
	}
	if (Pips)
	{
		Pips->SetPosition(Items.Num(), GetSelectedIndex());
	}
}

void UPrismStepper::RefreshValueWidth()
{
	if (!ValueText || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		return;
	}
	if (!ValueMinWidth.IsSet())
	{
		ValueMinWidth = ValueText->GetMinDesiredWidth();
	}

	// Letters have whole pixels, so their width depends on the scale they are laid out at.
	const FGeometry& Geometry = ValueText->GetTickSpaceGeometry();
	const float Scale = Geometry.GetLocalSize().IsZero() ? UWidgetLayoutLibrary::GetViewportScale(this) : Geometry.Scale;
	if (Scale <= 0.f)
	{
		return;
	}
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FSlateFontInfo& Font = ValueText->GetFont();
	const ETextTransformPolicy Transform = ValueText->GetTextTransformPolicy();
	// Slate makes room for these around the measured letters.
	const float Around = static_cast<float>(FMath::Abs(ValueText->GetShadowOffset().X)) + 2.f * Font.OutlineSettings.OutlineSize;
	float Width = ValueMinWidth.GetValue();
	const auto Include = [&](const FText& Text)
	{
		const FText Shown = Transform == ETextTransformPolicy::ToUpper ? Text.ToUpper() : Transform == ETextTransformPolicy::ToLower ? Text.ToLower() : Text;
		Width = FMath::Max(Width, FMath::CeilToFloat(static_cast<float>(FontMeasure->Measure(Shown, Font, Scale).X) / Scale + Around));
	};
	Include(Placeholder);
	for (UObject* Item : Items)
	{
		Include(GetItemText(Item));
	}
	ValueText->SetMinDesiredWidth(Width);
}

void UPrismStepper::RefreshArrows()
{
	// Interaction, not Is Enabled: a click on a faded arrow must not fall through to what is behind it.
	const bool bUsable = IsInteractionEnabled();
	if (PreviousButton)
	{
		PreviousButton->SetIsInteractionEnabled(bUsable && FindStepTarget(false) != INDEX_NONE);
	}
	if (NextButton)
	{
		NextButton->SetIsInteractionEnabled(bUsable && FindStepTarget(true) != INDEX_NONE);
	}
}

//~ Input

FReply UPrismStepper::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const EUINavigation Direction = FSlateApplication::Get().GetNavigationDirectionFromKey(InKeyEvent);
	if (PrismStepperPrivate::IsSideways(Direction))
	{
		// One step per press. A repeat is also a key still down from the widget focus came from.
		if (!InKeyEvent.IsRepeat())
		{
			StepByInput(Direction == EUINavigation::Right);
		}
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply UPrismStepper::NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent)
{
	// What arrives here made no navigation. A stick pushed anew makes one at once, so a pushed stick here is one that has
	// not come back: since its last step, or since before focus came to this stepper.
	const TSharedPtr<FSlateUser> User = FSlateApplication::Get().GetUser(InAnalogEvent.GetUserIndex());
	const TSharedPtr<FNavigationConfig> UserConfig = User ? User->GetUserNavigationConfig() : nullptr;
	const TSharedRef<FNavigationConfig> Config = UserConfig ? UserConfig.ToSharedRef() : FSlateApplication::Get().GetNavigationConfig();
	if (InAnalogEvent.GetKey() == Config->AnalogHorizontalKey)
	{
		bStickHeld = FMath::Abs(InAnalogEvent.GetAnalogValue()) > Config->AnalogNavigationHorizontalThreshold;
	}
	return Super::NativeOnAnalogValueChanged(InGeometry, InAnalogEvent);
}

FNavigationReply UPrismStepper::NativeOnNavigation(const FGeometry& InGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	// Keys were handled on their way down, so sideways navigation here is the stick.
	if (PrismStepperPrivate::IsSideways(InNavigationEvent.GetNavigationType()))
	{
		return FNavigationReply::Custom(FNavigationDelegate::CreateUObject(this, &UPrismStepper::HandleStickNavigation));
	}
	return Super::NativeOnNavigation(InGeometry, InNavigationEvent, InDefaultReply);
}

TSharedPtr<SWidget> UPrismStepper::HandleStickNavigation(EUINavigation Direction)
{
	if (!bStickHeld)
	{
		bStickHeld = true;
		StepByInput(Direction == EUINavigation::Right);
	}
	// No widget to go to: focus stays here.
	return nullptr;
}

void UPrismStepper::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	bStickHeld = false;
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
}
