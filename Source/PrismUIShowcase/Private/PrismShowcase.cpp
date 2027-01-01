#include "PrismShowcase.h"

#include "Blueprint/WidgetTree.h"
#include "Components/ScrollBox.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Input/CommonUIInputTypes.h"
#include "InputAction.h"
#include "PrismUIShowcaseModule.h"
#include "Types/NavigationMetaData.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismSelectParts.h"
#include "Widgets/PrismStepper.h"
#include "Widgets/PrismTabBar.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismSelectionControls.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcase)

namespace PrismShowcasePrivate
{
	TSharedPtr<SWidget> FindFocusable(const TSharedRef<SWidget>& Widget)
	{
		if (!Widget->IsEnabled() || !Widget->GetVisibility().IsVisible())
		{
			return nullptr;
		}
		if (Widget->SupportsKeyboardFocus())
		{
			return Widget;
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			if (const TSharedPtr<SWidget> Found = FindFocusable(Children->GetChildAt(Index)))
			{
				return Found;
			}
		}
		return nullptr;
	}
}

UPrismShowcase::UPrismShowcase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsBackHandler = true;
	bIsBackActionDisplayedInActionBar = true;
	// After a dialog the focus goes back to the button that opened it, not to the page list.
	bAutoRestoreFocus = true;
	// The showcase is for the people who make a game: its texts must not end up in the game's translation list.
	// "Back" and not "Close": CommonUI's action bar keeps this name while a screen on the page of lists takes the key.
	OverrideBackActionDisplayName = INVTEXT("Back");
}

void UPrismShowcase::NativeConstruct()
{
	Super::NativeConstruct();
	ThemeBefore = UPrismThemeLibrary::GetActiveTheme(this);
	TextScaleBefore = UPrismThemeLibrary::GetTextScale();
	bReducedMotionBefore = UPrismThemeLibrary::IsMotionReduced();
	FillSettings();
	FillPageTabs();
	SetUpNavigation();

	const auto Bind = [this](UInputAction* Action, void (UPrismShowcase::*Handler)())
	{
		if (Action)
		{
			RegisterUIActionBinding(FBindUIActionArgs(Action, /*bShouldDisplayInActionBar*/ true, FSimpleDelegate::CreateUObject(this, Handler)));
		}
	};
	Bind(PreviousPageAction, &ThisClass::HandlePreviousPage);
	Bind(NextPageAction, &ThisClass::HandleNextPage);
}

void UPrismShowcase::NativeDestruct()
{
	// The pages go first: their icons are in the showcase's own themes only.
	PageScroll->ClearChildren();
	OpenedPages.Reset();
	UPrismThemeLibrary::SetActiveTheme(this, ThemeBefore);
	UPrismThemeLibrary::SetTextScale(TextScaleBefore);
	UPrismThemeLibrary::SetReducedMotion(bReducedMotionBefore);
	ThemeSelect->OnSelectionChanged.RemoveAll(this);
	TextSizeStepper->OnSelectionChanged.RemoveAll(this);
	ReducedMotionSwitch->OnIsSelectedChanged().RemoveAll(this);
	PageTabs->OnSelectionChanged.RemoveAll(this);
	Super::NativeDestruct();
}

void UPrismShowcase::FillSettings()
{
	ThemeSelect->ClearItems();
	for (const TSoftObjectPtr<UPrismTheme>& Each : Themes)
	{
		if (UPrismTheme* Theme = Each.LoadSynchronous())
		{
			ThemeSelect->AddOption(Theme->DisplayName, Theme->GetFName())->Payload = Theme;
		}
		else
		{
			UE_LOG(LogPrismUIShowcase, Warning, TEXT("[Showcase] Theme=%s Result=NotFound"), *Each.ToString());
		}
	}
	ThemeSelect->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandleThemeSelected);
	ThemeSelect->SetSelectedIndex(0);

	TextSizeStepper->ClearItems();
	for (const float Size : TextSizes)
	{
		// Not FText::AsPercent: the showcase is in English whatever the game's language, and some write %100.
		TextSizeStepper->AddOption(FText::AsCultureInvariant(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Size * 100.f))));
	}
	TextSizeStepper->SetSelectedIndex(TextSizes.IndexOfByPredicate([this](float Size) { return FMath::IsNearlyEqual(Size, TextScaleBefore, UE_KINDA_SMALL_NUMBER); }));
	TextSizeStepper->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandleTextSizeSelected);

	ReducedMotionSwitch->SetIsSelected(bReducedMotionBefore, /*bGiveClickFeedback*/ false);
	ReducedMotionSwitch->OnIsSelectedChanged().AddUObject(this, &ThisClass::HandleReducedMotionChanged);
}

void UPrismShowcase::FillPageTabs()
{
	PageTabs->ClearOptions();
	OpenedPages.SetNum(Pages.Num());
	PageTabs->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandlePageSelected);
	for (const FPrismShowcasePageEntry& Page : Pages)
	{
		// Entries of a menu, not tabs on a line: the chosen one is tinted instead of underlined.
		if (UPrismButton* Tab = Cast<UPrismButton>(PageTabs->AddTab(Page.Name, nullptr)))
		{
			Tab->SetVariant(EPrismButtonVariant::Ghost);
		}
	}
	ShowPage(FMath::Max(PageTabs->GetSelectedIndex(), 0));
}

