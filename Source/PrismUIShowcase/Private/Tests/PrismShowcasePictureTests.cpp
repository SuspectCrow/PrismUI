// The pictures of the showcase: each page is drawn off screen and compared with the picture that was accepted.
// Accept what changed on purpose: run these tests with -PrismAcceptPictures on the editor's command line.

#include "PrismShowcaseTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CommonInputSubsystem.h"
#include "Containers/Ticker.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EnhancedInputSubsystems.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Interfaces/IPluginManager.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"
#include "TextureResource.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismMenu.h"
#include "Widgets/PrismScreenStack.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SCanvas.h"

#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

namespace PrismShowcasePictures
{
	using namespace PrismShowcaseTests;

	/** Drawing needs a renderer: without one the engine leaves these tests out of the list. */
	constexpr EAutomationTestFlags DrawFlags = Flags | EAutomationTestFlags::NonNullRHI;

	/** As wide as the showcase usually is, and high enough that no page scrolls. */
	const FIntPoint WindowSize(1440, 1500);

	/** Steps of a fixed length: long enough for every fade to end, and what never ends (a spinner) is always at the same place. */
	constexpr int32 NumFrames = 40;
	constexpr double FrameTime = 0.05;

	/**
	 * How far a channel (0 to 255) may be off before a pixel counts as different; one such pixel fails. Measured on 2027-01-01 in
	 * UE 5.8: no difference at all between runs on one graphics card, and 3 at most between that card and Windows' software renderer.
	 */
	constexpr int32 ChannelTolerance = 4;

	struct FLook
	{
		const TCHAR* Name;
		/** In the showcase's list of themes. */
		int32 Theme;
		float TextScale;
	};
	const FLook Looks[] = { { TEXT("Dark"), 0, 1.f }, { TEXT("Light"), 1, 1.f }, { TEXT("LargeText"), 0, 1.5f } };

	/** The engine's clock, which the widgets and their materials are drawn with, stands still while this lives. */
	struct FFixedClock
	{
		FFixedClock() : TimeBefore(FApp::GetCurrentTime()), DeltaBefore(FApp::GetDeltaTime())
		{
			FApp::SetDeltaTime(FrameTime);
			Set(0);
		}

		~FFixedClock()
		{
			FApp::SetCurrentTime(TimeBefore);
			FApp::SetDeltaTime(DeltaBefore);
		}

		void Set(int32 Frame) const { FApp::SetCurrentTime(Start + Frame * FrameTime); }

		/** The same in every run: a skeleton's light is placed by the clock itself, and now it is on the blocks. */
		static constexpr double Start = 100000017.7;

		double TimeBefore;
		double DeltaBefore;
	};

	/** Slate runs a widget's timer, which every Prism motion is, only after its own frame marked it as due. Drawing off screen has no such frame. */
	struct FSlateTimers : FSlateApplicationBase
	{
		static void MarkDue()
		{
			(FSlateApplicationBase::Get().*(&FSlateTimers::UpdateAnyActiveTimersArePending))();
		}
	};

	struct FPicture
	{
		TArray<FColor> Pixels;
		FIntPoint Size = FIntPoint::ZeroValue;
	};

	/** Draws the window for so many steps of the clock and reads the last one back. */
	bool DrawWindow(const TSharedRef<SVirtualWindow>& Window, FPicture& OutPicture, int32 Frames = NumFrames)
	{
		const TStrongObjectPtr<UTextureRenderTarget2D> Target(NewObject<UTextureRenderTarget2D>(GetTransientPackage(), NAME_None, RF_Transient));
		Target->ClearColor = FLinearColor::Black;
		// As on the screen: Slate writes the colours ready to show, and the target takes them as they are.
		Target->InitCustomFormat(WindowSize.X, WindowSize.Y, PF_B8G8R8A8, /*bInForceLinearGamma*/ true);
		Target->UpdateResourceImmediate(true);

		const FFixedClock Clock;
		FWidgetRenderer* Renderer = new FWidgetRenderer(/*bUseGammaCorrection*/ true, /*bInClearTarget*/ true);
		FHittestGrid Grid;
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			Clock.Set(Frame);
			FSlateTimers::MarkDue();
			Renderer->DrawWindow(Target.Get(), Grid, Window, 1.f, FVector2D(WindowSize), static_cast<float>(FrameTime));
			FlushRenderingCommands();
		}
		BeginCleanup(Renderer);

		FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
		const bool bRead = Resource && Resource->ReadPixels(OutPicture.Pixels);
		Target->ReleaseResource();
		OutPicture.Size = WindowSize;
		return bRead && OutPicture.Pixels.Num() == WindowSize.X * WindowSize.Y;
	}

	/** An area of a picture. False when a part of it is outside. */
	bool Cut(const FPicture& Picture, const FSlateRect& Area, FPicture& OutPart)
	{
		const FIntRect Part(FMath::FloorToInt32(Area.Left), FMath::FloorToInt32(Area.Top), FMath::CeilToInt32(Area.Right), FMath::CeilToInt32(Area.Bottom));
		if (Part.Min.X < 0 || Part.Min.Y < 0 || Part.Max.X > Picture.Size.X || Part.Max.Y > Picture.Size.Y || Part.Width() <= 0 || Part.Height() <= 0)
		{
			return false;
		}
		OutPart.Size = Part.Size();
		OutPart.Pixels.Reset(Part.Area());
		for (int32 Y = Part.Min.Y; Y < Part.Max.Y; ++Y)
		{
			for (int32 X = Part.Min.X; X < Part.Max.X; ++X)
			{
				OutPart.Pixels.Add(Picture.Pixels[Y * Picture.Size.X + X].WithAlpha(255));
			}
		}
		return true;
	}

	/** Waits for what was asked for and comes late: icons, their textures, and shaders, until which the engine draws another material. */
	void FinishLoading()
	{
		FlushAsyncLoading();
#if WITH_EDITOR
		FAssetCompilingManager::Get().FinishAllCompilation();
#endif
	}

	/** Numbers are written the same way on every computer, whatever its language, for as long as this exists. */
	struct FEnglishNumbers
	{
		FEnglishNumbers()
		{
			FInternationalization::Get().BackupCultureState(Before);
			FInternationalization::Get().SetCurrentCulture(TEXT("en"));
		}
		~FEnglishNumbers() { FInternationalization::Get().RestoreCultureState(Before); }

		FInternationalization::FCultureStateSnapshot Before;
	};

	/** The showcase open on a page, as on a screen but in a window that is only drawn. */
	struct FScreen
	{
		/** First: the pages write their numbers when they are made. */
		const FEnglishNumbers Numbers;

		explicit FScreen(FAutomationTestBase& Test, const FString& Page)
		{
			if (!Test.TestNotNull(TEXT("The showcase loads"), Game.Showcase.Get()))
			{
				return;
			}
			UPrismShowcase& Showcase = *Game.Showcase;
			Window->SetContent(Showcase.TakeWidget());
			// The keys of its actions are mapped, and the key hints show them.
			Showcase.ActivateWidget();
			PageIndex = Showcase.Pages.IndexOfByPredicate([&Page](const FPrismShowcasePageEntry& Entry)
			{
				return Entry.Widget.GetAssetName() == TEXT("WBP_PrismShowcase") + Page + TEXT("_C");
			});
			Showcase.ShowPage(PageIndex);
			bReady = Test.TestTrue(Page + TEXT(": the page opens"), Showcase.GetPage() && Showcase.GetPage()->GetClass()->GetName().Contains(Page));
			if (bReady)
			{
				// CommonUI moves the screens of a stack by the real clock, so here they are there at once.
				Showcase.GetPage()->WidgetTree->ForEachWidget([](UWidget* Widget)
				{
					if (UPrismScreenStack* Stack = Cast<UPrismScreenStack>(Widget))
					{
						Stack->SetTransition(FPrismTransition(NAME_None, 0.f, NAME_None));
					}
				});
			}
		}

		~FScreen()
		{
			// The showcase puts the theme and the text size back when it goes.
			Window->SetContent(SNullWidget::NullWidget);
		}

		void Show(const FLook& Look) const
		{
			UPrismThemeLibrary::SetActiveTheme(Game.Showcase.Get(), Game.Showcase->Themes[Look.Theme].LoadSynchronous());
			UPrismThemeLibrary::SetTextScale(Look.TextScale);
			// The keys of the showcase's actions, now and not a frame later.
			FModifyContextOptions Now;
			Now.bForceImmediately = true;
			Game.Showcase->GetOwningLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->RequestRebuildControlMappings(Now);
			// Twice: the page asks for its icons when it is drawn, and for those of its keys only when it is opened with the keys there.
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				FPicture Unused;
				DrawWindow(Window, Unused, 2);
				FinishLoading();
				// Opened again, the page finds all of it there: a widget is told that its icon has come a frame later.
				Game.Showcase->ShowPage(PageIndex == 0 ? 1 : 0);
				Game.Showcase->ShowPage(PageIndex);
				// CommonUI's action bar fills on the next tick.
				FTSTicker::GetCoreTicker().Tick(static_cast<float>(FrameTime));
			}
			FinishLoading();
		}

		FGame Game;
		TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(FVector2D(WindowSize));
		int32 PageIndex = INDEX_NONE;
		bool bReady = false;
	};

	struct FDifference
	{
		int32 Largest = 0;
		/** Pixels off by more than the tolerance, and by anything at all. */
		int32 Pixels = 0;
		int32 AnyPixels = 0;
		FIntRect Area = FIntRect(MAX_int32, MAX_int32, MIN_int32, MIN_int32);
	};

	int32 GetOffset(const FColor& A, const FColor& B)
	{
		return FMath::Max3(FMath::Abs(A.R - B.R), FMath::Abs(A.G - B.G), FMath::Abs(A.B - B.B));
	}

	FDifference Compare(TConstArrayView64<FColor> Old, TConstArrayView64<FColor> New, FIntPoint Size)
	{
		FDifference Result;
		for (int32 Index = 0; Index < New.Num(); ++Index)
		{
			const int32 Offset = GetOffset(Old[Index], New[Index]);
			Result.Largest = FMath::Max(Result.Largest, Offset);
			Result.AnyPixels += Offset > 0;
			if (Offset > ChannelTolerance)
			{
				++Result.Pixels;
				Result.Area.Include(FIntPoint(Index % Size.X, Index / Size.X));
			}
		}
		return Result;
	}

	/** The old picture, the new one, and where they differ (white on the darkened new one), side by side in one file. */
	void SaveComparison(const FString& File, TConstArrayView64<FColor> Old, FIntPoint OldSize, TConstArrayView64<FColor> New, FIntPoint NewSize)
	{
		const FIntPoint Cell = OldSize.ComponentMax(NewSize);
		TArray<FColor> Sheet;
		Sheet.Init(FColor::Black, Cell.X * 3 * Cell.Y);
		for (int32 Y = 0; Y < Cell.Y; ++Y)
		{
			for (int32 X = 0; X < Cell.X; ++X)
			{
				const bool bOld = X < OldSize.X && Y < OldSize.Y;
				const bool bNew = X < NewSize.X && Y < NewSize.Y;
				const FColor Was = bOld ? Old[Y * OldSize.X + X] : FColor::Black;
				const FColor Is = bNew ? New[Y * NewSize.X + X] : FColor::Black;
				FColor* Row = &Sheet[Y * Cell.X * 3];
				Row[X] = Was;
				Row[Cell.X + X] = Is;
				Row[Cell.X * 2 + X] = bOld != bNew || GetOffset(Was, Is) > ChannelTolerance ? FColor::White : FColor(Is.R / 4, Is.G / 4, Is.B / 4);
			}
		}
		FImageUtils::SaveImageByExtension(*File, FImageView(Sheet.GetData(), Cell.X * 3, Cell.Y));
	}

	/** Compares a picture with the accepted one, or accepts it. */
	void Check(FAutomationTestBase& Test, const FString& Name, const FPicture& Picture)
	{
		const TArray<FColor>& Pixels = Picture.Pixels;
		const FIntPoint Size = Picture.Size;
		const FString Accepted = IPluginManager::Get().FindPlugin(TEXT("PrismUI"))->GetBaseDir() / TEXT("Tests/Pictures") / Name + TEXT(".png");
		const FString Comparison = FPaths::ProjectSavedDir() / TEXT("PrismUI/Pictures") / Name + TEXT(".png");
		IFileManager::Get().Delete(*Comparison, /*bRequireExists*/ false, /*bEvenReadOnly*/ false, /*bQuiet*/ true);

		FImage Old;
		const bool bHasOld = FPaths::FileExists(Accepted) && FImageUtils::LoadImage(*Accepted, Old);
		if (bHasOld)
		{
			Old.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
		}
		const bool bSameSize = bHasOld && FIntPoint(Old.SizeX, Old.SizeY) == Size;
		const FDifference Difference = bSameSize ? Compare(Old.AsBGRA8(), Pixels, Size) : FDifference();
		if (bSameSize)
		{
			Test.AddInfo(FString::Printf(TEXT("[Picture] Name=%s Largest=%d Pixels=%d AnyPixels=%d"), *Name, Difference.Largest, Difference.Pixels, Difference.AnyPixels));
		}
		if (bSameSize && Difference.Pixels == 0)
		{
			return;
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("PrismAcceptPictures")))
		{
			Test.TestTrue(Name + TEXT(": the new picture is saved"), FImageUtils::SaveImageByExtension(*Accepted, FImageView(Pixels.GetData(), Size.X, Size.Y)));
			Test.AddInfo(FString::Printf(TEXT("[Picture] Name=%s Result=Accepted"), *Name));
			return;
		}
		if (!bHasOld)
		{
			Test.AddError(FString::Printf(TEXT("%s: there is no accepted picture. Run the test with -PrismAcceptPictures to save one."), *Name));
			return;
		}
		SaveComparison(Comparison, Old.AsBGRA8(), FIntPoint(Old.SizeX, Old.SizeY), Pixels, Size);
		const FString File = FPaths::ConvertRelativePathToFull(Comparison);
		if (!bSameSize)
		{
			Test.AddError(FString::Printf(TEXT("%s: the page was %lld x %lld and is %d x %d. Old, new: %s"), *Name, Old.SizeX, Old.SizeY, Size.X, Size.Y, *File));
			return;
		}
		Test.AddError(FString::Printf(TEXT("%s: %d pixels differ, by up to %d of 255, between (%d, %d) and (%d, %d). Old, new, difference: %s"), *Name,
			Difference.Pixels, Difference.Largest, Difference.Area.Min.X, Difference.Area.Min.Y, Difference.Area.Max.X, Difference.Area.Max.Y, *File));
	}

	/** What the pointer or the focus does to a button, told to the Slate button inside. */
	void SetButtonState(const FScreen& Screen, const TSharedRef<SWidget>& Button, const FString& State)
	{
		// The outermost one is the user widget, which takes the focus too; the button is further in.
		TArray<TSharedRef<SWidget>> Path = { Button };
		do
		{
			Path.Add(Path.Last()->GetChildren()->GetChildAt(0));
		}
		while (!Path.Last()->SupportsKeyboardFocus() && Path.Last()->GetChildren()->Num() > 0);
		const TSharedRef<SWidget> Inner = Path.Last();
		const FGeometry Geometry = Inner->GetPaintSpaceGeometry();
		if (State == TEXT("Focused"))
		{
			// Focus given by code shows for a gamepad only, and a window that is only drawn cannot have the real focus.
			UCommonInputSubsystem::Get(Screen.Game.Showcase->GetOwningLocalPlayer())->SetCurrentInputType(ECommonInputType::Gamepad);
			Inner->OnFocusReceived(Geometry, FFocusEvent(EFocusCause::Navigation, 0));
			return;
		}
		const FVector2f Position(Geometry.GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
		const FPointerEvent Pointer(0, Position, Position, TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		// From the inside out, as Slate tells it: the user widget asks the button whether the pointer is over it.
		for (int32 Index = Path.Num() - 1; Index >= 0; --Index)
		{
			Path[Index]->OnMouseEnter(Geometry, Pointer);
		}
		if (State == TEXT("Pressed"))
		{
			Inner->OnMouseButtonDown(Geometry, Pointer);
		}
	}
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FPrismShowcasePicturesTest, "PrismUI.Showcase.Pictures", PrismShowcasePictures::DrawFlags)

void FPrismShowcasePicturesTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
	for (const TCHAR* Page : { TEXT("Foundations"), TEXT("Shapes"), TEXT("Text"), TEXT("Buttons"), TEXT("Inputs"), TEXT("Lists"), TEXT("Status"), TEXT("Overlays"), TEXT("Carousel"), TEXT("Sample") })
	{
		OutBeautifiedNames.Add(Page);
		OutTestCommands.Add(Page);
	}
}

