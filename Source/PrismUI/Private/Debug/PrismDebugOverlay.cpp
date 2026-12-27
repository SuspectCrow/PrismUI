#include "Debug/PrismDebugOverlay.h"

#if !UE_BUILD_SHIPPING

#include "Blueprint/UserWidget.h"
#include "CommonInputSubsystem.h"
#include "Core/PrismStats.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismThemeSubsystem.h"
#include "Core/PrismUISettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/UserInterfaceSettings.h"
#include "Framework/Application/SlateUser.h"
#include "HAL/IConsoleManager.h"
#include "Styling/CoreStyle.h"
#include "Types/ReflectionMetadata.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace PrismDebugOverlayPrivate
{
	/** Above tooltips (10000) and whatever a game puts over its own UI. */
	constexpr int32 ZOrder = 1000000;
	/** Seconds between two texts: long enough to read, short enough to follow the focus. */
	constexpr double RefreshSeconds = 0.25;

	TAutoConsoleVariable<bool> CVarDebug(
		TEXT("Prism.Debug"),
		false,
		TEXT("Shows Prism UI's debug overlay in the game: screen size, DPI scale, difference from the Design Resolution, focused\n")
		TEXT("widget, input device, theme, registered widgets and shape meshes built per frame."),
		FConsoleVariableDelegate::CreateLambda([](IConsoleVariable*) { PrismDebugOverlay::Sync(); }),
		ECVF_Default);

	/** The text in its corner. It ticks to count the meshes of each frame; the clock is real time, so it runs while paused. */
	class SPrismDebugOverlay : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPrismDebugOverlay) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, UGameViewportClient* InViewport)
		{
			Viewport = InViewport;
			LastBuilt = PrismStats::MeshesBuilt;
			SetVisibility(EVisibility::HitTestInvisible);
			SetCanTick(true);
			ChildSlot
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Top)
			.Padding(12.f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.75f))
				.Padding(FMargin(12.f, 8.f))
				[
					SAssignNew(Text, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
					.ColorAndOpacity(FLinearColor::White)
				]
			];
			Refresh({});
		}

		virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
		{
			const uint32 Built = PrismStats::MeshesBuilt - LastBuilt;
			LastBuilt = PrismStats::MeshesBuilt;
			Sum += Built;
			Most = FMath::Max(Most, Built);
			++NumFrames;
			if (InCurrentTime < NextRefresh || !Viewport.IsValid())
			{
				return;
			}
			Refresh({ static_cast<float>(Sum) / NumFrames, Most });
			NextRefresh = InCurrentTime + RefreshSeconds;
			Sum = 0;
			Most = 0;
			NumFrames = 0;
		}

	private:
		void Refresh(const PrismDebugOverlay::FMeshCount& Meshes)
		{
			const FIntPoint ScreenSize = Viewport->Viewport ? Viewport->Viewport->GetSizeXY() : FIntPoint::ZeroValue;
			Text->SetText(FText::FromString(PrismDebugOverlay::Describe(*Viewport, ScreenSize, Meshes)));
		}

		TWeakObjectPtr<UGameViewportClient> Viewport;
		TSharedPtr<STextBlock> Text;
		double NextRefresh = 0.0;
		uint32 LastBuilt = 0;
		uint32 Sum = 0;
		uint32 Most = 0;
		int32 NumFrames = 0;
	};

	struct FShown
	{
		TWeakObjectPtr<UGameViewportClient> Viewport;
		TWeakPtr<SWidget> Widget;
	};
	TArray<FShown> Shown;
	FDelegateHandle ViewportCreatedHandle;

	FString DescribeFocus(const ULocalPlayer* Player)
	{
		const TSharedPtr<const FSlateUser> User = Player ? Player->GetSlateUser() : nullptr;
		const TSharedPtr<SWidget> Focused = User ? User->GetFocusedWidget() : nullptr;
		return Focused ? PrismDebugOverlay::DescribeWidget(*Focused) : FString(TEXT("nothing"));
	}

	FString DescribeInput(const ULocalPlayer* Player)
	{
		const UCommonInputSubsystem* Input = Player ? UCommonInputSubsystem::Get(Player) : nullptr;
		if (!Input)
		{
			return TEXT("no player");
		}
		switch (Input->GetCurrentInputType())
		{
		case ECommonInputType::Gamepad: return FString::Printf(TEXT("Gamepad (%s)"), *Input->GetCurrentGamepadName().ToString());
		case ECommonInputType::Touch: return TEXT("Touch");
		default: return TEXT("Mouse and keyboard");
		}
	}
}

FString PrismDebugOverlay::DescribeWidget(const SWidget& Slate)
{
	// FReflectionMetaData's own search passes over widgets that no asset made, such as the parts of a Prism control.
	const UWidget* Widget = nullptr;
	for (const SWidget* Current = &Slate; Current && !Widget; Current = Current->GetParentWidget().Get())
	{
		const TSharedPtr<FReflectionMetaData> MetaData = Current->GetMetaData<FReflectionMetaData>();
		Widget = MetaData ? Cast<UWidget>(MetaData->SourceObject.Get()) : nullptr;
	}
	if (!Widget)
	{
		return Slate.GetTypeAsString();
	}
	const UUserWidget* Owner = Widget->GetTypedOuter<UUserWidget>();
	if (Owner && !Widget->Implements<UPrismThemedWidget>() && Owner->Implements<UPrismThemedWidget>())
	{
		Widget = Owner;
		Owner = Widget->GetTypedOuter<UUserWidget>();
	}
	FString Result = FString::Printf(TEXT("%s (%s)"), *Widget->GetName(), *Widget->GetClass()->GetName());
	if (Owner)
	{
		Result += TEXT(" in ") + Owner->GetClass()->GetName();
	}
	return Result;
}

