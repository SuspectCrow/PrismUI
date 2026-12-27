#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "PrismIcon.generated.h"

class SPrismIcon;

/**
 * An icon of the theme, by its name in the theme's Icons list: change the theme and the icon follows.
 *
 * It takes the colour of the content it sits in, as Prism Text's Inherit does, so in a Prism Button it has the label's
 * colour in every state. A name the theme does not have shows a grey checkerboard and writes a warning.
 */
UCLASS(meta = (DisplayName = "Prism Icon"))
class PRISMUI_API UPrismIcon : public UWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismIcon(const FObjectInitializer& ObjectInitializer);

	/** Shows an icon of the theme. None shows nothing and takes no room. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Icon")
	void SetIcon(FName InIcon);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Icon")
	FName GetIcon() const { return Icon; }

	/**
	 * Shows a texture or a User Interface material that is not in the theme, such as a key's icon, in place of Icon.
	 * Null returns to Icon.
	 */
	void SetAsset(UObject* InAsset);
	UObject* GetAsset() const { return Asset; }

	/** The icon's height, in pixels at 100% scale: a number token (Icon.Md) or a value. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Icon")
	void SetSize(const FPrismScalar& InSize);

	/** Gives the icon a colour of its own, multiplied with the icon's colours, instead of the content's. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Icon")
	void SetColor(const FPrismColor& InColor);

	/** On: the icon takes the colour of the content it sits in. Off: Color. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Icon")
	void SetUseContentColor(bool bInUseContentColor);

	/** For tests and tools. */
	TSharedPtr<SPrismIcon> GetSlateIcon() const { return MyIcon; }

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Finds the icon, its size and its colour in the current theme and hands them to Slate. */
	void ApplyIcon();

	/**
	 * An icon of the theme (its Icons list). None shows nothing in the game, a checkerboard in the designer.
	 * The names offered here, and what the designer draws, come from Project Settings > Prism UI > Default Theme.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName Icon;

	/** The icon's height, in pixels at 100% scale. The width follows a texture's aspect; a material is square. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FPrismScalar Size = FPrismScalar(FName(TEXT("Icon.Md")), 20.f);

	/** On: the icon takes the colour of the content it sits in, such as a button's text colour in each state. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	bool bUseContentColor = true;

	/** Multiplied with the icon's own colours. White keeps them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "!bUseContentColor"))
	FPrismColor Color;

private:
	UPROPERTY(Transient)
	TObjectPtr<UObject> Asset;

	/** The last mistake written to the log, so a theme change does not repeat it. */
	FString ReportedProblem;

	TSharedPtr<SPrismIcon> MyIcon;
	FPrismThemeBinding ThemeBinding;
};
