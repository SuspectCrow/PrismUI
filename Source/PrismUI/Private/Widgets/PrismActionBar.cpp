#include "Widgets/PrismActionBar.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Input/UIActionBinding.h"
#include "InputAction.h"
#include "Widgets/PrismKeyHint.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismActionBarPrivate
{
	/** Space between an entry's key chip and its name, and between entries. */
	constexpr float KeyLabelSpacing = 6.f;
	constexpr float EntrySpacing = 16.f;
}

UPrismActionButton::UPrismActionButton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A quiet entry: the bar is a hint, not a row of primary buttons.
	Variant = EPrismButtonVariant::Ghost;
	ControlSize = EPrismControlSize::Small;
	LabelText = FText::GetEmpty();
}

void UPrismActionButton::BuildDefaultWidgetTree()
{
	UPrismStateShape* NewBackground = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	UPrismKeyHint* NewKeyHint = WidgetTree->ConstructWidget<UPrismKeyHint>(UPrismKeyHint::StaticClass(), TEXT("KeyHint"));
	UPrismText* NewLabel = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("Label"));

	// The name follows the content colour of the button's look, state by state, as a Prism Button's label does.
	NewLabel->SetColorMode(EPrismTextColorMode::Inherit);

	UHorizontalBoxSlot* KeySlot = Row->AddChildToHorizontalBox(NewKeyHint);
	KeySlot->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(NewLabel);
	LabelSlot->SetVerticalAlignment(VAlign_Center);
	LabelSlot->SetPadding(FMargin(PrismActionBarPrivate::KeyLabelSpacing, 0.f, 0.f, 0.f));

	NewBackground->SetContentAlignment(HAlign_Center, VAlign_Center);
	NewBackground->SetContent(Row);

	WidgetTree->RootWidget = NewBackground;
	Background = NewBackground;
	Label = NewLabel;
	KeyHint = NewKeyHint;
}

void UPrismActionButton::SetRepresentedAction(FUIActionBindingHandle InBindingHandle)
{
	StopWatchingHold();
	BindingHandle = InBindingHandle;

	const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(BindingHandle);
	SetLabelText(Binding ? Binding->ActionDisplayName : FText::GetEmpty());
	if (KeyHint)
	{
		KeyHint->SetHoldProgress(0.f);
		KeyHint->SetInputAction(Binding ? const_cast<UInputAction*>(Binding->InputAction.Get()) : nullptr);
	}
	if (Binding)
	{
		// CommonUI reports a hold's progress, and its rollback after an early release, on the binding.
		HoldProgressedHandle = Binding->OnHoldActionProgressed.AddUObject(this, &UPrismActionButton::HandleHoldProgressed);
	}
}

void UPrismActionButton::HandleHoldProgressed(float Progress)
{
	if (KeyHint)
	{
		KeyHint->SetHoldProgress(Progress);
	}
}

void UPrismActionButton::StopWatchingHold()
{
	if (const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(BindingHandle))
	{
		Binding->OnHoldActionProgressed.Remove(HoldProgressedHandle);
	}
	HoldProgressedHandle.Reset();
}

void UPrismActionButton::NativeOnClicked()
{
	Super::NativeOnClicked();
	// A click is the action itself, as pressing its key would be.
	if (const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(BindingHandle))
	{
		Binding->OnExecuteAction.ExecuteIfBound();
	}
}

void UPrismActionButton::ReleaseSlateResources(bool bReleaseChildren)
{
	StopWatchingHold();
	Super::ReleaseSlateResources(bReleaseChildren);
}

UPrismActionBar::UPrismActionBar(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The engine keeps the entry class private and has no setter; this sets the default shown in the Details panel,
	// which a Blueprint can still change. Without an entry class the bar shows nothing.
	if (FClassProperty* EntryClass = FindFProperty<FClassProperty>(UCommonBoundActionBar::StaticClass(), TEXT("ActionButtonClass")))
	{
		EntryClass->SetObjectPropertyValue_InContainer(this, UPrismActionButton::StaticClass());
	}
	SetEntrySpacing(FVector2D(PrismActionBarPrivate::EntrySpacing, 0.f));
}

#if WITH_EDITOR
const FText UPrismActionBar::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
