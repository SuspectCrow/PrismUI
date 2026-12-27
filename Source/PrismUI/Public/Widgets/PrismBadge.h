#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismBadgeStyle.h"
#include "PrismBadge.generated.h"

class SBox;
class SPrismShape;
class STextBlock;
class UPrismTheme;

/**
 * A small mark on something that has news: how many (unread messages, new items) or just a dot. At 0 it is collapsed:
 * hidden, and its room and its slot's padding given up.
 *
 * It never takes clicks and never stretches, whatever its slot says. To put it on the corner of a button, place both in
 * an Overlay.
 */
UCLASS(meta = (DisplayName = "Prism Badge"))
class PRISMUI_API UPrismBadge : public UWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismBadge(const FObjectInitializer& ObjectInitializer);

	/** Sets how many there are. 0 hides the badge, the dot too. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Badge")
	void SetCount(int32 InCount);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Badge")
	int32 GetCount() const { return Count; }

	/** The largest number written out: above it the badge shows this number and a plus, such as 99+. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Badge")
	void SetMaxCount(int32 InMaxCount);

	/** On: a dot instead of the number. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Badge")
	void SetShowAsDot(bool bInShowAsDot);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Badge")
	void SetStyle(UPrismBadgeStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Badge")
	void SetLook(const FPrismBadgeLook& InLook);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	const FPrismBadgeLook& GetEffectiveLook() const;

	/** The Slate parts, while there are any. For tests. */
	TSharedPtr<SPrismShape> GetSlateShape() const { return MyShape; }
	TSharedPtr<STextBlock> GetSlateText() const { return MyText; }

	//~ UWidget
	virtual void SetVisibility(ESlateVisibility InVisibility) override;
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual UPrismTheme* GetThemeOverride() const override { return ThemeOverride; }
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Resolves the design with the current theme and hands it to Slate. */
	void ApplyLook();

	/** Writes the count, and shows or hides the badge. */
	void ApplyCount();

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismBadgeStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismBadgeLook Look;

	/** How many there are. 0 hides the badge in the game; the designer still shows it. A view model can bind to it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetCount", BlueprintSetter = "SetCount", Category = "Badge", meta = (ClampMin = "0"))
	int32 Count = 0;

	/** The largest number written out: above it the badge shows this number and a plus, such as 99+. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Badge", meta = (ClampMin = "1", EditCondition = "!bShowAsDot"))
	int32 MaxCount = 99;

	/** A dot instead of the number, for news that is not worth counting. Count still hides it at 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Badge")
	bool bShowAsDot = false;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

private:
	/** Holds the shape at its own size, whatever the slot gives. */
	TSharedPtr<SBox> MyBox;
	TSharedPtr<SPrismShape> MyShape;
	TSharedPtr<STextBlock> MyText;
	/** The widget's own Visibility, for when there is something to show. */
	EVisibility OwnVisibility = EVisibility::HitTestInvisible;
	FPrismThemeBinding ThemeBinding;
};
