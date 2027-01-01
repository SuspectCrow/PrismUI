#include "Slate/SPrismNumberBox.h"

#include "Brushes/SlateColorBrush.h"
#include "Core/PrismNumberText.h"
#include "Core/PrismTheme.h"
#include "Framework/Application/NavigationConfig.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SPrismNumberButton.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismNumberBoxStyle.h"
#include "Styling/CoreStyle.h"
#include "Styling/StyleDefaults.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace PrismNumberBoxPrivate
{
	/** Seconds something has to be held before the number goes on by itself: a press meant as one step stays one. */
	constexpr float HoldDelay = 0.4f;
	/** Seconds between two steps then, and between two large ones, which are slower to follow with the eye. */
	constexpr float HoldInterval = 0.07f;
	constexpr float LargeHoldInterval = 0.13f;
	/** Steps before holding goes over to large ones. */
	constexpr int32 StepsBeforeLarge = 10;
	/** A frame that took longer than this counts as this long: a hitch must not throw the number far ahead. */
	constexpr float MaxFrameTime = 0.1f;

	constexpr int32 FallbackFontSize = 12;

	int32 GetSide(EUINavigation Direction)
	{
		return Direction == EUINavigation::Right ? 1 : Direction == EUINavigation::Left ? -1 : 0;
	}
}

SPrismNumberBox::~SPrismNumberBox()
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(ActivationHandle);
	}
}

void SPrismNumberBox::Construct(const FArguments& InArgs)
{
	OnStep = InArgs._OnStep;
	OnStepsDone = InArgs._OnStepsDone;
	OnGetEditText = InArgs._OnGetEditText;
	OnTyped = InArgs._OnTyped;
	IsAcceptPress = InArgs._IsAcceptPress;
	OnInteractionChanged = InArgs._OnInteractionChanged;
	SetCanTick(false);

	EditorStyle = FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText");
	// A plain box, so the selection is exactly the selection colour.
	EditorStyle.HighlightShape = FSlateColorBrush(FLinearColor::White);

	const auto MakeButton = [this](TSharedPtr<SPrismNumberButton>& OutButton, int32 Direction)
	{
		return SAssignNew(OutButton, SPrismNumberButton)
			.IsPlus(Direction > 0)
			.FocusTarget(SharedThis(this))
			.OnPressed(FSimpleDelegate::CreateSP(this, &SPrismNumberBox::StartHold, Direction, FKey()))
			.OnReleased(this, &SPrismNumberBox::StopHold)
			.OnInteractionChanged(this, &SPrismNumberBox::HandleButtonInteraction);
	};
	ChildSlot
	[
		SAssignNew(Frame, SPrismShape)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				MakeButton(Minus, -1)
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				// No image: this border hands the caret its colour (the engine draws it in the foreground colour).
				SAssignNew(NumberArea, SBorder)
				.BorderImage(FStyleDefaults::GetNoBrush())
				[
					SAssignNew(NumberBox, SBox)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SAssignNew(Label, STextBlock)
							.Justification(ETextJustify::Center)
						]
						+ SOverlay::Slot()
						[
							SAssignNew(Editor, SEditableText)
							.Visibility(EVisibility::Collapsed)
							.Justification(ETextJustify::Center)
							// Focus goes back to the box on Enter; clearing it would also end the edit a second time.
							.ClearKeyboardFocusOnCommit(false)
							.RevertTextOnEscape(false)
							.VirtualKeyboardType(EKeyboardType::Keyboard_Number)
							.OnIsTypedCharValid(this, &SPrismNumberBox::IsTypedCharValid)
							.OnTextCommitted(this, &SPrismNumberBox::HandleTextCommitted)
							.OnKeyDownHandler(this, &SPrismNumberBox::HandleEditorKeyDown)
						]
					]
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				MakeButton(Plus, 1)
			]
		]
	];
	ActivationHandle = FSlateApplication::Get().OnApplicationActivationStateChanged().AddSP(this, &SPrismNumberBox::HandleApplicationActivated);
}

//~ Look

