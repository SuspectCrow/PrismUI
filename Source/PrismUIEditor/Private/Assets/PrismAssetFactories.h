#pragma once

#include "CoreMinimal.h"
#include "PrismAssetFactory.h"
#include "Templates/SubclassOf.h"
#include "PrismAssetFactories.generated.h"

class UPrismStyleAsset;

/** One for each kind of Prism asset: the engine lists factory classes, so one class cannot stand for several kinds. */
UCLASS()
class UPrismThemeFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismThemeFactory();
};

UCLASS()
class UPrismKeyGlyphsFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismKeyGlyphsFactory();
};

/** Any style: asks for its class first. The way to a style class of the project, which has no factory of its own. */
UCLASS()
class UPrismStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismStyleFactory();

	/** What the list of classes offers. */
	static bool CanMake(const UClass& Class);

	//~ Begin UFactory
	virtual bool ConfigureProperties() override;
	virtual UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn) override;
	virtual FString GetDefaultNewAssetName() const override;
	virtual FText GetDisplayName() const override;
	/** Beside the theme, not among the styles that have a line of their own. */
	virtual TArray<FAssetCategoryPath> GetAssetMenuPathsForCategory(FName InCategory) const override;
	//~ End UFactory

	/** The chosen class. */
	UPROPERTY()
	TSubclassOf<UPrismStyleAsset> StyleClass;
};

UCLASS()
class UPrismBadgeStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismBadgeStyleFactory();
};

UCLASS()
class UPrismDialogStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismDialogStyleFactory();
};

UCLASS()
class UPrismKeyHintStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismKeyHintStyleFactory();
};

UCLASS()
class UPrismKeySelectorStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismKeySelectorStyleFactory();
};

UCLASS()
class UPrismLayeredBarStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismLayeredBarStyleFactory();
};

UCLASS()
class UPrismMenuStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismMenuStyleFactory();
};

UCLASS()
class UPrismProgressBarStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismProgressBarStyleFactory();
};

UCLASS()
class UPrismScrollStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismScrollStyleFactory();
};

UCLASS()
class UPrismSectionStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismSectionStyleFactory();
};

UCLASS()
class UPrismSelectStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismSelectStyleFactory();
};

UCLASS()
class UPrismSkeletonStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismSkeletonStyleFactory();
};

UCLASS()
class UPrismSpinnerStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismSpinnerStyleFactory();
};

UCLASS()
class UPrismStepperStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismStepperStyleFactory();
};

UCLASS()
class UPrismTextInputStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismTextInputStyleFactory();
};

UCLASS()
class UPrismTextStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismTextStyleFactory();
};

UCLASS()
class UPrismToastStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismToastStyleFactory();
};

UCLASS()
class UPrismToggleStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismToggleStyleFactory();
};

UCLASS()
class UPrismTooltipStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismTooltipStyleFactory();
};

UCLASS()
class UPrismShapeStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismShapeStyleFactory();
};

UCLASS()
class UPrismInteractiveStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismInteractiveStyleFactory();
};

UCLASS()
class UPrismButtonStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismButtonStyleFactory();
};

UCLASS()
class UPrismCarouselStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismCarouselStyleFactory();
};

UCLASS()
class UPrismDragStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismDragStyleFactory();
};

UCLASS()
class UPrismNumberBoxStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismNumberBoxStyleFactory();
};

UCLASS()
class UPrismSliderStyleFactory : public UPrismAssetFactory
{
	GENERATED_BODY()

public:
	UPrismSliderStyleFactory();
};
