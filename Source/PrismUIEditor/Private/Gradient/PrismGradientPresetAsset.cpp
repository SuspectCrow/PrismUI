#include "Gradient/PrismGradientPresetAsset.h"

#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "Engine/Texture2D.h"
#include "Gradient/PrismGradientEditSession.h"
#include "IDetailPropertyRow.h"
#include "PropertyHandle.h"
#include "Rendering/PrismGradientRamp.h"
#include "Rendering/PrismShapeDesc.h"
#include "Styles/PrismGradientPreset.h"
#include "ThumbnailRendering/ThumbnailManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismGradientPresetAsset)

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientPresetAssetPrivate
{
	/** Squares of the checkerboard across the thumbnail. */
	constexpr float CheckerDensity = 8.f;
	constexpr float PreviewMinWidth = 200.f;
	const FLinearColor AssetColor(FColor(156, 92, 255));
}

UPrismGradientPresetFactory::UPrismGradientPresetFactory()
{
	SupportedClass = UPrismGradientPreset::StaticClass();
	bCreateNew = true;
	bEditAfterNew = true;
}

UObject* UPrismGradientPresetFactory::FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	return NewObject<UPrismGradientPreset>(InParent, Class, Name, Flags | RF_Transactional);
}

FString UPrismGradientPresetFactory::GetDefaultNewAssetName() const
{
	return TEXT("UI_Gradient");
}

FText UPrismGradientPresetAssetDefinition::GetAssetDisplayName() const
{
	return LOCTEXT("PresetAssetName", "Prism Gradient Preset");
}

FLinearColor UPrismGradientPresetAssetDefinition::GetAssetColor() const
{
	return PrismGradientPresetAssetPrivate::AssetColor;
}

TSoftClassPtr<UObject> UPrismGradientPresetAssetDefinition::GetAssetClass() const
{
	return UPrismGradientPreset::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UPrismGradientPresetAssetDefinition::GetAssetCategories() const
{
	static const TArray<FAssetCategoryPath> Categories = { FAssetCategoryPath(LOCTEXT("PrismUICategory", "Prism UI")) };
	return Categories;
}

void UPrismGradientPresetThumbnailRenderer::Draw(UObject* Object, int32 X, int32 Y, uint32 Width, uint32 Height, FRenderTarget* Target, FCanvas* Canvas, bool bAdditionalViewFamily)
{
	using namespace PrismGradientPresetAssetPrivate;
	UPrismGradientPreset* Preset = Cast<UPrismGradientPreset>(Object);
	if (!Preset || !Canvas)
	{
		return;
	}
	if (const UTexture2D* Checker = UThumbnailManager::Get().CheckerboardTexture)
	{
		Canvas->DrawTile(X, Y, Width, Height, 0.f, 0.f, CheckerDensity, CheckerDensity, FLinearColor::White, Checker->GetResource(), true);
	}

	FPrismGradient Gradient;
	Gradient.Preset = Preset;
	FPrismPaint Paint;
	if (!Gradient.Resolve(FPrismThemeRegistry::GetDefaultTheme(), Paint))
	{
		return;
	}
	// The ramp the text gradient draws with: texel centres hold the ends, so the UVs start and end half a texel in.
	const UTexture2D* Ramp = PrismGradientRamp::FindOrMake(Paint);
	if (!Ramp || !Ramp->GetResource())
	{
		return;
	}
	const float HalfTexel = 0.5f / PrismGradientRamp::Width;
	FCanvasTileItem Tile(FVector2D(X, Y), Ramp->GetResource(), FVector2D(Width, Height), FVector2D(HalfTexel, 0.f), FVector2D(1.f - HalfTexel, 1.f), FLinearColor::White);
	Tile.BlendMode = SE_BLEND_Translucent;
	Tile.Draw(Canvas);
}

TSharedRef<IDetailCustomization> FPrismGradientPresetCustomization::MakeInstance()
{
	return MakeShared<FPrismGradientPresetCustomization>();
}

void FPrismGradientPresetCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	const TSharedRef<IPropertyHandle> Stops = DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UPrismGradientPreset, Stops));
	const TSharedRef<IPropertyHandle> Blend = DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UPrismGradientPreset, bBlendLikeFigma));
	if (!Stops->IsValidHandle())
	{
		return;
	}
	Session = MakeShared<FPrismGradientEditSession>(Stops, Blend);
	Session->Attach();
	// Paste, reset to default and Blend like Figma change what the strip shows.
	const FSimpleDelegate Refresh = FSimpleDelegate::CreateSP(Session.ToSharedRef(), &FPrismGradientEditSession::Refresh);
	Stops->SetOnPropertyValueChanged(Refresh);
	Stops->SetOnChildPropertyValueChanged(Refresh);
	Blend->SetOnPropertyValueChanged(Refresh);

	DetailBuilder.EditDefaultProperty(Stops)->CustomWidget()
	.NameContent()
	[
		Stops->CreatePropertyNameWidget()
	]
	.ValueContent()
	.MinDesiredWidth(PrismGradientPresetAssetPrivate::PreviewMinWidth)
	[
		Session->MakePreviewRow()
	];
}

#undef LOCTEXT_NAMESPACE
