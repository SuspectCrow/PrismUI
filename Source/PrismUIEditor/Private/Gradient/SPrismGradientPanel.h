#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FPrismFillEdit;
class FPrismGradientEditSession;
class FUICommandList;
class SPrismGradientLibrary;
class SPrismGradientStopList;
class SPrismSolidPage;
struct FPrismGradientView;

/**
 * The content of the fill window, and of the gradient window of a text or a preset. A fill first has its kinds: solid,
 * gradient, image, material. A gradient's pages, Custom: type, angle, the strip with the stops on it, and the stops as rows. Presets and
 * Tokens: gradients made before, to draw instead. It changes the gradient only through its session.
 */
class SPrismGradientPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismGradientPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientEditSession>& InSession);
	void OnStopsChanged();

	//~ Begin SWidget: the window is not an editor tab, so it answers Undo and Redo itself.
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	//~ End SWidget

private:
	enum EPage : int32
	{
		Custom,
		Presets,
		Tokens
	};

	void BindCommands();
	/** The keys act on the stops only while they are seen. */
	bool ShowsStops() const;
	TSharedRef<SWidget> MakePageTabs(const FPrismGradientEditSession& InSession);
	/** For a solid colour, an image or a material. */
	TSharedRef<SWidget> MakeFillPageTabs(TArray<FText> Names);
	TSharedRef<SWidget> MakeGradient(const TSharedRef<FPrismGradientEditSession>& InSession);
	TSharedRef<SWidget> MakeSolid();
	TSharedRef<SWidget> MakeMaterial();
	TSharedRef<SWidget> MakeFill(const TSharedRef<FPrismGradientEditSession>& InSession);
	TSharedRef<SWidget> MakeCustomPage(const TSharedRef<FPrismGradientEditSession>& InSession);
	TSharedRef<SWidget> MakeLibraryPage(bool bTokens);
	TSharedRef<SWidget> MakeStopsHeading();

	TSharedPtr<FPrismGradientView> View;
	/** Null for a gradient that is no fill's. */
	TSharedPtr<FPrismFillEdit> Fill;
	TSharedPtr<FUICommandList> Commands;
	TSharedPtr<FUICommandList> StopCommands;
	TSharedPtr<SPrismSolidPage> SolidPage;
	TSharedPtr<SPrismGradientStopList> StopList;
};
