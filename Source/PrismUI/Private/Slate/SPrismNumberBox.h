#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "InputCoreTypes.h"
#include "Styling/SlateTypes.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class FActiveTimerHandle;
class SBorder;
class SBox;
class SEditableText;
class SPrismNumberButton;
class SPrismShape;
class STextBlock;
class UPrismTheme;
struct FPrismNumberBoxLook;

/** How far the player asks a number to move. */
enum class EPrismNumberStep : uint8
{
	Small,
	Large,
	/** To the limit on that side. */
	ToLimit
};

/** Moves the number; Direction is 1 or -1. Returns whether it moved. */
DECLARE_DELEGATE_RetVal_TwoParams(bool, FPrismOnNumberStep, int32 /*Direction*/, EPrismNumberStep);
DECLARE_DELEGATE_RetVal(FString, FPrismOnGetNumberEditText);
DECLARE_DELEGATE_OneParam(FPrismOnNumberTyped, const FString&);
DECLARE_DELEGATE_RetVal(bool, FPrismIsNumberAcceptPress);

/**
 * The Slate part of a Prism Number Box: the frame, the number, the field it is typed into and the two buttons. It knows
 * keys, clicks and time, and asks its owner to move or read the number.
 *
 * It is one stop for the focus. Left and right move the number, by a key, the stick or a button alike: once at once, and
 * while held again and again by this widget's own clock, so a keyboard, a gamepad and the mouse all go at the same pace.
 */
class SPrismNumberBox : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismNumberBox)
	{
	}
		SLATE_EVENT(FPrismOnNumberStep, OnStep)
		/** The player let go of what moved the number. */
		SLATE_EVENT(FSimpleDelegate, OnStepsDone)
		/** The text to start typing from: the number alone. */
		SLATE_EVENT(FPrismOnGetNumberEditText, OnGetEditText)
		/** What was typed, when it is kept. */
		SLATE_EVENT(FPrismOnNumberTyped, OnTyped)
		/** Whether the click at hand is the gamepad's accept, which CommonUI sends as one. */
		SLATE_EVENT(FPrismIsNumberAcceptPress, IsAcceptPress)
		/** Hover, focus or typing changed: the owner should apply the states again. */
		SLATE_EVENT(FSimpleDelegate, OnInteractionChanged)
	SLATE_END_ARGS()

	virtual ~SPrismNumberBox() override;
	void Construct(const FArguments& InArgs);

	/** Fonts, sizes and colours that do not depend on hover or focus. */
	void SetLook(const FPrismNumberBoxLook& Look, const UPrismTheme* Theme, bool bEnabled);
	/** The frame and the buttons in their present states. */
	void ApplyStates(const FPrismNumberBoxLook& Look, const UPrismTheme* Theme, EPrismWidgetState States, bool bAnimate);

	void SetValueText(const FText& InText);
	/** Room the number keeps, so the buttons do not move under the pointer. */
	void SetNumberWidth(float Width);
	/** A side with nothing left: its button fades. */
	void SetAtLimits(bool bAtMin, bool bAtMax);
	void SetShowButtons(bool bShow);
	/** Whether digits after the point can be typed. */
	void SetAllowDecimals(bool bAllow) { bAllowDecimals = bAllow; }
	/** Whether holding goes over to large steps. */
	void SetSpeedsUp(bool bInSpeedsUp) { bSpeedsUp = bInSpeedsUp; }

	/**
	 * Starts typing for that user, from the number, all of it selected, or from FirstCharacter. ReturnCause is the focus
	 * cause the box gets back when typing ends: Mouse keeps the focus ring hidden, Navigation shows it.
	 */
	void BeginEdit(int32 UserIndex, EFocusCause ReturnCause, TOptional<TCHAR> FirstCharacter = {});
	/** Ends typing; bKeep hands the text to the owner. */
	void EndEdit(bool bKeep);
	bool IsEditing() const { return bEditing; }

	/** Ends a held step, as letting go does. */
	void StopHold();
	bool IsHolding() const { return HoldDirection != 0; }
	/** Lets time pass for a held step. The active timer calls this; tests may call it directly. */
	void AdvanceHold(float DeltaTime);

	/** For tests and tools. */
	const TSharedPtr<SEditableText>& GetEditor() const { return Editor; }
	const TSharedPtr<STextBlock>& GetLabel() const { return Label; }
	const TSharedPtr<SPrismNumberButton>& GetButton(bool bPlus) const { return bPlus ? Plus : Minus; }
	const TSharedPtr<SPrismShape>& GetFrame() const { return Frame; }

	//~ SWidget
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual bool HasKeyboardFocus() const override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual void OnFocusLost(const FFocusEvent& InFocusEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyChar(const FGeometry& MyGeometry, const FCharacterEvent& InCharacterEvent) override;
	virtual FReply OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override;

private:
	/** A first step at once, and more of them for as long as it is held. HeldKey: what has to be let go; invalid for a button or the stick. */
	void StartHold(int32 Direction, FKey HeldKey);
	EActiveTimerReturnType HandleHoldTimer(double CurrentTime, float DeltaTime);
	void EndEditInternal(bool bKeep, bool bFocusBox);
	void HandleTextCommitted(const FText& Text, ETextCommit::Type CommitType);
	FReply HandleEditorKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent);
	bool IsTypedCharValid(TCHAR Character) const;
	void HandleButtonInteraction() { OnInteractionChanged.ExecuteIfBound(); }
	void HandleApplicationActivated(const bool bActive);

	FPrismOnNumberStep OnStep;
	FSimpleDelegate OnStepsDone;
	FPrismOnGetNumberEditText OnGetEditText;
	FPrismOnNumberTyped OnTyped;
	FPrismIsNumberAcceptPress IsAcceptPress;
	FSimpleDelegate OnInteractionChanged;

	TSharedPtr<SPrismShape> Frame;
	TSharedPtr<SPrismNumberButton> Minus;
	TSharedPtr<SPrismNumberButton> Plus;
	TSharedPtr<SBorder> NumberArea;
	TSharedPtr<SBox> NumberBox;
	TSharedPtr<STextBlock> Label;
	TSharedPtr<SEditableText> Editor;
	FTextBlockStyle EditorStyle;

	bool bAllowDecimals = false;
	bool bSpeedsUp = false;
	bool bEditing = false;
	int32 EditUserIndex = 0;
	EFocusCause EditReturnCause = EFocusCause::SetDirectly;

	/** 1 or -1 while something is held, else 0. */
	int32 HoldDirection = 0;
	FKey HoldKey;
	int32 HoldSteps = 0;
	float HoldWait = 0.f;
	TWeakPtr<FActiveTimerHandle> HoldTimer;
	/** Where the stick is pushed to since it was last at rest, also when that was before the focus came here. */
	int32 StickDirection = 0;

	FDelegateHandle ActivationHandle;
};