void SPrismNumberBox::SetLook(const FPrismNumberBoxLook& Look, const UPrismTheme* Theme, bool bEnabled)
{
	FPrismResolvedTypography Typography;
	if (!Theme->ResolveTypography(Look.Typography, Typography))
	{
		Typography.Font = FCoreStyle::GetDefaultFontStyle("Regular", PrismNumberBoxPrivate::FallbackFontSize);
	}
	const FLinearColor TextColor = (bEnabled ? Look.TextColor : Look.DisabledTextColor).Resolve(Theme);
	Label->SetFont(Typography.Font);
	Label->SetColorAndOpacity(TextColor);
	EditorStyle.Font = Typography.Font;
	EditorStyle.ColorAndOpacity = FSlateColor(TextColor);
	EditorStyle.SelectedBackgroundColor = FSlateColor(Look.SelectionColor.Resolve(Theme));
	Editor->SetTextBlockStyle(&EditorStyle);
	NumberArea->SetForegroundColor(FSlateColor(Look.CaretColor.Resolve(Theme)));

	NumberArea->SetPadding(FMargin(FMath::Max(Look.NumberSpacing.Resolve(Theme), 0.f), 0.f));
	FPrismSizeConstraints Constraints;
	Constraints.bOverrideMinHeight = Constraints.bOverrideMinWidth = true;
	Constraints.MinHeight = FMath::Max(Look.MinHeight.Resolve(Theme), 0.f);
	Constraints.MinWidth = Look.MinWidth;
	Frame->SetSizeConstraints(Constraints);
	Frame->SetPadding(Look.PaddingTokens.Resolve(Theme, Look.Padding));
	for (const TSharedPtr<SPrismNumberButton>& Each : { Minus, Plus })
	{
		Each->SetSizes(Look.ButtonSize, Look.SignSize, Look.SignThickness);
	}
}

void SPrismNumberBox::ApplyStates(const FPrismNumberBoxLook& Look, const UPrismTheme* Theme, EPrismWidgetState States, bool bAnimate)
{
	FPrismVisualState Target;
	Look.Frame.Resolve(States, Theme, Target);
	FPrismResolvedTransition Transition;
	if (bAnimate)
	{
		Look.Frame.Transition.Resolve(Theme, Transition);
	}
	Frame->TransitionTo(Target, Transition);
	const bool bEnabled = !EnumHasAnyFlags(States, EPrismWidgetState::Disabled);
	for (const TSharedPtr<SPrismNumberButton>& Each : { Minus, Plus })
	{
		Each->ApplyLook(Look.Button, Theme, bEnabled, bAnimate);
	}
}

void SPrismNumberBox::SetValueText(const FText& InText)
{
	Label->SetText(InText);
}

void SPrismNumberBox::SetNumberWidth(float Width)
{
	NumberBox->SetMinDesiredWidth(Width);
}

void SPrismNumberBox::SetAtLimits(bool bAtMin, bool bAtMax)
{
	const bool bChanged = Minus->IsAtLimit() != bAtMin || Plus->IsAtLimit() != bAtMax;
	Minus->SetAtLimit(bAtMin);
	Plus->SetAtLimit(bAtMax);
	if (bChanged)
	{
		OnInteractionChanged.ExecuteIfBound();
	}
}

void SPrismNumberBox::SetShowButtons(bool bShow)
{
	const EVisibility ButtonVisibility = bShow ? EVisibility::Visible : EVisibility::Collapsed;
	Minus->SetVisibility(ButtonVisibility);
	Plus->SetVisibility(ButtonVisibility);
}

//~ Typing

bool SPrismNumberBox::IsTypedCharValid(TCHAR Character) const
{
	return PrismNumberText::IsTypedCharValid(Character, bAllowDecimals);
}

void SPrismNumberBox::BeginEdit(int32 UserIndex, EFocusCause ReturnCause, TOptional<TCHAR> FirstCharacter)
{
	if (bEditing || !IsEnabled())
	{
		return;
	}
	StopHold();
	bEditing = true;
	EditUserIndex = UserIndex;
	EditReturnCause = ReturnCause;
	Editor->SetText(FText::FromString(FirstCharacter.IsSet() ? FString::Chr(FirstCharacter.GetValue()) : OnGetEditText.IsBound() ? OnGetEditText.Execute() : FString()));
	Label->SetVisibility(EVisibility::Collapsed);
	Editor->SetVisibility(EVisibility::Visible);
	FSlateApplication::Get().SetUserFocus(UserIndex, Editor, EFocusCause::SetDirectly);
	if (FirstCharacter.IsSet())
	{
		Editor->GoTo(ETextLocation::EndOfDocument);
	}
	else
	{
		Editor->SelectAllText();
	}
	OnInteractionChanged.ExecuteIfBound();
}

void SPrismNumberBox::EndEdit(bool bKeep)
{
	EndEditInternal(bKeep, /*bFocusBox*/ true);
}

