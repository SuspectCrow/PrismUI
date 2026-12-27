// The free functions of PrismTextShadow: sizes, resolutions, where the copies of the letters go, fonts, materials.
// The widget that draws with them is in SPrismTextShadow.cpp.

#include "Slate/SPrismTextShadow.h"

#include "Core/PrismUISettings.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"

namespace PrismTextShadow
{
	/** Past three standard deviations a Gaussian is under 1/255 of a filled area's shadow; one pixel more each side. */
	constexpr float MarginSigmas = 3.f;
	constexpr int32 MarginExtraPixels = 2;

	/** Masks are checked when they are painted; a widget that is cached is painted again only when told. */
	void HandleResolutionChanged(IConsoleVariable* Variable)
	{
		if (FSlateApplicationBase::IsInitialized())
		{
			FSlateApplicationBase::Get().InvalidateAllWidgets(/*bClearResourcesImmediately*/ false);
		}
	}

	TAutoConsoleVariable<float> CVarResolution(
		TEXT("Prism.TextShadow.Resolution"),
		0.f,
		TEXT("How finely Prism Text draws the textures of its soft shadows, as a share of the screen's pixels (0.05 to 1).\n")
		TEXT("0 (the default) uses Project Settings > Plugins > Prism UI > Text Shadow Resolution."),
		FConsoleVariableDelegate::CreateStatic(&HandleResolutionChanged),
		ECVF_Scalability);

	int32 GetMaskMargin(float Blur, float Spread, float PixelsPerUnit)
	{
		const float SpreadPixels = FMath::Clamp(Spread, 0.f, MaxSpread) * PixelsPerUnit;
		return FMath::CeilToInt32(MarginSigmas * GetBlurSigma(Blur, PixelsPerUnit) + SpreadPixels) + MarginExtraPixels;
	}

	void GetMaskMargins(const FPrismResolvedTextShadow& Shape, float ExtraUnits, float PixelsPerUnit, FIntPoint& OutMin, FIntPoint& OutMax)
	{
		const float Spread = Shape.Type == EPrismTextShadowType::Drop ? Shape.Spread : 0.f;
		const int32 Margin = GetMaskMargin(Shape.Blur, Spread, PixelsPerUnit) + FMath::CeilToInt32(FMath::Max(ExtraUnits, 0.f) * PixelsPerUnit);
		OutMin = FIntPoint(Margin);
		OutMax = FIntPoint(Margin);
		if (Shape.Type == EPrismTextShadowType::Long)
		{
			const FVector2f Reach = GetLongDirection(Shape.Angle) * FMath::Clamp(Shape.Length, 0.f, MaxLength) * PixelsPerUnit;
			OutMin.X += FMath::CeilToInt32(FMath::Max(0.f, -Reach.X));
			OutMin.Y += FMath::CeilToInt32(FMath::Max(0.f, -Reach.Y));
			OutMax.X += FMath::CeilToInt32(FMath::Max(0.f, Reach.X));
			OutMax.Y += FMath::CeilToInt32(FMath::Max(0.f, Reach.Y));
		}
	}

	float GetResolutionSetting()
	{
		// Any thread: a loading screen paints on its own.
		const float Override = CVarResolution.GetValueOnAnyThread();
		const float Setting = Override > 0.f ? Override : GetDefault<UPrismUISettings>()->TextShadowResolution;
		return FMath::Clamp(Setting, MinResolution, 1.f);
	}

	float GetMaskResolution(float Blur, float Scale, float Setting)
	{
		const float Sigma = GetBlurSigma(Blur, Scale);
		if (Sigma <= 0.f)
		{
			return 1.f;
		}
		return FMath::Clamp(FMath::Max(Setting, MinMaskSigmaPixels / Sigma), MinResolution, 1.f);
	}

