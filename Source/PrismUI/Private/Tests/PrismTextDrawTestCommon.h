#pragma once

// Helpers of the tests that draw Prism text off screen and read the pixels back.

#include "Algo/Count.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInterface.h"
#include "RenderingThread.h"
#include "Slate/SPrismTextShadow.h"
#include "Slate/WidgetRenderer.h"
#include "Styling/CoreStyle.h"
#include "Tests/PrismTestCommon.h"
#include "TextureResource.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Layout/SBox.h"
#include "Input/HittestGrid.h"
#include "Widgets/SVirtualWindow.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTextDrawTests
{
	/** Drawing tests need a renderer: under -nullrhi (Test.ps1 without -Render) the engine leaves them out of the list. */
	inline constexpr EAutomationTestFlags DrawFlags = PrismTests::Flags | EAutomationTestFlags::NonNullRHI;

	/**
	 * Draws a widget off screen at a scale (pixels per Slate unit) and reads it back: linear, premultiplied, by rows.
	 * With a window position (pixels), the widget is laid out there and drawn into the target's corner, as a Retainer Box draws its content.
	 */
	inline bool Draw(const TSharedRef<SWidget>& Widget, float Scale, FIntPoint& OutSize, TArray<FLinearColor>& OutPixels,
		FVector2f WindowPosition = FVector2f::ZeroVector)
	{
		Widget->SlatePrepass(Scale);
		const FVector2D Desired = Widget->GetDesiredSize() * Scale;
		OutSize = FIntPoint(FMath::CeilToInt32(Desired.X), FMath::CeilToInt32(Desired.Y));

		const TStrongObjectPtr<UTextureRenderTarget2D> Target(NewObject<UTextureRenderTarget2D>(GetTransientPackage(), NAME_None, RF_Transient));
		Target->ClearColor = FLinearColor::Transparent;
		Target->InitCustomFormat(OutSize.X, OutSize.Y, PF_FloatRGBA, /*bInForceLinearGamma*/ true);
		Target->UpdateResourceImmediate(true);

		FWidgetRenderer* Renderer = new FWidgetRenderer(/*bUseGammaCorrection*/ false, /*bInClearTarget*/ true);
		if (WindowPosition.IsZero())
		{
			Renderer->DrawWidget(Target.Get(), Widget, Scale, FVector2D(OutSize), 0.f);
		}
		else
		{
			// What a Retainer Box does (SRetainerWidget::PaintRetainedContentImpl, UE 5.8): the widget keeps its place in
			// the window and the renderer's view offset moves it to the corner of the target.
			const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(FVector2D(OutSize));
			const TSharedPtr<SWidget> OldParent = Widget->GetParentWidget();
			Window->SetContent(Widget);
			FHittestGrid HitTestGrid;
			const FGeometry Geometry = FGeometry::MakeRoot(FVector2D(OutSize) / Scale, FSlateLayoutTransform(Scale, FVector2D(WindowPosition)));
			Renderer->ViewOffset = -FVector2D(WindowPosition);
			Renderer->DrawWindow(Target.Get(), HitTestGrid, Window, Geometry, Geometry.GetLayoutBoundingRect(), 0.f);
			if (OldParent.IsValid())
			{
				Widget->AssignParentWidget(OldParent);
			}
		}
		FlushRenderingCommands();
		BeginCleanup(Renderer);

		FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
		const bool bRead = Resource && Resource->ReadLinearColorPixels(OutPixels, FReadSurfaceDataFlags(RCM_MinMax));
		Target->ReleaseResource();
		return bRead && OutPixels.Num() == OutSize.X * OutSize.Y;
	}

	/** The opacity along one row. */
	inline TArray<float> Row(const TArray<FLinearColor>& Pixels, const FIntPoint& Size, int32 Y)
	{
		TArray<float> Alpha;
		Alpha.Reserve(Size.X);
		for (int32 X = 0; X < Size.X; ++X)
		{
			Alpha.Add(Pixels[Y * Size.X + X].A);
		}
		return Alpha;
	}

	/** How many pixels of a row are at least half opaque: the width of a stroke. */
	inline int32 Width(const TArray<float>& Alpha)
	{
		return Algo::CountIf(Alpha, [](float Value) { return Value >= 0.5f; });
	}

	/** One tall stroke: across a row its shadow is the stroke's box, grown and blurred, which is easy to measure. */
	inline constexpr float StrokePadding = 48.f;

	struct FStroke
	{
		TSharedRef<SPrismTextShadow> Shadow = SNew(SPrismTextShadow);
		TSharedRef<SWidget> Root = SNew(SBox).Padding(StrokePadding)[Shadow];

		FStroke()
		{
			Shadow->SetText(FText::FromString(TEXT("l")));
			Shadow->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 72));
		}

		/** The opacity across the stroke, halfway down its line, where it is full width. */
		bool DrawRow(FAutomationTestBase& Test, float Scale, TArray<float>& OutAlpha) const
		{
			FIntPoint Size;
			TArray<FLinearColor> Pixels;
			if (!Test.TestTrue(TEXT("The shadow draws"), Draw(Root, Scale, Size, Pixels)))
			{
				return false;
			}
			const int32 Y = FMath::RoundToInt32((StrokePadding + 0.5f * Shadow->GetDesiredSize().Y) * Scale);
			OutAlpha = Row(Pixels, Size, Y);
			return true;
		}
	};

	/** The mask material, loaded and compiled: while its shaders compile the engine draws a fallback material instead. */
	inline bool LoadMaskMaterial(FAutomationTestBase& Test)
	{
		UMaterialInterface* MaskMaterial = LoadObject<UMaterialInterface>(nullptr, PrismTextShadow::MaskMaterialPath);
		if (!Test.TestNotNull(TEXT("M_PrismTextShadow exists"), MaskMaterial))
		{
			return false;
		}
		MaskMaterial->EnsureIsComplete();
		return true;
	}

	/** What the edge of a shadow across one row looks like. */
	struct FProfile
	{
		int32 Peak = INDEX_NONE;
		float PeakAlpha = 0.f;
		/** No second hump: from the peak outwards the opacity only falls. Copies of the letters would make ripples. */
		bool bSingleHump = false;
		/** Pixels between 10% and 90% of the peak on the left flank: about 2.56 deviations for a Gaussian. */
		int32 RiseWidth = 0;
	};

	inline FProfile Measure(const TArray<float>& Alpha)
	{
		constexpr float Noise = 2.f / 255.f;
		FProfile Profile;
		for (int32 X = 0; X < Alpha.Num(); ++X)
		{
			if (Alpha[X] > Profile.PeakAlpha)
			{
				Profile.PeakAlpha = Alpha[X];
				Profile.Peak = X;
			}
		}
		if (Profile.Peak == INDEX_NONE)
		{
			return Profile;
		}
		// The top of a wide stroke is flat; walk out from the middle of its plateau.
		int32 PlateauEnd = Profile.Peak;
		while (PlateauEnd + 1 < Alpha.Num() && Alpha[PlateauEnd + 1] >= Profile.PeakAlpha - Noise)
		{
			++PlateauEnd;
		}
		Profile.bSingleHump = true;
		for (int32 X = Profile.Peak; X > 0; --X)
		{
			Profile.bSingleHump &= Alpha[X - 1] <= Alpha[X] + Noise;
		}
		for (int32 X = PlateauEnd; X + 1 < Alpha.Num(); ++X)
		{
			Profile.bSingleHump &= Alpha[X + 1] <= Alpha[X] + Noise;
		}
		int32 Low = Profile.Peak;
		while (Low > 0 && Alpha[Low] > 0.1f * Profile.PeakAlpha)
		{
			--Low;
		}
		int32 High = Profile.Peak;
		while (High > 0 && Alpha[High] > 0.9f * Profile.PeakAlpha)
		{
			--High;
		}
		Profile.RiseWidth = High - Low;
		return Profile;
	}
}

#endif
