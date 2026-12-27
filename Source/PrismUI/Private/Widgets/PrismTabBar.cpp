#include "Widgets/PrismTabBar.h"

#include "Algo/Compare.h"
#include "Components/StackBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Core/PrismSounds.h"
#include "Groups/CommonButtonGroupBase.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismScrollBox.h"
#include "Widgets/PrismSection.h"

UPrismTabBar::UPrismTabBar()
{
	SetOrientation(Orient_Horizontal);
	// A tab bar always shows one page, starting with the first.
	bSelectionRequired = true;
	DefaultSelectedIndex = 0;
}

TSubclassOf<UCommonButtonBase> UPrismTabBar::GetDefaultEntryClass() const
{
	return UPrismButton::StaticClass();
}

void UPrismTabBar::InitializeOption(UCommonButtonBase* Option, const FText& Label)
{
	Super::InitializeOption(Option, Label);

	// Only the tabs this bar makes itself: a project's own Entry Class keeps the look it was given.
	if (!EntryClass)
	{
		if (UPrismButton* Button = Cast<UPrismButton>(Option))
		{
			Button->SetVariant(EPrismButtonVariant::Tab);
			Button->SetContentAlignment(TabContentAlignment);
		}
	}
}

UCommonButtonBase* UPrismTabBar::AddTab(FText Label, UWidget* Content)
{
	UCommonButtonBase* Tab = AddOption(Label);
	if (Tab && Content)
	{
		if (UWidgetSwitcher* Switcher = LinkedSwitcher.Get())
		{
			Switcher->AddChild(Content);
		}
	}
	SyncSwitcher();
	return Tab;
}

void UPrismTabBar::SetLinkedSwitcher(UWidgetSwitcher* InSwitcher)
{
	LinkedSwitcher = InSwitcher;
	SyncSwitcher();
}

void UPrismTabBar::SyncSwitcher()
{
	UWidgetSwitcher* Switcher = LinkedSwitcher.Get();
	const int32 Index = GetSelectedIndex();
	// A tab without a page (more tabs than pages) leaves the switcher where it is.
	if (Switcher && Index >= 0 && Index < Switcher->GetNumWidgets() && Switcher->GetActiveWidgetIndex() != Index)
	{
		Switcher->SetActiveWidgetIndex(Index);
	}
}

void UPrismTabBar::HandleGroupSelectionChanged(UCommonButtonBase* Button, int32 Index)
{
	SyncSwitcher();
	RefreshSectionTabs();
	if (UPrismScrollBox* ScrollBox = LinkedScrollBox.Get(); ScrollBox && !bFollowingScrollBox && TabSections.IsValidIndex(Index))
	{
		if (UPrismSection* Section = TabSections[Index].Get())
		{
			ScrollBox->ScrollToSection(Section);
		}
	}
	Super::HandleGroupSelectionChanged(Button, Index);
}

void UPrismTabBar::HandleGroupButtonClicked(UCommonButtonBase* Button, int32 Index)
{
	Super::HandleGroupButtonClicked(Button, Index);
	// The tab of the section being read is selected already, so clicking it changes no selection. When the player has
	// closed that section, the click opens it as any other tab's does.
	UPrismScrollBox* ScrollBox = LinkedScrollBox.Get();
	UPrismSection* Section = ScrollBox && TabSections.IsValidIndex(Index) ? TabSections[Index].Get() : nullptr;
	for (const UPrismSection* Each = Section; Each; Each = ScrollBox->GetParentSection(Each))
	{
		if (!Each->IsContentShown())
		{
			ScrollBox->ScrollToSection(Section);
			return;
		}
	}
}

