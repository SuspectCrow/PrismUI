#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FPrismFillEdit;
class FPrismMaterialEdit;
class SVerticalBox;
class UMaterialInterface;
struct FPrismMaterialParameter;

/**
 * The material of a fill in its window: which one, its own settings by the groups its author gave them, and how it lies on
 * the shape. A setting belongs to the material asset, so a shared one says so and offers a copy.
 */
class SPrismMaterialPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismMaterialPage) {}
		/** Opens the gallery. */
		SLATE_EVENT(FSimpleDelegate, OnPick)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismFillEdit>& InFill);
	/** The rows are of one material: another one, picked or by an undo, gets new ones. */
	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaTime) override;

private:
	void Update();
	TSharedRef<SWidget> MakeHeader();
	TSharedRef<SWidget> MakeNote();
	FText GetNote() const;
	TSharedRef<SWidget> MakeParameter(const FPrismMaterialParameter& Parameter) const;
	TSharedRef<SWidget> MakeNumber(const FPrismMaterialParameter& Parameter) const;
	TSharedRef<SWidget> MakeColor(const FPrismMaterialParameter& Parameter) const;
	void OnMakeOwnCopy();

	TSharedPtr<FPrismFillEdit> Fill;
	TSharedPtr<FPrismMaterialEdit> Edit;
	FSimpleDelegate OnPick;
	TWeakObjectPtr<UMaterialInterface> Shown;
	bool bShared = false;
	TSharedPtr<SVerticalBox> Settings;
};
