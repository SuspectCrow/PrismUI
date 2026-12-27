#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FPrismGradientEditSession;

/** The top of the gradient window while a preset or the theme gives the colours: which one, Open Preset and Detach. */
class SPrismGradientSource : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismGradientSource) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientEditSession>& InSession);

private:
	EVisibility GetSourceVisibility() const;
	FText GetSourceText() const;
	FReply OnOpenPreset() const;
	FReply OnDetach() const;

	TWeakPtr<FPrismGradientEditSession> Session;
};

/**
 * The bottom of the gradient window: Save as Preset, which makes a preset asset of the gradient's own colours and uses
 * it, and Bake to Texture, which draws the gradient as it is drawn into a new texture of the size picked.
 */
class SPrismGradientFooter : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismGradientFooter) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientEditSession>& InSession);

private:
	EVisibility GetSaveVisibility() const;
	bool CanBake() const;
	FReply OnSaveAsPreset() const;
	TSharedRef<SWidget> MakeBakeMenu() const;

	TWeakPtr<FPrismGradientEditSession> Session;
};