void UPrismTabBar::SetLinkedScrollBox(UPrismScrollBox* InScrollBox)
{
	if (UPrismScrollBox* Old = LinkedScrollBox.Get())
	{
		Old->OnSectionsChangedNative().Remove(SectionsChangedHandle);
		Old->OnActiveSectionChangedNative().Remove(ActiveSectionChangedHandle);
	}
	SectionsChangedHandle.Reset();
	ActiveSectionChangedHandle.Reset();
	LinkedScrollBox = InScrollBox;
	bTabsFromSections = false;
	SectionTabTitles.Reset();
	SectionTabLevels.Reset();
	TabSections.Reset();
	if (!InScrollBox)
	{
		return;
	}

	// Tabs placed by hand stay; a bar with none takes its tabs from the sections.
	bTabsFromSections = GetOptionCount() == 0;
	SectionsChangedHandle = InScrollBox->OnSectionsChangedNative().AddUObject(this, &UPrismTabBar::HandleLinkedSectionsChanged);
	ActiveSectionChangedHandle = InScrollBox->OnActiveSectionChangedNative().AddUObject(this, &UPrismTabBar::HandleLinkedActiveSectionChanged);
	HandleLinkedSectionsChanged();
}

void UPrismTabBar::HandleLinkedSectionsChanged()
{
	UPrismScrollBox* ScrollBox = LinkedScrollBox.Get();
	if (!ScrollBox)
	{
		return;
	}
	TGuardValue<bool> Following(bFollowingScrollBox, true);
	TabSections.Reset();
	if (!bTabsFromSections)
	{
		// Tabs placed by hand stand for the top-level sections, by index.
		for (UPrismSection* Section : ScrollBox->GetSections())
		{
			TabSections.Add(Section);
		}
	}
	else
	{
		// Top-level sections and sub-sections with Show As Sub-Tab, in tree order: a sub-tab follows its parent's tab.
		TArray<FText> Titles;
		TArray<int32> Levels;
		for (UPrismSection* Section : ScrollBox->GetSections(/*bIncludeSubSections*/ true))
		{
			UPrismSection* Parent = ScrollBox->GetParentSection(Section);
			if (Parent && !Section->GetShowAsSubTab())
			{
				continue;
			}
			int32 Level = 0;
			for (; Parent; Parent = ScrollBox->GetParentSection(Parent))
			{
				Level += (!ScrollBox->GetParentSection(Parent) || Parent->GetShowAsSubTab()) ? 1 : 0;
			}
			TabSections.Add(Section);
			Titles.Add(Section->GetTitle());
			Levels.Add(Level);
		}
		const bool bSame = Titles.Num() == SectionTabTitles.Num() && Titles.Num() == GetOptionCount() && Levels == SectionTabLevels
			&& Algo::Compare(Titles, SectionTabTitles, [](const FText& A, const FText& B) { return A.EqualTo(B); });
		if (!bSame)
		{
			ClearOptions();
			for (int32 Index = 0; Index < Titles.Num(); ++Index)
			{
				UCommonButtonBase* Tab = AddSectionTab(Titles[Index], Levels[Index]);
				UStackBoxSlot* TabSlot = Tab ? Cast<UStackBoxSlot>(Tab->Slot) : nullptr;
				if (TabSlot && Levels[Index] > 0 && GetOrientation() == Orient_Vertical)
				{
					TabSlot->SetPadding(FMargin(Levels[Index] * SubTabIndent, 0.f, 0.f, 0.f));
				}
			}
			SectionTabTitles = MoveTemp(Titles);
			SectionTabLevels = MoveTemp(Levels);
		}
	}
	const int32 Active = FindTabForSection(ScrollBox->GetActiveSection());
	if (Active >= 0 && Active < GetOptionCount())
	{
		SetSelectedIndex(Active);
	}
	RefreshSectionTabs();
}

UCommonButtonBase* UPrismTabBar::AddSectionTab(const FText& Label, int32 Level)
{
	const FPrismSubTabLevel* SubTab = Level > 0 && !SubTabLevels.IsEmpty() ? &SubTabLevels[FMath::Min(Level, SubTabLevels.Num()) - 1] : nullptr;
	if (!SubTab)
	{
		return AddTab(Label);
	}
	UCommonButtonBase* Tab = SubTab->EntryClass ? AddOptionOfClass(SubTab->EntryClass, Label) : AddTab(Label);
	if (UPrismButton* Button = Cast<UPrismButton>(Tab); Button && SubTab->Style)
	{
		Button->SetPrismStyle(SubTab->Style);
	}
	return Tab;
}

