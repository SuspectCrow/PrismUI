#include "Widgets/PrismRadioGroup.h"

#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "Engine/Blueprint.h"
#include "Groups/CommonButtonGroupBase.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismSelectionControls.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismRadioGroupPrivate
{
	/** True for a widget in the tree a Widget Blueprint or its class keeps: it is saved, and never shown. */
	bool IsBlueprintTemplate(const UWidget& Widget)
	{
		const UWidgetTree* Tree = Widget.GetTypedOuter<UWidgetTree>();
		return Tree && (Tree->GetOuter()->IsA<UBlueprint>() || Tree->GetOuter()->IsA<UClass>());
	}
}

UPrismRadioGroup::UPrismRadioGroup()
{
	// Options are listed one under the other unless the designer says otherwise.
	SetOrientation(Orient_Vertical);
}

void UPrismRadioGroup::SyncGroup()
{
	// A group listens to its options' events. On a template that would be saved with the options, as a reference to a
	// group that is not saved; the widgets made from the template build their group when they are shown.
	if (HasAnyFlags(RF_ClassDefaultObject) || PrismRadioGroupPrivate::IsBlueprintTemplate(*this))
	{
		return;
	}
	if (!ButtonGroup)
	{
		ButtonGroup = NewObject<UCommonButtonGroupBase>(this, NAME_None, RF_Transient);
		ButtonGroup->NativeOnSelectedButtonBaseChanged.AddUObject(this, &UPrismRadioGroup::HandleGroupSelectionChanged);
		ButtonGroup->NativeOnSelectionCleared.AddUObject(this, &UPrismRadioGroup::HandleGroupSelectionCleared);
		ButtonGroup->NativeOnButtonBaseClicked.AddUObject(this, &UPrismRadioGroup::HandleGroupButtonClicked);
	}
	ButtonGroup->SetSelectionRequired(bSelectionRequired);

	// Is the group already the children's buttons, in the children's order? Then there is nothing to do, and
	// leaving it alone keeps the selection and the delegates as they are.
	TArray<UCommonButtonBase*, TInlineAllocator<16>> Wanted;
	for (UWidget* Child : GetAllChildren())
	{
		if (UCommonButtonBase* Button = Cast<UCommonButtonBase>(Child))
		{
			Wanted.Add(Button);
		}
	}

	bool bSame = ButtonGroup->GetButtonCount() == Wanted.Num();
	for (int32 Index = 0; bSame && Index < Wanted.Num(); ++Index)
	{
		bSame = ButtonGroup->GetButtonBaseAtIndex(Index) == Wanted[Index];
	}
	if (bSame)
	{
		return;
	}

	{
		TGuardValue<bool> Refilling(bRefillingGroup, true);
		UCommonButtonBase* Selected = ButtonGroup->GetSelectedButtonBase();
		ButtonGroup->RemoveAll();
		for (UCommonButtonBase* Button : Wanted)
		{
			// An option has to be able to show "selected"; a plain button dropped in becomes one.
			Button->SetIsSelectable(true);
			ButtonGroup->AddWidget(Button);
		}
		if (Selected && Wanted.Contains(Selected) && !Selected->GetSelected())
		{
			ButtonGroup->SelectButtonAtIndex(ButtonGroup->FindButtonIndex(Selected), /*bAllowSound*/ false);
		}
	}
	// The selection may have gone with its option, or have a new index.
	SyncSelectedIndex();
}

void UPrismRadioGroup::SyncSelectedIndex()
{
	const int32 Current = GetSelectedIndex();
	if (!bRefillingGroup && SelectedIndex != Current)
	{
		SelectedIndex = Current;
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::SelectedIndex);
	}
}

TSharedRef<SWidget> UPrismRadioGroup::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	SyncGroup();
	return Widget;
}

void UPrismRadioGroup::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	SyncGroup();

	if (!bDefaultApplied && ButtonGroup && ButtonGroup->GetButtonCount() > 0)
	{
		bDefaultApplied = true;
		if (DefaultSelectedIndex >= 0 && DefaultSelectedIndex < ButtonGroup->GetButtonCount())
		{
			ButtonGroup->SelectButtonAtIndex(DefaultSelectedIndex, /*bAllowSound*/ false);
		}
	}
}

