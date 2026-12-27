#pragma once

#include "CoreMinimal.h"
#include "Components/ContentWidget.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismSkeletonStyle.h"
#include "PrismSkeleton.generated.h"

class SPrismSkeleton;
class UPrismTheme;

/**
 * A grey block that stands in for content still on its way: a skeleton screen.
 *
 * Wrap a real widget in it (right-click > Wrap With > Prism Skeleton): while active, the block takes that widget's
 * place and size, and the widget is hidden without losing its layout, so it cannot be clicked or focused. Without a
 * child it is a block of Min Size, for lines that have no widget of their own yet.
 *
 * Turn one on with Set Active, or every skeleton inside a screen at once with Set Skeletons Active.
 */
UCLASS(meta = (DisplayName = "Prism Skeleton"))
class PRISMUI_API UPrismSkeleton : public UContentWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismSkeleton(const FObjectInitializer& ObjectInitializer);

	/** Shows the block in place of the content (true) or the content again (false). */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Skeleton")
	void SetActive(bool bInActive);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Skeleton")
	bool IsActive() const { return bActive; }

	/**
	 * Turns on or off every Prism Skeleton inside Root: its children, theirs, and the widgets of user widgets placed in
	 * it. Root itself counts if it is one. Rows a List View makes are not searched: give each row's Blueprint its own
	 * call. Called from a widget's graph, Root defaults to that widget.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Skeleton", meta = (DefaultToSelf = "Root"))
	static void SetSkeletonsActive(UWidget* Root, bool bInActive);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Skeleton")
	void SetShape(EPrismSkeletonShape InShape);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Skeleton")
	void SetMinSize(FVector2D InMinSize);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Skeleton")
	void SetStyle(UPrismSkeletonStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Skeleton")
	void SetLook(const FPrismSkeletonLook& InLook);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	const FPrismSkeletonLook& GetEffectiveLook() const;
	TSharedPtr<SPrismSkeleton> GetSlateSkeleton() const { return MySkeleton; }

	//~ UWidget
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

	//~ UPanelWidget
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;

	/** Resolves the look with the current theme and hands it to Slate. */
	void ApplyLook();

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismSkeletonStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismSkeletonLook Look;

	/**
	 * Rounded for text, buttons and pictures; Circle for avatars: the largest circle that fits, in the middle. Per
	 * block, so one style serves both.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EPrismSkeletonShape Shape = EPrismSkeletonShape::Rounded;

	/**
	 * Without a child, the block's size. With one, it is used only on an axis where the child has no size of its own,
	 * so an empty text (no width yet) is not a sliver while a picture keeps its own shape.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	FVector2D MinSize = FVector2D(120.0, 14.0);

	/** Shows the block in place of the content. Tick it in the designer to see the skeleton without running. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bActive = false;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	TSharedPtr<SPrismSkeleton> MySkeleton;
	FPrismThemeBinding ThemeBinding;
};
