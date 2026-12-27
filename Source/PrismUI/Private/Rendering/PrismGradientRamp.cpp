#include "Rendering/PrismGradientRamp.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/PrismShapeDesc.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

namespace PrismGradientRampPrivate
{
	/** What a ramp's texels depend on: the resolved stops and how they blend. */
	struct FRampKey
	{
		TArray<FPrismPaintStop, TInlineAllocator<4>> Stops;
		bool bInterpolateInSRGB = true;

		bool operator==(const FRampKey& Other) const
		{
			return bInterpolateInSRGB == Other.bInterpolateInSRGB && Stops == Other.Stops;
		}

		friend uint32 GetTypeHash(const FRampKey& Key)
		{
			uint32 Hash = GetTypeHash(Key.bInterpolateInSRGB);
			for (const FPrismPaintStop& Stop : Key.Stops)
			{
				Hash = HashCombineFast(Hash, GetTypeHash(Stop.Position));
				Hash = HashCombineFast(Hash, GetTypeHash(Stop.Color));
			}
			return Hash;
		}
	};

	/** Weak: a ramp no material uses any more is collected, and its entry goes when the next ramp is made. */
	TMap<FRampKey, TWeakObjectPtr<UTexture2D>> Ramps;

	/** Rooted while loaded: only the code refers to it, and a garbage collection must not take it. */
	UMaterialInterface* TextMaterial = nullptr;
	bool bTriedTextMaterial = false;

	// The text material's parameters (Tools/Python/prism_create_text_materials.py).
	const FName RampParameter(TEXT("Ramp"));
	const FName RampWidthParameter(TEXT("Ramp Width"));
	const FName TypeParameter(TEXT("Type"));
	const FName AngleParameter(TEXT("Angle"));
	const FName CenterParameter(TEXT("Center"));
	const FName RadiusParameter(TEXT("Radius"));
	const FName BoxParameter(TEXT("Box"));
	const FName BoxPerPixelParameter(TEXT("Box Per Pixel"));

	/** The material's Type: 0 linear, 1 radial, 2 angular. */
	float MaterialType(EPrismFillType Type)
	{
		switch (Type)
		{
		case EPrismFillType::RadialGradient:
			return 1.f;
		case EPrismFillType::AngularGradient:
			return 2.f;
		default:
			return 0.f;
		}
	}
}

namespace PrismGradientRamp
{
	void Bake(const FPrismPaint& Paint, TArray<FColor>& OutTexels)
	{
		OutTexels.SetNumUninitialized(Width);
		for (int32 Index = 0; Index < Width; ++Index)
		{
			const float T = static_cast<float>(Index) / static_cast<float>(Width - 1);
			OutTexels[Index] = Paint.EvaluateStops(T).ToFColorSRGB();
		}
	}

	UTexture2D* FindOrMake(const FPrismPaint& Paint)
	{
		using namespace PrismGradientRampPrivate;
		if (!IsInGameThread())
		{
			return nullptr;
		}

		FRampKey Key;
		Key.Stops = Paint.Stops;
		Key.bInterpolateInSRGB = Paint.bInterpolateInSRGB;
		if (const TWeakObjectPtr<UTexture2D>* Found = Ramps.Find(Key))
		{
			if (UTexture2D* Texture = Found->Get())
			{
				return Texture;
			}
		}
		for (auto It = Ramps.CreateIterator(); It; ++It)
		{
			if (!It.Value().IsValid())
			{
				It.RemoveCurrent();
			}
		}

		TArray<FColor> Texels;
		Bake(Paint, Texels);
		const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Texels.GetData()), Texels.Num() * static_cast<int64>(sizeof(FColor)));
		const FName Name = MakeUniqueObjectName(GetTransientPackage(), UTexture2D::StaticClass(), TEXT("PrismGradientRamp"));
		UTexture2D* Texture = UTexture2D::CreateTransient(Width, 1, PF_B8G8R8A8, Name, Bytes);
		if (!Texture)
		{
			return nullptr;
		}
		// sRGB texels, decoded to linear light by the sampler; bilinear between texels, never wrapping round.
		Texture->SRGB = true;
		Texture->Filter = TF_Bilinear;
		Texture->AddressX = TA_Clamp;
		Texture->AddressY = TA_Clamp;
		Texture->UpdateResource();
		Ramps.Add(MoveTemp(Key), Texture);
		return Texture;
	}

	void ApplyToTextMaterial(UMaterialInstanceDynamic& Material, const FPrismPaint& Paint)
	{
		using namespace PrismGradientRampPrivate;
		Material.SetTextureParameterValue(RampParameter, FindOrMake(Paint));
		Material.SetScalarParameterValue(RampWidthParameter, static_cast<float>(Width));
		Material.SetScalarParameterValue(TypeParameter, MaterialType(Paint.Type));
		Material.SetScalarParameterValue(AngleParameter, Paint.AngleDegrees);
		Material.SetVectorParameterValue(CenterParameter, FLinearColor(Paint.Center.X, Paint.Center.Y, 0.f, 0.f));
		Material.SetVectorParameterValue(RadiusParameter, FLinearColor(Paint.Radius.X, Paint.Radius.Y, 0.f, 0.f));
	}

	void SetTextBox(UMaterialInstanceDynamic& Material, const FVector4f& Box, const FVector4f& PerPixel)
	{
		using namespace PrismGradientRampPrivate;
		Material.SetVectorParameterValue(BoxParameter, FLinearColor(Box.X, Box.Y, Box.Z, Box.W));
		Material.SetVectorParameterValue(BoxPerPixelParameter, FLinearColor(PerPixel.X, PerPixel.Y, PerPixel.Z, PerPixel.W));
	}

	UMaterialInterface* GetTextMaterial()
	{
		using namespace PrismGradientRampPrivate;
		if (TextMaterial || !IsInGameThread())
		{
			return TextMaterial;
		}
		// Found in memory when the editor script made it this session; loaded once, so a missing one warns once.
		TextMaterial = FindObject<UMaterialInterface>(nullptr, TextMaterialPath);
		if (!TextMaterial && !bTriedTextMaterial)
		{
			bTriedTextMaterial = true;
			TextMaterial = LoadObject<UMaterialInterface>(nullptr, TextMaterialPath);
		}
		if (TextMaterial)
		{
			TextMaterial->AddToRoot();
		}
		return TextMaterial;
	}

	void LoadMaterial()
	{
		GetTextMaterial();
	}

	void ReleaseMaterial()
	{
		using namespace PrismGradientRampPrivate;
		if (TextMaterial && UObjectInitialized())
		{
			TextMaterial->RemoveFromRoot();
		}
		TextMaterial = nullptr;
		bTriedTextMaterial = false;
		Ramps.Reset();
	}
}