void UPrismTabBar::RefreshSectionTabs()
{
	// While the tabs are being remade the two do not match yet: the end of that calls this again.
	if (!bTabsFromSections || SectionTabLevels.Num() != GetOptionCount())
	{
		return;
	}
	// The selected tab and the tabs around it: from it back to the nearest tab of each lower level.
	const int32 Selected = GetSelectedIndex();
	TArray<bool, TInlineAllocator<32>> OnPath;
	OnPath.Init(false, SectionTabLevels.Num());
	for (int32 Index = Selected, Level = TNumericLimits<int32>::Max(); Index >= 0; --Index)
	{
		if (SectionTabLevels[Index] < Level)
		{
			Level = SectionTabLevels[Index];
			OnPath[Index] = true;
		}
	}
	// Tabs come in tree order, so the last tab seen of a level is the one the next deeper ones belong to.
	TArray<bool, TInlineAllocator<8>> ParentOnPath;
	for (int32 Index = 0; Index < SectionTabLevels.Num(); ++Index)
	{
		const int32 Level = SectionTabLevels[Index];
		ParentOnPath.SetNum(Level + 1);
		ParentOnPath[Level] = OnPath[Index];
		UCommonButtonBase* Tab = GetOptionAt(Index);
		if (Level > 0 && bOnlyActiveSubTabs)
		{
			const ESlateVisibility Wanted = ParentOnPath[Level - 1] ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
			if (Tab->GetVisibility() != Wanted)
			{
				Tab->SetVisibility(Wanted);
			}
		}
		if (UPrismButtonBase* PrismTab = Cast<UPrismButtonBase>(Tab))
		{
			PrismTab->SetLooksSelected(bParentTabsLookSelected && OnPath[Index] && Index != Selected);
		}
	}
}

void UPrismTabBar::HandleLinkedActiveSectionChanged(UPrismSection* Section, int32 SectionIndex)
{
	const int32 Tab = FindTabForSection(Section);
	if (Tab >= 0 && Tab < GetOptionCount() && Tab != GetSelectedIndex())
	{
		TGuardValue<bool> Following(bFollowingScrollBox, true);
		SetSelectedIndex(Tab);
	}
}

int32 UPrismTabBar::FindTabForSection(const UPrismSection* Section) const
{
	const UPrismScrollBox* ScrollBox = LinkedScrollBox.Get();
	for (; Section && ScrollBox; Section = ScrollBox->GetParentSection(Section))
	{
		const int32 Tab = TabSections.IndexOfByPredicate([Section](const TWeakObjectPtr<UPrismSection>& Each) { return Each.Get() == Section; });
		if (Tab != INDEX_NONE)
		{
			return Tab;
		}
	}
	return INDEX_NONE;
}

void UPrismTabBar::SelectNextTab(bool bWrap)
{
	StepTab(/*bForward*/ true, bWrap);
}

void UPrismTabBar::SelectPreviousTab(bool bWrap)
{
	StepTab(/*bForward*/ false, bWrap);
}

void UPrismTabBar::StepTab(bool bForward, bool bWrap)
{
	if (!ButtonGroup)
	{
		return;
	}
	const int32 Before = GetSelectedIndex();
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	if (bForward)
	{
		ButtonGroup->SelectNextButton(bWrap);
	}
	else
	{
		ButtonGroup->SelectPreviousButton(bWrap);
	}
	// These run from a key of the game's (the shoulder buttons), so the player hears the tab as if it were clicked.
	UPrismButtonBase* Tab = Cast<UPrismButtonBase>(ButtonGroup->GetSelectedButtonBase());
	if (Tab && GetSelectedIndex() != Before && PrismSounds::GetPlayCount() == PlayedBefore)
	{
		Tab->PlayClickSound();
	}
}
