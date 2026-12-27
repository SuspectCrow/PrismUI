// The console command Prism.Theme and the overlay of Prism.Debug.

#include "Core/PrismTheme.h"
#include "Core/PrismThemeSubsystem.h"
#include "Core/PrismUISettings.h"
#include "Debug/PrismDebugOverlay.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/StringOutputDevice.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismButton.h"
#include "Widgets/SOverlay.h"

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

namespace PrismDebugTestsPrivate
{
	/** A game instance with a world of its own, which goes away with it. */
	struct FTestGame
	{
		TStrongObjectPtr<UGameInstance> Instance;

		FTestGame()
			: Instance(NewObject<UGameInstance>(GEngine))
		{
			Instance->InitializeStandalone();
		}

		~FTestGame()
		{
			UWorld* World = Instance->GetWorld();
			Instance->Shutdown();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDebugThemeCommandTest, "PrismUI.Debug.ThemeCommand", PrismTests::Flags)
bool FPrismDebugThemeCommandTest::RunTest(const FString& Parameters)
{
	using namespace PrismDebugTestsPrivate;
	IConsoleObject* Object = IConsoleManager::Get().FindConsoleObject(TEXT("Prism.Theme"));
	IConsoleCommand* Command = Object ? Object->AsCommand() : nullptr;
	if (!TestNotNull(TEXT("The command"), Command))
	{
		return false;
	}
	FTestGame Game;
	const UPrismThemeSubsystem* Themes = Game.Instance->GetSubsystem<UPrismThemeSubsystem>();
	const UPrismTheme* Default = Themes->GetActiveTheme();
	const auto Run = [&](const TArray<FString>& Args)
	{
		FStringOutputDevice Output;
		Command->Execute(Args, Game.Instance->GetWorld(), Output);
		return FString(Output);
	};

	const FString List = Run({});
	TestTrue(TEXT("Without a name it lists the themes"), List.Contains(TEXT("UI_PrismThemeDark")) && List.Contains(TEXT("UI_PrismThemeLightColorBlind")));
	TestTrue(TEXT("...and changes nothing"), Themes->GetActiveTheme() == Default);
	// Enough of the name that a project's own theme, such as UI_MenuLight, does not end so too.
	Run({ TEXT("prismthemelight") });
	TestEqual(TEXT("The end of a name is enough"), Themes->GetActiveTheme()->GetName(), TEXT("UI_PrismThemeLight"));
	Run({ TEXT("UI_PrismThemeDark") });
	TestEqual(TEXT("A whole name"), Themes->GetActiveTheme()->GetName(), TEXT("UI_PrismThemeDark"));
	const FString Several = Run({ TEXT("ColorBlind") });
	TestTrue(TEXT("Two themes with that end: it names them"), Several.Contains(TEXT("more than one")) && Several.Contains(TEXT("UI_PrismThemeDarkColorBlind")) && Several.Contains(TEXT("UI_PrismThemeLightColorBlind")));
	TestTrue(TEXT("No such theme: it says so"), Run({ TEXT("Purple") }).Contains(TEXT("no theme")));
	TestEqual(TEXT("...and the theme stays"), Themes->GetActiveTheme()->GetName(), TEXT("UI_PrismThemeDark"));
	Run({ TEXT("Default") });
	TestTrue(TEXT("Default is the project's theme"), Themes->GetActiveTheme() == Default);

	FStringOutputDevice Output;
	Command->Execute({ TEXT("Light") }, nullptr, Output);
	TestTrue(TEXT("Without a game it says that it needs one"), Output.Contains(TEXT("start Play")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDebugOverlayTest, "PrismUI.Debug.Overlay", PrismTests::Flags)
bool FPrismDebugOverlayTest::RunTest(const FString& Parameters)
{
	using namespace PrismDebugTestsPrivate;
	IConsoleVariable* Switch = IConsoleManager::Get().FindConsoleVariable(TEXT("Prism.Debug"));
	if (!TestNotNull(TEXT("The switch"), Switch) || !TestFalse(TEXT("It is off by itself"), Switch->GetBool()))
	{
		return false;
	}
	FTestGame Game;
	TStrongObjectPtr<UGameViewportClient> Viewport(NewObject<UGameViewportClient>(GEngine));
	const TSharedRef<SOverlay> Layers = SNew(SOverlay);
	Viewport->Init(*Game.Instance->GetWorldContext(), Game.Instance.Get(), false);
	Viewport->SetViewportOverlayWidget(nullptr, Layers);
	Game.Instance->GetWorldContext()->GameViewport = Viewport.Get();

	const FIntPoint Design = GetDefault<UPrismUISettings>()->DesignResolution;
	const FString Same = PrismDebugOverlay::Describe(*Viewport, Design, { 1.5f, 4 });
	TestTrue(TEXT("At the design size the layout is the design's"), Same.Contains(TEXT("(the same)")) && Same.Contains(TEXT("DPI scale   1.00\n")));
	TestTrue(TEXT("The meshes"), Same.Contains(TEXT("1.5 built a frame, 4 at most")));
	TestTrue(TEXT("The theme"), Same.Contains(Game.Instance->GetSubsystem<UPrismThemeSubsystem>()->GetActiveTheme()->GetName()));
	TestTrue(TEXT("At 720 lines too: the curve's rounding is no difference"), PrismDebugOverlay::Describe(*Viewport, FIntPoint(1280, 720), {}).Contains(TEXT("(the same)")));
	const FString Wide = PrismDebugOverlay::Describe(*Viewport, FIntPoint(Design.X + 640, Design.Y), {});
	TestTrue(TEXT("A wider screen: the difference"), Wide.Contains(TEXT("(+640 x +0)")));

	// What has the focus in a Prism Button is CommonUI's button inside it.
	TStrongObjectPtr<UPrismButton> Button(CreateWidget<UPrismButton>(Game.Instance->GetWorld(), UPrismButton::StaticClass(), TEXT("Btn_Play")));
	const TSharedRef<SWidget> Outer = Button->TakeWidget();
	TSharedRef<SWidget> Inner = Outer;
	while (Inner->GetType() != TEXT("SCommonButton") && Inner->GetChildren()->Num() > 0)
	{
		Inner = Inner->GetChildren()->GetChildAt(0);
	}
	TestTrue(TEXT("The focusable part of a button"), Inner->SupportsKeyboardFocus() && Inner->GetType() == TEXT("SCommonButton"));
	TestEqual(TEXT("...is called by the button's name"), PrismDebugOverlay::DescribeWidget(*Inner), TEXT("Btn_Play (PrismButton)"));
	TestEqual(TEXT("Slate without a UMG widget: its type"), PrismDebugOverlay::DescribeWidget(*Layers), TEXT("SOverlay"));
	Button->ReleaseSlateResources(true);

	Switch->Set(true, ECVF_SetByCode);
	TestEqual(TEXT("On: the overlay is in the viewport"), Layers->GetNumWidgets(), 1);
	PrismDebugOverlay::Sync();
	TestEqual(TEXT("...once"), Layers->GetNumWidgets(), 1);
	Viewport->RemoveAllViewportWidgets();
	PrismDebugOverlay::Sync();
	TestEqual(TEXT("After the game removed every widget it comes back"), Layers->GetNumWidgets(), 1);
	Switch->Set(false, ECVF_SetByCode);
	TestEqual(TEXT("Off: it is gone"), Layers->GetNumWidgets(), 0);
	Game.Instance->GetWorldContext()->GameViewport = nullptr;
	return true;
}

#endif
