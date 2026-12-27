#pragma once

#include "CoreMinimal.h"
#include "AssetDefinitionDefault.h"
#include "Factories/Factory.h"
#include "IDetailCustomization.h"
#include "ThumbnailRendering/DefaultSizedThumbnailRenderer.h"
#include "PrismGradientPresetAsset.generated.h"

class FPrismGradientEditSession;

/** Makes Prism Gradient Presets from the Content Browser's Add menu (Prism UI) and from "Save as Preset" in the gradient window. */
UCLASS(hidecategories = Object)
class UPrismGradientPresetFactory : public UFactory
{
	GENERATED_BODY()

public:
	UPrismGradientPresetFactory();

	virtual UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn) override;
	virtual FString GetDefaultNewAssetName() const override;
};

/** How the Content Browser lists a Prism Gradient Preset: its name, colour and the Prism UI category of the Add menu. */
UCLASS()
class UPrismGradientPresetAssetDefinition : public UAssetDefinitionDefault
{
	GENERATED_BODY()

public:
	virtual FText GetAssetDisplayName() const override;
	virtual FLinearColor GetAssetColor() const override;
	virtual TSoftClassPtr<UObject> GetAssetClass() const override;
	virtual TConstArrayView<FAssetCategoryPath> GetAssetCategories() const override;
};

/** The preset's thumbnail: its colours left to right, over a checkerboard that shows their opacity. Colour tokens take the default theme. */
UCLASS()
class UPrismGradientPresetThumbnailRenderer : public UDefaultSizedThumbnailRenderer
{
	GENERATED_BODY()

public:
	virtual void Draw(UObject* Object, int32 X, int32 Y, uint32 Width, uint32 Height, FRenderTarget* Target, FCanvas* Canvas, bool bAdditionalViewFamily) override;
};

/** The preset's Details: its stops as the gradient strip, which opens the gradient window, as on a fill. */
class FPrismGradientPresetCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;

private:
	TSharedPtr<FPrismGradientEditSession> Session;
};
