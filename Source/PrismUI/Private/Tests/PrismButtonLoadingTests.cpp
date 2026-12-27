#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/Overlay.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Slate/SPrismLoadingFill.h"
#include "Tests/PrismTestCommon.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismLoadingFill.h"
#include "Widgets/PrismSpinner.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismButtonLoadingTestsPrivate
{
	UWorld* FindAnyWorld()
	{
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.World())
				{
					return Context.World();
				}
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismButtonLoadingTest, "PrismUI.Widgets.ButtonLoading", PrismTests::Flags)
bool FPrismButtonLoadingTest::RunTest(const FString& Parameters)
{
	UWorld* World = PrismButtonLoadingTestsPrivate::FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the button in"), World))
	{
		return false;
	}

	UPrismButton* Button = CreateWidget<UPrismButton>(World, UPrismButton::StaticClass());
	UButton* RootButton = Button ? Cast<UButton>(Button->WidgetTree->RootWidget) : nullptr;
	if (!TestNotNull(TEXT("The button and CommonUI's root button exist"), RootButton))
	{
		return false;
	}
	UPrismText* Label = Button->GetLabel();
	UPrismSpinner* Spinner = Button->GetSpinner();
	UPrismLoadingFill* Fill = Button->GetLoadingFill();
	if (!TestTrue(TEXT("The button builds its own spinner and fill"), Label && Spinner && Fill))
	{
		return false;
	}

	int32 Clicks = 0;
	Button->OnClicked().AddLambda([&Clicks]() { ++Clicks; });
	const TSharedRef<SWidget> Slate = Button->TakeWidget();
	const auto Click = [RootButton]() { RootButton->OnClicked.Broadcast(); };

	Click();
	TestEqual(TEXT("A click reaches the button"), Clicks, 1);
	TestFalse(TEXT("Not loading: the spinner is stopped"), Spinner->IsActive());

	// Replace (the default): nothing shows during the delay, but clicks are already ignored.
	Slate->SlatePrepass(1.f);
	const FVector2D RestSize = Slate->GetDesiredSize();
	Button->SetIsLoading(true);
	TestTrue(TEXT("Loading, within the delay: nothing shows yet"), Button->IsLoading() && !Button->IsLoadingShown() && !Spinner->IsActive());
	Click();
	TestEqual(TEXT("Clicks are ignored from the start"), Clicks, 1);
	TestFalse(TEXT("The Loading state waits for the delay"), EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Loading));

	Button->AdvanceLoadingTime(0.2f);
	TestTrue(TEXT("After the delay: the Loading state and the spinner show"), Button->IsLoadingShown()
		&& EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Loading) && Spinner->IsActive() && Spinner->IsShown());
	TestEqual(TEXT("Replace: the label turns transparent"), Label->GetRenderOpacity(), 0.f, 0.0001f);
	Slate->SlatePrepass(1.f);
	TestTrue(TEXT("Replace: the button keeps its size"), Slate->GetDesiredSize().Equals(RestSize, 0.01f));

	Button->SetIsLoading(false);
	Click();
	TestEqual(TEXT("Clicks work again as soon as the work ends"), Clicks, 2);
	TestTrue(TEXT("The loading look stays for the minimum time"), Button->IsLoadingShown() && Spinner->IsActive());
	Button->AdvanceLoadingTime(0.5f);
	TestTrue(TEXT("...then everything is back"), !Button->IsLoadingShown() && !Spinner->IsActive() && FMath::IsNearlyEqual(Label->GetRenderOpacity(), 1.f));

	// Beside: the label stays, dots after it; the spinner moves into the row.
	Button->SetBusyMode(EPrismButtonBusyMode::Beside);
	Button->SetIsLoading(true);
	Button->AdvanceLoadingTime(0.2f);
	TestTrue(TEXT("Beside: the label stays and the spinner turns"), FMath::IsNearlyEqual(Label->GetRenderOpacity(), 1.f) && Spinner->IsActive());
	TestTrue(TEXT("Beside: the spinner is dots"), Spinner->GetEffectiveLook().Kind == EPrismSpinnerKind::Dots);
	const UPanelWidget* Row = Label->GetParent();
	TestTrue(TEXT("Beside: the spinner sits after the label in its row, not over it"), Row->IsA<UHorizontalBox>() && Spinner->GetParent() == Row
		&& Row->GetChildIndex(Spinner) > Row->GetChildIndex(Label));
	Button->SetIsLoading(false);
	Button->AdvanceLoadingTime(0.5f);

	// Fill: no spinner, a fill that follows the progress.
	Button->SetBusyMode(EPrismButtonBusyMode::Fill);
	TestTrue(TEXT("Fill: back to Replace's place for the spinner, over the label's row"), Spinner->GetParent()->IsA<UOverlay>() && Spinner->GetParent() == Row->GetParent());
	TestFalse(TEXT("Fill: hidden while not loading"), Fill->IsVisible());
	Button->SetIsLoading(true);
	Button->AdvanceLoadingTime(0.2f);
	Button->SetLoadingProgress(0.4f);
	TestTrue(TEXT("Fill: shown, no spinner"), Fill->IsVisible() && !Spinner->IsActive());
	TestTrue(TEXT("Fill: the progress reaches Slate"), Fill->GetSlateFill().IsValid() && FMath::IsNearlyEqual(Fill->GetSlateFill()->GetProgress(), 0.4f));
	Button->SetIsLoading(false);
	Button->AdvanceLoadingTime(0.5f);
	TestFalse(TEXT("Fill: hidden again"), Fill->IsVisible());

	// Quick work never shows anything.
	Button->SetBusyMode(EPrismButtonBusyMode::Replace);
	Button->SetIsLoading(true);
	Button->AdvanceLoadingTime(0.1f);
	Button->SetIsLoading(false);
	Button->AdvanceLoadingTime(1.f);
	TestTrue(TEXT("Quick work: no loading look, no spinner"), !Button->IsLoadingShown() && !Spinner->IsActive());

	Button->ReleaseSlateResources(true);
	return true;
}

#endif
