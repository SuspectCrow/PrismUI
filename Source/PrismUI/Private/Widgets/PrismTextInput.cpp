#include "Widgets/PrismTextInput.h"

#include "Core/PrismTheme.h"
#include "Rendering/PrismVisualState.h"
#include "Slate/SPrismShape.h"
#include "Slate/SPrismTextInput.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismTextInputWidgetPrivate
{
	/** Slate font size used when the theme has no text style to give: 16 px, the size of Body.Medium. */
	constexpr int32 FallbackFontSize = 12;

	FPrismStroke MakeStroke(const TCHAR* ColorToken, const TCHAR* WidthToken, float FallbackWidth, EPrismStrokeAlignment Alignment)
	{
		FPrismStroke Stroke(FPrismColor(FName(ColorToken)), FallbackWidth, Alignment);
		Stroke.Width = FPrismScalar(FName(WidthToken), FallbackWidth);
		return Stroke;
	}

	/** The engine's own rule for its text inputs: the same translatable text, or untranslated texts that read the same. */
	bool IsSameText(const FText& A, const FText& B)
	{
		return A.IdenticalTo(B, ETextIdenticalModeFlags::DeepCompare | ETextIdenticalModeFlags::LexicalCompareInvariants);
	}
}

FPrismTextInputLook::FPrismTextInputLook()
{
	using namespace PrismTextInputWidgetPrivate;

	// A bordered surface. Focus adds a ring outside the border, so it also shows around an input with an error.
	Frame.Normal.Shape.Fills.Emplace(FPrismColor(FName(TEXT("Surface"))));
	Frame.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Md")));
	Frame.Normal.Shape.Strokes.Add(MakeStroke(TEXT("Border.Strong"), TEXT("Border.Thin"), 1.f, EPrismStrokeAlignment::Inside));

	Frame.Hovered.bOverrideFills = true;
	Frame.Hovered.Fills.Emplace(FPrismColor(FName(TEXT("Surface.Hover"))));

	Frame.Focused.AddedStrokes.Add(MakeStroke(TEXT("Focus"), TEXT("Border.Thick"), 2.f, EPrismStrokeAlignment::Outside));

	Frame.Error.bOverrideStrokes = true;
	Frame.Error.Strokes.Add(MakeStroke(TEXT("Error"), TEXT("Border.Thin"), 1.f, EPrismStrokeAlignment::Inside));

	Frame.Disabled.bOverrideFills = true;
	Frame.Disabled.Fills.Emplace(FPrismColor(FName(TEXT("Secondary")), 0.5f));
	Frame.Disabled.bOverrideStrokes = true;
	Frame.Disabled.Strokes.Add(MakeStroke(TEXT("Border"), TEXT("Border.Thin"), 1.f, EPrismStrokeAlignment::Inside));

	Frame.Transition = FPrismTransition(FName(TEXT("Duration.Fast")), 0.1f, FName(TEXT("Easing.Standard")));
}

UPrismTextInput::UPrismTextInput(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

const FPrismTextInputLook& UPrismTextInput::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

EPrismWidgetState UPrismTextInput::GetStateFlags() const
{
	EPrismWidgetState States = EPrismWidgetState::None;
	if (bHasError)
	{
		States |= EPrismWidgetState::Error;
	}
	if (!GetIsEnabled())
	{
		States |= EPrismWidgetState::Disabled;
	}
	if (MyInput.IsValid())
	{
		if (MyInput->IsHovered())
		{
			States |= EPrismWidgetState::Hovered;
		}
		if (MyInput->IsTextFocused())
		{
			States |= EPrismWidgetState::Focused;
		}
	}
	return States;
}

TSharedRef<SWidget> UPrismTextInput::RebuildWidget()
{
	MyInput = SNew(SPrismTextInput)
		.MultiLine(bMultiLine)
		.OnTextChanged(BIND_UOBJECT_DELEGATE(FOnTextChanged, HandleSlateTextChanged))
		.OnTextCommitted(BIND_UOBJECT_DELEGATE(FOnTextCommitted, HandleSlateTextCommitted))
		.OnInteractionChanged(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleInteractionChanged));
	ThemeBinding.Bind(this);
	return MyInput.ToSharedRef();
}

