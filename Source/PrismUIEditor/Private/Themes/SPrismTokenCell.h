#pragma once

#include "Animation/CurveSequence.h"
#include "CoreMinimal.h"
#include "Themes/PrismThemeTokens.h"
#include "Tokens/PrismTokenKind.h"
#include "Widgets/SCompoundWidget.h"

class FDeferredCleanupSlateBrush;
class FPrismGradientModel;
class FPrismTokenEditorModel;
class SComboButton;

/**
 * A token in one theme: its value to edit in place. While the theme has it from its parent the cell says so instead of
 * repeating the value; a click makes it the theme's own, the arrow gives it back. Shift with the right button copies the
 * value and Shift with the left one pastes it, as on a row of the Details panel.
 */
class SPrismTokenCell : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismTokenCell) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismTokenEditorModel>& InModel, UPrismTheme& InTheme, FName InToken);

	EPrismTokenSource GetSource() const { return Source; }

	/** Writes the value the theme has now, its parent's or an alias's, into the theme itself. */
	void Override();

	/** The asset the theme has for the token, its own or its parent's. Empty for a kind that holds none. */
	FSoftObjectPath GetAsset() const;
	void OpenAsset() const;
	void BrowseToAsset() const;

	//~ Begin SWidget
	virtual FReply OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& Elements, int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override;
	//~ End SWidget

private:
	enum class EContent : uint8
	{
		None,
		Missing,
		/** The parent's, in a theme that can be edited. */
		Inherited,
		Alias,
		Value
	};

	/** After a change of any theme. The controls stay unless they are of another sort: one of them can be in the middle of a drag. */
	void Refresh();
	TSharedRef<SWidget> MakeContent();
	TSharedRef<SWidget> MakeValue();
	TSharedRef<SWidget> MakeInherited();
	FReply OnInheritedClicked();
	/** Whose value it is and what it is. */
	FText GetInheritedTooltip() const;
	TSharedRef<SWidget> MakePicture();
	TSharedRef<SWidget> MakeColor();
	TSharedRef<SWidget> MakeNumber();
	TSharedRef<SWidget> MakeAsset();
	/** Under the mouse, for a parent's asset too: they lead to it and change nothing here. */
	TSharedRef<SWidget> MakeAssetButtons();
	TSharedRef<SWidget> MakeStruct();
	/** A button that asks for the token to follow. */
	TSharedRef<SComboButton> MakeAliasButton(const TSharedRef<SWidget>& Content, const FText& Tooltip, bool bDetach);
	TSharedRef<FPrismThemeTokenEdit> MakeEdit() const;
	void GiveBack();
	/** The value of the first other column that has one, for a theme that lacks the token. */
	void AddHere();
	bool IsActive() const;

	TSharedPtr<FPrismTokenEditorModel> Model;
	/** The kind is fixed: the table of the window makes new cells for another. */
	const FPrismTokenTable* Table = nullptr;
	TWeakObjectPtr<UPrismTheme> Theme;
	FName Token;
	EPrismTokenSource Source = EPrismTokenSource::Missing;
	EContent Content = EContent::None;
	bool bHasParentValue = false;
	/** A parent's column shows its values and changes nothing. */
	bool bReadOnly = false;
	FPrismTokenPreview Preview;
	/** The mouse button pressed with Shift, until it is let go. */
	FKey Pressed;
	/** Lights the cell up after a copy and a paste. */
	FCurveSequence Pulse;
	/** For an icon, its picture; for a gradient, its colours. */
	TSharedPtr<FDeferredCleanupSlateBrush> Picture;
	FSoftObjectPath PicturePath;
	TSharedPtr<FPrismGradientModel> Gradient;
	TWeakPtr<SComboButton> AliasButton;
};