	void MakeSpreadOffsets(float SpreadPixels, float BlurSigmaPixels, TArray<FVector2f>& OutOffsets)
	{
		OutOffsets.Reset();
		OutOffsets.Add(FVector2f::ZeroVector);
		constexpr float MinSpreadPixels = 0.25f;
		if (SpreadPixels < MinSpreadPixels)
		{
			return;
		}
		// Copies a pixel apart leave no gap a stroke could slip through, and a blur smooths out gaps as wide as its
		// deviation. Each ring holds a copy per spacing of its length, so no point of the disc is further than 0.71
		// spacings from a copy.
		constexpr float MinSpacing = 1.f;
		const float WantedSpacing = FMath::Max(MinSpacing, BlurSigmaPixels);
		const int32 NumRings = FMath::Clamp(FMath::CeilToInt32(SpreadPixels / WantedSpacing), 1, MaxSpreadRings);
		const float Spacing = SpreadPixels / static_cast<float>(NumRings);
		for (int32 Ring = 1; Ring <= NumRings; ++Ring)
		{
			const float Radius = Spacing * static_cast<float>(Ring);
			const int32 NumCopies = FMath::CeilToInt32(UE_TWO_PI * static_cast<float>(Ring));
			// Every other ring turns by half a step, so the copies do not line up along spokes.
			const float Phase = static_cast<float>(Ring % 2) * UE_PI / static_cast<float>(NumCopies);
			for (int32 Index = 0; Index < NumCopies; ++Index)
			{
				const float Angle = Phase + UE_TWO_PI * static_cast<float>(Index) / static_cast<float>(NumCopies);
				OutOffsets.Add(Radius * FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)));
			}
		}
	}

	FVector2f GetLongDirection(float AngleDegrees)
	{
		const float Radians = FMath::DegreesToRadians(AngleDegrees);
		// Slate's Y goes down: 0 degrees points up the screen. A part that is zero but for rounding is zero, so a shadow
		// pointing right does not grow its mask by a pixel up and down.
		const auto Clean = [](float Value) { return FMath::Abs(Value) < UE_KINDA_SMALL_NUMBER ? 0.f : Value; };
		return FVector2f(Clean(FMath::Sin(Radians)), Clean(-FMath::Cos(Radians)));
	}

	void MakeLongOffsets(float LengthPixels, float AngleDegrees, float Fade, float BlurSigmaPixels, TArray<FVector2f>& OutOffsets, TArray<float>& OutLevels)
	{
		OutOffsets.Reset();
		OutLevels.Reset();
		constexpr float MinLengthPixels = 0.25f;
		constexpr float MinSpacing = 1.f;
		const FVector2f Reach = GetLongDirection(AngleDegrees) * FMath::Max(LengthPixels, 0.f);
		const int32 NumSteps = LengthPixels < MinLengthPixels ? 0
			: FMath::Clamp(FMath::CeilToInt32(LengthPixels / FMath::Max(MinSpacing, BlurSigmaPixels)), 1, MaxLongCopies - 1);
		const float ClampedFade = FMath::Clamp(Fade, 0.f, 1.f);
		for (int32 Step = NumSteps; Step >= 0; --Step)
		{
			const float T = NumSteps > 0 ? static_cast<float>(Step) / static_cast<float>(NumSteps) : 0.f;
			OutOffsets.Add(Reach * T);
			OutLevels.Add(1.f - ClampedFade * T);
		}
	}

	FSlateFontInfo MakeShadowFont(const FSlateFontInfo& TextFont)
	{
		FSlateFontInfo Font = TextFont;
		Font.FontMaterial = nullptr;
		Font.OutlineSettings.OutlineMaterial = nullptr;
		// The outline's size moves the letters and sizes the lines, so it stays: the shadow's letters then sit exactly
		// under the text's. It is only drawn when the font asks for outlined shadows; white, so each shadow tints it.
		Font.OutlineSettings.OutlineColor = Font.OutlineSettings.bApplyOutlineToDropShadows ? FLinearColor::White : FLinearColor::Transparent;
		return Font;
	}

	FSlateFontInfo MakeInnerShadowFont(const FSlateFontInfo& TextFont, UMaterialInterface* InnerMaterial)
	{
		FSlateFontInfo Font = TextFont;
		Font.FontMaterial = InnerMaterial;
		// Kept for the layout, never drawn: an inner shadow lies inside the letters' own shape.
		Font.OutlineSettings.OutlineMaterial = nullptr;
		Font.OutlineSettings.OutlineColor = FLinearColor::Transparent;
		return Font;
	}

	TSharedRef<STextBlock> MakeInnerShadowLayer(bool bSimpleTextMode)
	{
		// White letters: the material gives them the inner shadows' colours. The engine's shadow is never drawn here,
		// but its offset moves the letters, so the owner sets the text's offset on this block too.
		const TSharedRef<STextBlock> Layer = SNew(STextBlock)
			.SimpleTextMode(bSimpleTextMode)
			.ColorAndOpacity(FSlateColor(FLinearColor::White))
			.ShadowOffset(FVector2D::ZeroVector)
			.ShadowColorAndOpacity(FLinearColor::Transparent);
		// Collapsed costs no layout; the owner shows it while there are inner shadows.
		Layer->SetVisibility(EVisibility::Collapsed);
#if WITH_ACCESSIBILITY
		Layer->SetAccessibleBehavior(EAccessibleBehavior::NotAccessible);
		Layer->SetCanChildrenBeAccessible(false);
#endif
		return Layer;
	}

	namespace MaterialsPrivate
	{
		/** Rooted while loaded: nothing else references them, and a garbage collection must not take them. */
		UMaterialInterface* MaskMaterial = nullptr;
		UMaterialInterface* InnerMaterial = nullptr;
		bool bTriedMask = false;
		bool bTriedInner = false;

		/** Finds the material in memory (made by the editor script this session, say), else loads it once. */
		UMaterialInterface* Get(UMaterialInterface*& Material, bool& bTried, const TCHAR* Path)
		{
			if (Material || !IsInGameThread())
			{
				return Material;
			}
			Material = FindObject<UMaterialInterface>(nullptr, Path);
			if (!Material && !bTried)
			{
				// Loaded once: a missing material would otherwise log a warning on every new shadow.
				bTried = true;
				Material = LoadObject<UMaterialInterface>(nullptr, Path);
			}
			if (Material)
			{
				Material->AddToRoot();
			}
			return Material;
		}

		void Release(UMaterialInterface*& Material, bool& bTried)
		{
			if (Material && UObjectInitialized())
			{
				Material->RemoveFromRoot();
			}
			Material = nullptr;
			bTried = false;
		}
	}

	void LoadMaterials()
	{
		GetMaskMaterial();
		GetInnerMaterial();
	}

	void ReleaseMaterials()
	{
		using namespace MaterialsPrivate;
		Release(MaskMaterial, bTriedMask);
		Release(InnerMaterial, bTriedInner);
	}

	UMaterialInterface* GetMaskMaterial()
	{
		using namespace MaterialsPrivate;
		return Get(MaskMaterial, bTriedMask, MaskMaterialPath);
	}

	UMaterialInterface* GetInnerMaterial()
	{
		using namespace MaterialsPrivate;
		return Get(InnerMaterial, bTriedInner, InnerMaterialPath);
	}
}
