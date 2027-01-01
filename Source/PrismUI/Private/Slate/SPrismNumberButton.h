#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Core/PrismEnums.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

class SPrismShape;
class UPrismTheme;
struct FPrismInteractiveLook;

/** A "-" or a "+", in the colour of the content around it. */
class SPrismNumberSign : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismNumberSign)
		: _IsPlus(false)
	{
	}
		SLATE_ARGUMENT(bool, IsPlus)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetSizes(float InSize, float InThickness);

	//~ SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	bool bPlus = false;
	float Size = 0.f;
	float Thickness = 0.f;
	FSlateColorBrush FillBrush = FSlateColorBrush(FLinearColor::White);
};

/**
 * The "-" or "+" of a Prism Number Box: a button that says when it is pressed and when it is let go. It never takes the
 * focus; the box gets it.
 */
class SPrismNumberButton : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismNumberButton)
		: _IsPlus(false)
	{
	}
		SLATE_ARGUMENT(bool, IsPlus)
		/** What the focus goes to when it is pressed. */
		SLATE_ARGUMENT(TWeakPtr<SWidget>, FocusTarget)
		SLATE_EVENT(FSimpleDelegate, OnPressed)
		SLATE_EVENT(FSimpleDelegate, OnReleased)
		/** Hovered or pressed changed: the owner should apply the look again. */
		SLATE_EVENT(FSimpleDelegate, OnInteractionChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetSizes(float Size, float SignSize, float SignThickness);
	void ApplyLook(const FPrismInteractiveLook& Look, const UPrismTheme* Theme, bool bBoxEnabled, bool bAnimate);

	/**
	 * Nothing left on this side. Shown as disabled, but the widget stays enabled: Slate would not tell a disabled one that
	 * the press that brought it here has ended.
	 */
	void SetAtLimit(bool bInAtLimit) { bAtLimit = bInAtLimit; }
	bool IsAtLimit() const { return bAtLimit; }
	EPrismWidgetState GetStates(bool bBoxEnabled) const;

	//~ SWidget
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override;

private:
	void Release();

	TSharedPtr<SPrismShape> Shape;
	TSharedPtr<SPrismNumberSign> Sign;
	TWeakPtr<SWidget> FocusTarget;
	FSimpleDelegate OnPressed;
	FSimpleDelegate OnReleased;
	FSimpleDelegate OnInteractionChanged;
	bool bPressed = false;
	bool bAtLimit = false;
};