void SPrismNumberBox::EndEditInternal(bool bKeep, bool bFocusBox)
{
	if (!bEditing)
	{
		return;
	}
	// First, so the focus change below, which commits the field again, finds the edit over.
	bEditing = false;
	const FString Text = Editor->GetText().ToString();
	if (bFocusBox)
	{
		FSlateApplication::Get().SetUserFocus(EditUserIndex, SharedThis(this), EditReturnCause);
	}
	Editor->SetVisibility(EVisibility::Collapsed);
	Label->SetVisibility(EVisibility::Visible);
	if (bKeep)
	{
		OnTyped.ExecuteIfBound(Text);
	}
	OnInteractionChanged.ExecuteIfBound();
}

void SPrismNumberBox::HandleTextCommitted(const FText& Text, ETextCommit::Type CommitType)
{
	// Focus that went elsewhere keeps what was typed, and stays where the player put it.
	EndEditInternal(/*bKeep*/ CommitType != ETextCommit::OnCleared, /*bFocusBox*/ CommitType == ETextCommit::OnEnter || CommitType == ETextCommit::OnCleared);
}

FReply SPrismNumberBox::HandleEditorKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	// Before the text field: it would spend the first Escape on clearing the selection. Taken here, Escape also never
	// reaches the screen's Back.
	if (KeyEvent.GetKey() == EKeys::Escape)
	{
		EndEdit(/*bKeep*/ false);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

//~ Steps

void SPrismNumberBox::StartHold(int32 Direction, FKey HeldKey)
{
	// A button pressed while typing: what was typed counts first.
	EndEditInternal(/*bKeep*/ true, /*bFocusBox*/ true);
	StopHold();
	HoldDirection = Direction;
	HoldKey = HeldKey;
	HoldSteps = 1;
	HoldWait = PrismNumberBoxPrivate::HoldDelay;
	// The step may make the game take the focus away, which ends the hold.
	if (OnStep.IsBound() && OnStep.Execute(Direction, EPrismNumberStep::Small) && IsHolding())
	{
		HoldTimer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismNumberBox::HandleHoldTimer));
	}
}

void SPrismNumberBox::StopHold()
{
	if (const TSharedPtr<FActiveTimerHandle> Timer = HoldTimer.Pin())
	{
		UnRegisterActiveTimer(Timer.ToSharedRef());
	}
	HoldTimer.Reset();
	if (IsHolding())
	{
		HoldDirection = 0;
		HoldKey = FKey();
		OnStepsDone.ExecuteIfBound();
	}
}

void SPrismNumberBox::AdvanceHold(float DeltaTime)
{
	using namespace PrismNumberBoxPrivate;
	HoldWait -= FMath::Min(DeltaTime, MaxFrameTime);
	while (IsHolding() && HoldWait <= 0.f)
	{
		const bool bLarge = bSpeedsUp && HoldSteps >= StepsBeforeLarge;
		if (!OnStep.Execute(HoldDirection, bLarge ? EPrismNumberStep::Large : EPrismNumberStep::Small))
		{
			// The limit. It is still held, so letting go is what ends it.
			HoldWait = 0.f;
			HoldTimer.Reset();
			return;
		}
		++HoldSteps;
		HoldWait += bLarge ? LargeHoldInterval : HoldInterval;
	}
}

EActiveTimerReturnType SPrismNumberBox::HandleHoldTimer(double CurrentTime, float DeltaTime)
{
	AdvanceHold(DeltaTime);
	return HoldTimer.IsValid() ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
}

void SPrismNumberBox::HandleApplicationActivated(const bool bActive)
{
	// Letting go of a key in another program is never told.
	if (!bActive)
	{
		StopHold();
	}
}

//~ Input

bool SPrismNumberBox::HasKeyboardFocus() const
{
	return SCompoundWidget::HasKeyboardFocus() || (bEditing && Editor->HasKeyboardFocus());
}

FReply SPrismNumberBox::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	OnInteractionChanged.ExecuteIfBound();
	return SCompoundWidget::OnFocusReceived(MyGeometry, InFocusEvent);
}

void SPrismNumberBox::OnFocusLost(const FFocusEvent& InFocusEvent)
{
	SCompoundWidget::OnFocusLost(InFocusEvent);
	StickDirection = 0;
	StopHold();
	OnInteractionChanged.ExecuteIfBound();
}

