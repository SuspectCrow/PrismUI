#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetTree.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "PrismShowcase.h"
#include "PrismShowcasePage.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismStepper.h"

namespace PrismShowcaseTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const TCHAR* const ShowcasePath = TEXT("/PrismUI/Showcase/WBP_PrismShowcase.WBP_PrismShowcase_C");

	/** A running game with one player and no window, and the showcase open in it. */
	struct FGame
	{
		FGame()
		{
			GameInstance.Reset(NewObject<UGameInstance>(GEngine));
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			UGameViewportClient* Viewport = NewObject<UGameViewportClient>(GEngine);
			GameInstance->GetWorldContext()->GameViewport = Viewport;
			Viewport->Init(*GameInstance->GetWorldContext(), GameInstance.Get(), /*bCreateNewAudioDevice*/ false);
			ULocalPlayer* Player = NewObject<ULocalPlayer>(GEngine);
			GameInstance->AddLocalPlayer(Player, FPlatformUserId::CreateFromInternalId(0));
			APlayerController* Controller = World->SpawnActor<APlayerController>();
			World->AddController(Controller);
			Controller->SetPlayer(Player);
			if (UClass* Class = LoadClass<UPrismShowcase>(nullptr, ShowcasePath))
			{
				Showcase.Reset(CreateWidget<UPrismShowcase>(Controller, Class));
			}
		}

		~FGame()
		{
			Showcase.Reset();
			GameInstance->Shutdown();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		template <typename WidgetType>
		WidgetType* Find(const TCHAR* Name) const { return Showcase->WidgetTree->FindWidget<WidgetType>(Name); }

		TStrongObjectPtr<UGameInstance> GameInstance;
		TStrongObjectPtr<UPrismShowcase> Showcase;
		UWorld* World = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcasePagesTest, "PrismUI.Showcase.Pages", PrismShowcaseTests::Flags)

bool FPrismShowcasePagesTest::RunTest(const FString& Parameters)
{
	PrismShowcaseTests::FGame Game;
	if (!TestNotNull(TEXT("The showcase loads"), Game.Showcase.Get()))
	{
		return false;
	}
	UPrismShowcase& Showcase = *Game.Showcase;
	const TSharedRef<SWidget> Slate = Showcase.TakeWidget();
	TestTrue(TEXT("It has pages"), !Showcase.Pages.IsEmpty());
	for (int32 Index = 0; Index < Showcase.Pages.Num(); ++Index)
	{
		const FString Name = Showcase.Pages[Index].Name.ToString();
		// Its words must not land in the translation list of a game that uses the plugin.
		TestTrue(Name + TEXT(": not for translation"), Showcase.Pages[Index].Name.IsCultureInvariant() || !Showcase.Pages[Index].Name.ShouldGatherForLocalization());
		Showcase.ShowPage(Index);
		const UUserWidget* Page = Showcase.GetPage();
		if (!TestNotNull(Name + TEXT(": opens"), Page) || !TestEqual(Name + TEXT(": is the page of its entry"), Page->GetClass(), Showcase.Pages[Index].Widget.Get()))
		{
			continue;
		}
		Page->WidgetTree->ForEachWidget([&](UWidget* Widget)
		{
			if (const UPrismButton* Button = Cast<UPrismButton>(Widget))
			{
				for (const FName Icon : { Button->GetLeadingIconName(), Button->GetTrailingIconName() })
				{
					TestTrue(FString::Printf(TEXT("%s: %s finds the icon %s"), *Name, *Widget->GetName(), *Icon.ToString()),
						Icon.IsNone() || UPrismThemeLibrary::GetActiveTheme(&Showcase)->Icons.Contains(Icon));
				}
			}
		});
		if (const UPrismShowcasePage* ShowcasePage = Cast<UPrismShowcasePage>(Page))
		{
			for (const FName Control : ShowcasePage->SelectedControls)
			{
				const UPrismButtonBase* Button = Page->WidgetTree->FindWidget<UPrismButtonBase>(Control);
				TestTrue(FString::Printf(TEXT("%s: %s looks selected"), *Name, *Control.ToString()), Button && Button->LooksSelected());
			}
			for (const FName Control : ShowcasePage->LoadingControls)
			{
				const UPrismButtonBase* Button = Page->WidgetTree->FindWidget<UPrismButtonBase>(Control);
				TestTrue(FString::Printf(TEXT("%s: %s is loading"), *Name, *Control.ToString()), Button && Button->IsLoading());
			}
		}
	}
	UUserWidget* Last = Showcase.GetPage();
	Showcase.ShowPage(0);
	Showcase.ShowPage(Showcase.Pages.Num() - 1);
	TestTrue(TEXT("A page opened again is the same one"), Showcase.GetPage() == Last);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseSettingsTest, "PrismUI.Showcase.Settings", PrismShowcaseTests::Flags)

bool FPrismShowcaseSettingsTest::RunTest(const FString& Parameters)
{
	PrismShowcaseTests::FGame Game;
	if (!TestNotNull(TEXT("The showcase loads"), Game.Showcase.Get()))
	{
		return false;
	}
	UPrismShowcase& Showcase = *Game.Showcase;
	const UPrismTheme* ThemeBefore = UPrismThemeLibrary::GetActiveTheme(&Showcase);
	const float ScaleBefore = UPrismThemeLibrary::GetTextScale();
	const bool bMotionBefore = UPrismThemeLibrary::IsMotionReduced();
	{
		const TSharedRef<SWidget> Slate = Showcase.TakeWidget();
		TestTrue(TEXT("The first theme is on"), UPrismThemeLibrary::GetActiveTheme(&Showcase) == Showcase.Themes[0].Get());
		for (int32 Index = 0; Index < Showcase.Themes.Num(); ++Index)
		{
			Game.Find<UPrismSelect>(TEXT("ThemeSelect"))->SetSelectedIndex(Index);
			TestTrue(FString::Printf(TEXT("Theme %d is on"), Index), Showcase.Themes[Index].Get() && UPrismThemeLibrary::GetActiveTheme(&Showcase) == Showcase.Themes[Index].Get());
		}
		const int32 Largest = Showcase.TextSizes.Num() - 1;
		UPrismStepper* TextSize = Game.Find<UPrismStepper>(TEXT("TextSizeStepper"));
		TestTrue(TEXT("The text size starts at the game's"), FMath::IsNearlyEqual(Showcase.TextSizes[TextSize->GetSelectedIndex()], ScaleBefore));
		TextSize->SetSelectedIndex(Largest);
		TestEqual(TEXT("The text size"), UPrismThemeLibrary::GetTextScale(), Showcase.TextSizes[Largest]);
		TestEqual(TEXT("It is written the same way in every language"), TextSize->GetDisplayText().ToString(), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Showcase.TextSizes[Largest] * 100.f)));
		Game.Find<UPrismSwitch>(TEXT("ReducedMotionSwitch"))->SetIsChecked(!bMotionBefore);
		TestEqual(TEXT("Reduced motion"), UPrismThemeLibrary::IsMotionReduced(), !bMotionBefore);
	}
	TestTrue(TEXT("Closed, it gives the theme back"), UPrismThemeLibrary::GetActiveTheme(&Showcase) == ThemeBefore);
	TestEqual(TEXT("Closed, it gives the text size back"), UPrismThemeLibrary::GetTextScale(), ScaleBefore);
	TestEqual(TEXT("Closed, it gives the motion back"), UPrismThemeLibrary::IsMotionReduced(), bMotionBefore);
	return true;
}

#endif