void UPrismShowcase::ShowPage(int32 Index)
{
	if (!Pages.IsValidIndex(Index))
	{
		return;
	}
	if (PageTabs->GetSelectedIndex() != Index)
	{
		// The selection calls back.
		PageTabs->SetSelectedIndex(Index);
		return;
	}
	if (!OpenedPages[Index])
	{
		if (UClass* PageClass = Pages[Index].Widget.LoadSynchronous())
		{
			OpenedPages[Index] = CreateWidget<UUserWidget>(this, PageClass);
		}
	}
	UUserWidget* Page = OpenedPages[Index];
	if (Page && Page == GetPage())
	{
		return;
	}
	PageTitle->SetText(Pages[Index].Name);
	PageScroll->ClearChildren();
	if (!Page)
	{
		UE_LOG(LogPrismUIShowcase, Warning, TEXT("[Showcase] Page=%s Result=NotFound"), *Pages[Index].Widget.ToString());
		return;
	}
	PageScroll->AddChild(Page);
	PageScroll->ScrollToStart();
}

UUserWidget* UPrismShowcase::GetPage() const
{
	return Cast<UUserWidget>(PageScroll->GetChildAt(0));
}

void UPrismShowcase::HandlePageSelected(int32 Index, UCommonButtonBase* Tab)
{
	ShowPage(Index);
}

void UPrismShowcase::HandleThemeSelected(UObject* Item, bool bIsSelected)
{
	const UPrismSelectOption* Option = Cast<UPrismSelectOption>(Item);
	if (bIsSelected && Option)
	{
		UPrismThemeLibrary::SetActiveTheme(this, Cast<UPrismTheme>(Option->Payload));
	}
}

void UPrismShowcase::HandleTextSizeSelected(int32 Index, UObject* Item)
{
	if (TextSizes.IsValidIndex(Index))
	{
		UPrismThemeLibrary::SetTextScale(TextSizes[Index]);
	}
}

void UPrismShowcase::HandleReducedMotionChanged(bool bReduced)
{
	UPrismThemeLibrary::SetReducedMotion(bReduced);
}

void UPrismShowcase::SetUpNavigation()
{
	// The arrow keys look for the next control in a straight line, and these three parts do not stand in one: without this a
	// keyboard or a gamepad could not get from the page list to the settings, or to a page whose first control is lower.
	FCustomWidgetNavigationDelegate LeavePart;
	LeavePart.BindDynamic(this, &ThisClass::GetNextPart);
	PageTabs->SetNavigationRuleCustomBoundary(EUINavigation::Up, LeavePart);
	if (const TSharedPtr<SWidget> Tabs = PageTabs->GetCachedWidget())
	{
		// Past UMG, whose rule can only name a UMG widget. The rule for Up above made the metadata.
		if (const TSharedPtr<FNavigationMetaData> Rules = Tabs->GetMetaData<FNavigationMetaData>())
		{
			Rules->SetNavigationCustom(EUINavigation::Right, EUINavigationRule::Custom, FNavigationDelegate::CreateWeakLambda(this, [this](EUINavigation) { return FindFirstControl(); }));
		}
	}
	PageScroll->SetNavigationRuleCustomBoundary(EUINavigation::Left, LeavePart);
	PageScroll->SetNavigationRuleCustomBoundary(EUINavigation::Up, LeavePart);
	for (UWidget* Setting : TArray<UWidget*>({ ThemeSelect, TextSizeStepper, ReducedMotionSwitch }))
	{
		Setting->SetNavigationRuleCustom(EUINavigation::Down, LeavePart);
	}
}

UWidget* UPrismShowcase::GetNextPart(EUINavigation Direction)
{
	switch (Direction)
	{
	case EUINavigation::Up:
		return ThemeSelect->GetHeader();
	default:
		return PageTabs->GetSelectedOption();
	}
}

TSharedPtr<SWidget> UPrismShowcase::FindFirstControl() const
{
	const UUserWidget* Page = GetPage();
	const TSharedPtr<SWidget> Slate = Page ? Page->GetCachedWidget() : nullptr;
	return Slate ? PrismShowcasePrivate::FindFocusable(Slate.ToSharedRef()) : nullptr;
}

void UPrismShowcase::HandlePreviousPage()
{
	// The focus goes along: it may be on the page that is about to leave.
	PageTabs->SelectPreviousTab(/*bWrap*/ true);
	PageTabs->GetSelectedOption()->SetFocus();
}

void UPrismShowcase::HandleNextPage()
{
	PageTabs->SelectNextTab(/*bWrap*/ true);
	PageTabs->GetSelectedOption()->SetFocus();
}

TOptional<FUIInputConfig> UPrismShowcase::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

UWidget* UPrismShowcase::NativeGetDesiredFocusTarget() const
{
	UWidget* Chosen = Super::NativeGetDesiredFocusTarget();
	return Chosen ? Chosen : PageTabs->GetSelectedOption();
}