FReply SPrismNumberBox::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Pressed = InKeyEvent.GetKey();
	const int32 Side = PrismNumberBoxPrivate::GetSide(FSlateApplication::Get().GetNavigationDirectionFromKey(InKeyEvent));
	if (bEditing)
	{
		// Only what the text field leaves alone comes here. The end of the text is no way out to the side; up and down are.
		return Side != 0 ? FReply::Handled() : SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
	}
	if (Side != 0)
	{
		// A repeat is counted by this widget's own clock, or is of a key held down since before the focus came here.
		if (!InKeyEvent.IsRepeat())
		{
			StartHold(Side, Pressed);
		}
		return FReply::Handled();
	}
	if (Pressed == EKeys::Enter && !InKeyEvent.IsRepeat())
	{
		BeginEdit(InKeyEvent.GetUserIndex(), EFocusCause::Navigation);
		return FReply::Handled();
	}
	const bool bPage = Pressed == EKeys::PageUp || Pressed == EKeys::PageDown;
	if (bPage || Pressed == EKeys::Home || Pressed == EKeys::End)
	{
		const int32 Direction = Pressed == EKeys::PageUp || Pressed == EKeys::End ? 1 : -1;
		if (OnStep.IsBound() && OnStep.Execute(Direction, bPage ? EPrismNumberStep::Large : EPrismNumberStep::ToLimit))
		{
			OnStepsDone.ExecuteIfBound();
		}
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

FReply SPrismNumberBox::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (IsHolding() && HoldKey.IsValid() && InKeyEvent.GetKey() == HoldKey)
	{
		StopHold();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyUp(MyGeometry, InKeyEvent);
}

FReply SPrismNumberBox::OnKeyChar(const FGeometry& MyGeometry, const FCharacterEvent& InCharacterEvent)
{
	const TCHAR Character = InCharacterEvent.GetCharacter();
	if (!bEditing && IsTypedCharValid(Character) && !InCharacterEvent.IsControlDown() && !InCharacterEvent.IsAltDown())
	{
		BeginEdit(InCharacterEvent.GetUserIndex(), EFocusCause::Navigation, Character);
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyChar(MyGeometry, InCharacterEvent);
}

FReply SPrismNumberBox::OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogEvent)
{
	FSlateApplication& App = FSlateApplication::Get();
	const TSharedPtr<FSlateUser> User = App.GetUser(InAnalogEvent.GetUserIndex());
	const TSharedPtr<FNavigationConfig> UserConfig = User ? User->GetUserNavigationConfig() : nullptr;
	const TSharedRef<FNavigationConfig> Config = UserConfig ? UserConfig.ToSharedRef() : App.GetNavigationConfig();
	if (InAnalogEvent.GetKey() != Config->AnalogHorizontalKey || bEditing)
	{
		return SCompoundWidget::OnAnalogValueChanged(MyGeometry, InAnalogEvent);
	}
	const float Value = InAnalogEvent.GetAnalogValue();
	const int32 Pushed = FMath::Abs(Value) > Config->AnalogNavigationHorizontalThreshold ? (Value > 0.f ? 1 : -1) : 0;
	// Slate answers with a direction when the stick is pushed anew. A pushed stick without one has not come back since it
	// moved the focus here.
	const bool bPushedAnew = PrismNumberBoxPrivate::GetSide(App.GetNavigationDirectionFromAnalog(InAnalogEvent)) != 0;
	if (Pushed != StickDirection)
	{
		StickDirection = Pushed;
		if (IsHolding() && !HoldKey.IsValid())
		{
			StopHold();
		}
		if (Pushed != 0 && bPushedAnew)
		{
			StartHold(Pushed, FKey());
		}
	}
	return FReply::Handled();
}

FReply SPrismNumberBox::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// The buttons take presses on themselves: what comes here is a press on the number or beside it.
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	if (IsAcceptPress.IsBound() && IsAcceptPress.Execute())
	{
		// A gamepad does not type. Taken, so nothing behind the box reacts.
		return FReply::Handled();
	}
	BeginEdit(MouseEvent.GetUserIndex(), EFocusCause::Mouse);
	return bEditing ? FReply::Handled().SetUserFocus(Editor.ToSharedRef(), EFocusCause::Mouse) : FReply::Handled();
}

void SPrismNumberBox::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

void SPrismNumberBox::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

FCursorReply SPrismNumberBox::OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const
{
	return FCursorReply::Cursor(EMouseCursor::TextEditBeam);
}