FString PrismDebugOverlay::Describe(const UGameViewportClient& Viewport, FIntPoint ScreenSize, const FMeshCount& Meshes)
{
	using namespace PrismDebugOverlayPrivate;
	const UUserInterfaceSettings& UISettings = *GetDefault<UUserInterfaceSettings>();
	const FIntPoint Design = GetDefault<UPrismUISettings>()->DesignResolution;
	const float Scale = FMath::Max(UISettings.GetDPIScaleBasedOnSize(ScreenSize), UE_KINDA_SMALL_NUMBER);
	const float DesignScale = UISettings.GetDPIScaleBasedOnSize(Design);
	const FIntPoint Layout(FMath::RoundToInt32(ScreenSize.X / Scale), FMath::RoundToInt32(ScreenSize.Y / Scale));
	const FIntPoint Difference = Layout - Design;
	// The DPI curve's scales are rounded (0.666 for 720 lines), which is a pixel or two and no difference in the layout.
	const bool bSame = FMath::Abs(Difference.X) <= Design.X * 0.005f && FMath::Abs(Difference.Y) <= Design.Y * 0.005f;

	const UGameInstance* GameInstance = Viewport.GetGameInstance();
	const ULocalPlayer* Player = GameInstance ? GameInstance->GetFirstGamePlayer() : nullptr;
	const UPrismThemeSubsystem* Themes = GameInstance ? GameInstance->GetSubsystem<UPrismThemeSubsystem>() : nullptr;
	const UPrismTheme* Theme = Themes ? Themes->GetPlayerTheme(Player) : FPrismThemeRegistry::GetDefaultTheme();

	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("Screen      %d x %d"), ScreenSize.X, ScreenSize.Y));
	Lines.Add(FString::Printf(TEXT("DPI scale   %.2f"), Scale));
	if (!FMath::IsNearlyEqual(DesignScale, 1.f, 0.005f))
	{
		Lines.Last() += FString::Printf(TEXT(" (%.2f at the design size, should be 1.00: see the DPI curve)"), DesignScale);
	}
	Lines.Add(FString::Printf(TEXT("Layout      %d x %d, design %d x %d"), Layout.X, Layout.Y, Design.X, Design.Y));
	Lines.Last() += bSame ? FString(TEXT(" (the same)")) : FString::Printf(TEXT(" (%+d x %+d)"), Difference.X, Difference.Y);
	Lines.Add(TEXT("Focus       ") + DescribeFocus(Player));
	Lines.Add(TEXT("Input       ") + DescribeInput(Player));
	Lines.Add(TEXT("Theme       ") + GetNameSafe(Theme));
	Lines.Add(FString::Printf(TEXT("Widgets     %d with a theme"), FPrismThemeRegistry::GetNumRegisteredWidgets()));
	Lines.Add(FString::Printf(TEXT("Meshes      %.1f built a frame, %u at most"), Meshes.PerFrame, Meshes.Most));
	return FString::Join(Lines, TEXT("\n"));
}

void PrismDebugOverlay::Sync()
{
	using namespace PrismDebugOverlayPrivate;
	const bool bShow = CVarDebug.GetValueOnGameThread();
	Shown.RemoveAll([bShow](const FShown& Entry)
	{
		const TSharedPtr<SWidget> Widget = Entry.Widget.Pin();
		if (Widget && Entry.Viewport.IsValid() && !bShow)
		{
			Entry.Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
		}
		return !bShow || !Widget || !Entry.Viewport.IsValid();
	});
	if (!bShow || !GEngine)
	{
		return;
	}
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		UGameViewportClient* Viewport = Context.GameViewport;
		if (Viewport && !Shown.ContainsByPredicate([Viewport](const FShown& Entry) { return Entry.Viewport == Viewport; }))
		{
			const TSharedRef<SWidget> Widget = SNew(SPrismDebugOverlay, Viewport);
			Viewport->AddViewportWidgetContent(Widget, ZOrder);
			Shown.Add({ Viewport, Widget });
		}
	}
}

void PrismDebugOverlay::Startup()
{
	PrismDebugOverlayPrivate::ViewportCreatedHandle = UGameViewportClient::OnViewportCreated().AddStatic(&PrismDebugOverlay::Sync);
}

void PrismDebugOverlay::Shutdown()
{
	using namespace PrismDebugOverlayPrivate;
	UGameViewportClient::OnViewportCreated().Remove(ViewportCreatedHandle);
	for (const FShown& Entry : Shown)
	{
		const TSharedPtr<SWidget> Widget = Entry.Widget.Pin();
		if (Widget && Entry.Viewport.IsValid())
		{
			Entry.Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
		}
	}
	Shown.Empty();
}

#endif