bool FPrismShowcasePicturesTest::RunTest(const FString& Parameters)
{
	using namespace PrismShowcasePictures;
	const FScreen Screen(*this, Parameters);
	if (!Screen.bReady)
	{
		return false;
	}
	for (const FLook& Look : Looks)
	{
		Screen.Show(Look);
		const FString Name = Parameters + TEXT("_") + Look.Name;
		FPicture Whole;
		FPicture Page;
		if (TestTrue(Name + TEXT(": it is drawn"), DrawWindow(Screen.Window, Whole))
			&& TestTrue(Name + TEXT(": all of it fits in the window"), Cut(Whole, Screen.Game.Showcase->GetPage()->GetPaintSpaceGeometry().GetLayoutBoundingRect(), Page)))
		{
			Check(*this, Name, Page);
		}
	}
	return true;
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FPrismShowcaseButtonPicturesTest, "PrismUI.Showcase.ButtonPictures", PrismShowcasePictures::DrawFlags)

void FPrismShowcaseButtonPicturesTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
	for (const TCHAR* State : { TEXT("Hovered"), TEXT("Pressed"), TEXT("Focused") })
	{
		OutBeautifiedNames.Add(State);
		OutTestCommands.Add(State);
	}
}

bool FPrismShowcaseButtonPicturesTest::RunTest(const FString& Parameters)
{
	using namespace PrismShowcasePictures;
	// The states the page cannot show by itself. The six variants of its first row are put in one.
	const UEnum* Variants = StaticEnum<EPrismButtonVariant>();
	for (const FLook& Look : { Looks[0], Looks[1] })
	{
		const FScreen Screen(*this, TEXT("Buttons"));
		if (!Screen.bReady)
		{
			return false;
		}
		Screen.Show(Look);
		const FString Name = TEXT("Button") + Parameters + TEXT("_") + Look.Name;
		FPicture Whole;
		if (!TestTrue(Name + TEXT(": the page is drawn"), DrawWindow(Screen.Window, Whole)))
		{
			return false;
		}
		FSlateRect Area(FVector2D(WindowSize), FVector2D::ZeroVector);
		for (int32 Index = 0; Index < Variants->NumEnums() - 1; ++Index)
		{
			const FString Variant = Variants->GetNameStringByIndex(Index);
			const UWidget* Button = Screen.Game.Showcase->GetPage()->WidgetTree->FindWidget(FName(TEXT("Normal") + Variant));
			if (TestNotNull(TEXT("The button of ") + Variant, Button))
			{
				const TSharedRef<SWidget> Widget = Button->GetCachedWidget().ToSharedRef();
				const FSlateRect Bounds = Widget->GetPaintSpaceGeometry().GetLayoutBoundingRect();
				Area = FSlateRect(FMath::Min(Area.Left, Bounds.Left), FMath::Min(Area.Top, Bounds.Top), FMath::Max(Area.Right, Bounds.Right), FMath::Max(Area.Bottom, Bounds.Bottom));
				SetButtonState(Screen, Widget, Parameters);
			}
		}
		FPicture Row;
		// Room for the focus ring, which is outside the button.
		if (TestTrue(Name + TEXT(": it is drawn"), DrawWindow(Screen.Window, Whole) && Cut(Whole, Area.ExtendBy(FMargin(10.f)), Row)))
		{
			Check(*this, Name, Row);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseMenuPictureTest, "PrismUI.Showcase.MenuPicture", PrismShowcasePictures::DrawFlags)

bool FPrismShowcaseMenuPictureTest::RunTest(const FString& Parameters)
{
	using namespace PrismShowcasePictures;
	// An open menu is not on a page. Beside it stands its submenu, which needs a real screen to open.
	const FScreen Screen(*this, TEXT("Sample"));
	if (!Screen.bReady)
	{
		return false;
	}
	const TArray<UPrismMenuItem*> Children = {
		UPrismMenuItem::MakePrismMenuItem(TEXT("Chest"), INVTEXT("The chest"), NAME_None), UPrismMenuItem::MakePrismMenuItem(TEXT("Camp"), INVTEXT("The camp"), NAME_None) };
	const TArray<UPrismMenuItem*> Items = {
		UPrismMenuItem::MakePrismMenuHeading(INVTEXT("Old sword")),
		UPrismMenuItem::MakePrismMenuItem(TEXT("Equip"), INVTEXT("Equip"), TEXT("Shield")),
		UPrismMenuItem::MakePrismSubmenu(INVTEXT("Send to"), TEXT("Next"), Children),
		UPrismMenuItem::MakePrismMenuItem(TEXT("Split"), INVTEXT("Split"), NAME_None, /*bDanger*/ false, /*bEnabled*/ false),
		UPrismMenuItem::MakePrismMenuCheck(TEXT("Favorite"), INVTEXT("Favorite"), /*bChecked*/ true),
		UPrismMenuItem::MakePrismMenuSeparator(),
		UPrismMenuItem::MakePrismMenuItem(TEXT("Drop"), INVTEXT("Drop"), TEXT("Delete"), /*bDanger*/ true) };
	Items[1]->Key = EKeys::F;
	Items.Last()->Key = EKeys::X;
	for (const FLook& Look : Looks)
	{
		Screen.Show(Look);
		const FString Name = FString(TEXT("Menu_")) + Look.Name;
		const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(FVector2D(WindowSize));
		const TSharedRef<SCanvas> Ground = SNew(SCanvas);
		Window->SetContent(Ground);
		TArray<TStrongObjectPtr<UPrismMenu>> Menus;
		for (const TArray<UPrismMenuItem*>* Rows : { &Items, &Children })
		{
			TStrongObjectPtr<UPrismMenu>& Menu = Menus.Emplace_GetRef(CreateWidget<UPrismMenu>(Screen.Game.Showcase->GetOwningPlayer(), UPrismMenu::StaticClass()));
			Menu->Setup(*Rows, nullptr, NAME_None, Screen.Game.Showcase.Get());
			const TSharedRef<SWidget> Slate = Menu->TakeWidget();
			// The highlight: on Send to, and on the submenu's first row.
			for (int32 Step = 0; Step < (Rows == &Items ? 2 : 1); ++Step)
			{
				Slate->OnPreviewKeyDown(FGeometry(), FKeyEvent(EKeys::Down, FModifierKeysState(), 0, false, 0, 0));
			}
			Ground->AddSlot().Position(FVector2D(Rows == &Items ? 24.0 : 520.0, 24.0)).Size(FVector2D(480.0, 600.0))
			[
				SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Top) [ Slate ]
			];
		}
		FPicture Whole;
		// Twice, as for a page: the icons are asked for when it is drawn.
		DrawWindow(Window, Whole, 2);
		FinishLoading();
		FPicture Part;
		if (TestTrue(Name + TEXT(": it is drawn"), DrawWindow(Window, Whole) && Cut(Whole, FSlateRect(0.f, 0.f, 900.f, 560.f), Part)))
		{
			Check(*this, Name, Part);
		}
		Window->SetContent(SNullWidget::NullWidget);
	}
	return true;
}

#endif