void UPrismTextInput::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	if (!MyInput.IsValid())
	{
		return;
	}

	ApplyLook();
	ApplyFrame(/*bAnimate*/ false);

	MyInput->SetMaxLength(MaxLength);
	// Setting the same text again would move the caret of someone who is typing.
	if (!MyInput->GetText().EqualTo(Text))
	{
		MyInput->SetText(Text);
	}
	MyInput->SetHintText(HintText);
	MyInput->SetIsReadOnly(bIsReadOnly);
	MyInput->SetIsPassword(bIsPassword && !bMultiLine);
	MyInput->SetShowClearButton(bShowClearButton);
	MyInput->SetLeadingIcon(LeadingIcon);
	MyInput->SetJustification(Justification);
	MyInput->SetTextVerticalAlignment(TextVerticalAlignment);
	MyInput->SetErrorMessage(bHasError ? ErrorMessage : FText::GetEmpty());
}

void UPrismTextInput::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyInput.Reset();
}

void UPrismTextInput::ApplyLook()
{
	if (!MyInput.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismTextInputLook& Source = GetEffectiveLook();

	FPrismTextInputVisuals Visuals;
	FPrismResolvedTypography Typography;

	if (!Source.TextTypography.IsNone() && Theme->ResolveTypography(Source.TextTypography, Typography))
	{
		Visuals.TextFont = Typography.Font;
		Visuals.LineHeightPercentage = Typography.LineHeightPercentage;
	}
	else
	{
		Visuals.TextFont = FCoreStyle::GetDefaultFontStyle("Regular", PrismTextInputWidgetPrivate::FallbackFontSize);
	}
	Visuals.TextColor = (GetIsEnabled() ? Source.TextColor : Source.DisabledTextColor).Resolve(Theme);

	// Without a style of their own, the hint and the error message are set in the text's font.
	Visuals.HintFont = !Source.HintTypography.IsNone() && Theme->ResolveTypography(Source.HintTypography, Typography) ? Typography.Font : Visuals.TextFont;
	Visuals.HintColor = Source.HintColor.Resolve(Theme);
	Visuals.HintColor.A *= FMath::Clamp(Source.HintOpacity.Resolve(Theme), 0.f, 1.f);

	Visuals.ErrorFont = !Source.ErrorTypography.IsNone() && Theme->ResolveTypography(Source.ErrorTypography, Typography) ? Typography.Font : Visuals.TextFont;
	Visuals.ErrorColor = Source.ErrorColor.Resolve(Theme);
	Visuals.ErrorSpacing = FMath::Max(Source.ErrorSpacing.Resolve(Theme), 0.f);

	Visuals.CaretColor = Source.CaretColor.Resolve(Theme);
	Visuals.SelectionColor = Source.SelectionColor.Resolve(Theme);
	Visuals.IconColor = Source.IconColor.Resolve(Theme);
	Visuals.IconSize = FMath::Max(Source.IconSize.Resolve(Theme), 0.f);
	Visuals.IconSpacing = FMath::Max(Source.IconSpacing.Resolve(Theme), 0.f);
	Visuals.Padding = Source.PaddingTokens.Resolve(Theme, Source.Padding);
	MyInput->SetVisuals(Visuals);

	// The look's minimum height applies unless this widget sets a height of its own.
	FPrismSizeConstraints Constraints = Size;
	const float MinHeight = Source.MinHeight.Resolve(Theme);
	if (!Constraints.bOverrideHeight && !Constraints.bOverrideMinHeight && MinHeight > 0.f)
	{
		Constraints.bOverrideMinHeight = true;
		Constraints.MinHeight = MinHeight;
	}
	MyInput->GetFrame()->SetSizeConstraints(Constraints);
}

void UPrismTextInput::ApplyFrame(bool bAnimate)
{
	if (!MyInput.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismInteractiveLook& Source = GetEffectiveLook().Frame;

	FPrismVisualState Target;
	Source.Resolve(GetStateFlags(), Theme, Target);

	const TSharedPtr<SPrismShape> Frame = MyInput->GetFrame();
	if (bAnimate)
	{
		FPrismResolvedTransition Transition;
		Source.Transition.Resolve(Theme, Transition);
		Frame->TransitionTo(Target, Transition);
	}
	else
	{
		Frame->SetVisualState(Target);
	}
}

void UPrismTextInput::HandleThemeChanged()
{
	ApplyLook();
	ApplyFrame(/*bAnimate*/ false);
}

void UPrismTextInput::HandleInteractionChanged()
{
	ApplyFrame(/*bAnimate*/ true);
}

void UPrismTextInput::HandleSlateTextChanged(const FText& InText)
{
	StoreText(InText);
	OnTextChanged.Broadcast(InText);
}

void UPrismTextInput::HandleSlateTextCommitted(const FText& InText, ETextCommit::Type CommitMethod)
{
	StoreText(InText);
	OnTextCommitted.Broadcast(InText, CommitMethod);
}

void UPrismTextInput::StoreText(const FText& InText)
{
	if (!PrismTextInputWidgetPrivate::IsSameText(Text, InText))
	{
		Text = InText;
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::Text);
	}
}

FText UPrismTextInput::GetText() const
{
	return MyInput.IsValid() ? MyInput->GetText() : Text;
}

void UPrismTextInput::SetText(FText InText)
{
	// Setting the text it already has would move the caret of someone who is typing: a view model bound both ways hands
	// every typed text straight back.
	if (PrismTextInputWidgetPrivate::IsSameText(Text, InText))
	{
		return;
	}
	if (MyInput.IsValid())
	{
		MyInput->SetText(InText);
		// Slate may have cut the text to the length limit.
		InText = MyInput->GetText();
	}
	StoreText(InText);
}

void UPrismTextInput::SetHintText(FText InHintText)
{
	HintText = InHintText;
	if (MyInput.IsValid())
	{
		MyInput->SetHintText(HintText);
	}
}

void UPrismTextInput::SetError(bool bInHasError, FText InMessage)
{
	const bool bStateChanged = bHasError != bInHasError;
	bHasError = bInHasError;
	ErrorMessage = InMessage;
	if (MyInput.IsValid())
	{
		MyInput->SetErrorMessage(bHasError ? ErrorMessage : FText::GetEmpty());
		if (bStateChanged)
		{
			ApplyFrame(/*bAnimate*/ true);
		}
	}
}

void UPrismTextInput::SetIsPassword(bool bInIsPassword)
{
	bIsPassword = bInIsPassword;
	if (MyInput.IsValid())
	{
		MyInput->SetIsPassword(bIsPassword && !bMultiLine);
	}
}

void UPrismTextInput::SetIsReadOnly(bool bInIsReadOnly)
{
	bIsReadOnly = bInIsReadOnly;
	if (MyInput.IsValid())
	{
		MyInput->SetIsReadOnly(bIsReadOnly);
	}
}

void UPrismTextInput::SetMaxLength(int32 InMaxLength)
{
	MaxLength = FMath::Max(InMaxLength, 0);
	if (MyInput.IsValid())
	{
		MyInput->SetMaxLength(MaxLength);
		StoreText(MyInput->GetText());
	}
}

void UPrismTextInput::SetShowClearButton(bool bInShow)
{
	bShowClearButton = bInShow;
	if (MyInput.IsValid())
	{
		MyInput->SetShowClearButton(bShowClearButton);
	}
}

void UPrismTextInput::SetIsEnabled(bool bInIsEnabled)
{
	const bool bChanged = GetIsEnabled() != bInIsEnabled;
	Super::SetIsEnabled(bInIsEnabled);
	if (bChanged)
	{
		// The typed text has a disabled colour too, not only the frame.
		ApplyLook();
		ApplyFrame(/*bAnimate*/ true);
	}
}

void UPrismTextInput::SetStyle(UPrismTextInputStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		HandleThemeChanged();
	}
}

void UPrismTextInput::SetLook(const FPrismTextInputLook& InLook)
{
	Look = InLook;
	HandleThemeChanged();
}

void UPrismTextInput::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		HandleThemeChanged();
	}
}

#if WITH_EDITOR
const FText UPrismTextInput::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