void UPrismRadioGroup::OnSlotAdded(UPanelSlot* InSlot)
{
	Super::OnSlotAdded(InSlot);
	SyncGroup();
}

void UPrismRadioGroup::OnSlotRemoved(UPanelSlot* InSlot)
{
	Super::OnSlotRemoved(InSlot);
	SyncGroup();
}

void UPrismRadioGroup::HandleGroupSelectionChanged(UCommonButtonBase* Button, int32 Index)
{
	SyncSelectedIndex();
	OnSelectionChanged.Broadcast(Index, Button);
}

void UPrismRadioGroup::HandleGroupSelectionCleared()
{
	SyncSelectedIndex();
	OnSelectionChanged.Broadcast(INDEX_NONE, nullptr);
}

UCommonButtonBase* UPrismRadioGroup::AddOption(FText Label)
{
	return AddOptionOfClass(EntryClass ? EntryClass : GetDefaultEntryClass(), Label);
}

UCommonButtonBase* UPrismRadioGroup::AddOptionOfClass(TSubclassOf<UCommonButtonBase> OptionClass, const FText& Label)
{
	UCommonButtonBase* Option = CreateWidget<UCommonButtonBase>(this, OptionClass);
	if (!Option)
	{
		return nullptr;
	}
	InitializeOption(Option, Label);
	AddChildToStackBox(Option);
	return Option;
}

TSubclassOf<UCommonButtonBase> UPrismRadioGroup::GetDefaultEntryClass() const
{
	return UPrismRadioButton::StaticClass();
}

void UPrismRadioGroup::InitializeOption(UCommonButtonBase* Option, const FText& Label)
{
	if (UPrismIndicatorButton* IndicatorButton = Cast<UPrismIndicatorButton>(Option))
	{
		IndicatorButton->SetLabelText(Label);
	}
	else if (UPrismButton* Button = Cast<UPrismButton>(Option))
	{
		Button->SetLabelText(Label);
	}
}

void UPrismRadioGroup::RemoveOptionAt(int32 Index)
{
	if (UCommonButtonBase* Option = GetOptionAt(Index))
	{
		RemoveChild(Option);
	}
}

void UPrismRadioGroup::ClearOptions()
{
	for (int32 Index = GetChildrenCount() - 1; Index >= 0; --Index)
	{
		if (Cast<UCommonButtonBase>(GetChildAt(Index)))
		{
			RemoveChildAt(Index);
		}
	}
}

int32 UPrismRadioGroup::GetOptionCount() const
{
	return ButtonGroup ? ButtonGroup->GetButtonCount() : 0;
}

UCommonButtonBase* UPrismRadioGroup::GetOptionAt(int32 Index) const
{
	return ButtonGroup && Index >= 0 && Index < ButtonGroup->GetButtonCount() ? ButtonGroup->GetButtonBaseAtIndex(Index) : nullptr;
}

int32 UPrismRadioGroup::GetSelectedIndex() const
{
	return ButtonGroup ? ButtonGroup->GetSelectedButtonIndex() : INDEX_NONE;
}

UCommonButtonBase* UPrismRadioGroup::GetSelectedOption() const
{
	return ButtonGroup ? ButtonGroup->GetSelectedButtonBase() : nullptr;
}

void UPrismRadioGroup::SetSelectedIndex(int32 Index)
{
	if (!ButtonGroup)
	{
		return;
	}
	if (Index < 0)
	{
		ClearSelection();
	}
	else if (Index < ButtonGroup->GetButtonCount())
	{
		ButtonGroup->SelectButtonAtIndex(Index, /*bAllowSound*/ false);
	}
}

void UPrismRadioGroup::ClearSelection()
{
	if (ButtonGroup && !bSelectionRequired)
	{
		ButtonGroup->DeselectAll();
	}
}

void UPrismRadioGroup::SetSelectionRequired(bool bInSelectionRequired)
{
	bSelectionRequired = bInSelectionRequired;
	if (ButtonGroup)
	{
		ButtonGroup->SetSelectionRequired(bSelectionRequired);
	}
}

#if WITH_EDITOR
const FText UPrismRadioGroup::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
