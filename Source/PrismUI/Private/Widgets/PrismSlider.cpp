#include "Widgets/PrismSlider.h"

#include "CommonInputSubsystem.h"
#include "Core/PrismFocusVisibility.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTheme.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "InputAction.h"
#include "Internationalization/Culture.h"
#include "PrismUIModule.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismVisualState.h"
#include "Rendering/SlateRenderer.h"
#include "Slate/SPrismSlider.h"
#include "Slate/SPrismSliderFrame.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismSliderPrivate
{
	/** How much the thumb grows while hovered and while dragged. */
	constexpr float HoveredThumbScale = 1.15f;
	constexpr float DraggedThumbScale = 1.25f;

	/** A value this close to a step, as a share of the step, is that step: the difference is rounding. */
	constexpr float SameStepTolerance = 0.001f;

	/** Two values this close, as a share of the range, are the same one: the difference is rounding. */
	constexpr float SameValueTolerance = 0.0001f;

	/** Seconds between two step sounds at least: about 20 a second (owner's choice). One a frame while dragging is a buzz. */
	constexpr double MinStepSoundInterval = 0.05;
}

FPrismSliderLook::FPrismSliderLook()
{
	const FPrismCornerRadius Pill(FName(TEXT("Radius.Full")));
	Track = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Secondary"))), Pill);
	Fill = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Primary"))), Pill);
	DisabledFill = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Border.Strong"))), Pill);
	ChangedFill = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Warning"))), Pill);

	// A round thumb in the primary colour that grows a little under the pointer and a little more while dragged.
	Thumb.Normal.Shape = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Primary"))), Pill);
	Thumb.Normal.Shape.ShadowPreset = TEXT("Shadow.Sm");
	// Shown with Show Changed only.
	Thumb.Selected.bOverrideFills = true;
	Thumb.Selected.Fills.Emplace(FPrismColor(FName(TEXT("Warning"))));
	Thumb.Hovered.bOverrideScale = true;
	Thumb.Hovered.Scale = PrismSliderPrivate::HoveredThumbScale;
	Thumb.Pressed.bOverrideScale = true;
	Thumb.Pressed.Scale = PrismSliderPrivate::DraggedThumbScale;

	FPrismStroke FocusRing(FPrismColor(FName(TEXT("Focus"))), 2.f, EPrismStrokeAlignment::Outside);
	FocusRing.Width = FPrismScalar(FName(TEXT("Border.Thick")), 2.f);
	Thumb.Focused.AddedStrokes.Add(FocusRing);

	Thumb.Disabled.bOverrideFills = true;
	Thumb.Disabled.Fills.Emplace(FPrismColor(FName(TEXT("Border.Strong"))));
	Thumb.Disabled.bOverrideShadows = true;

	Thumb.Transition = FPrismTransition(FName(TEXT("Duration.Fast")), 0.1f, FName(TEXT("Easing.Standard")));

	// The value being typed sits in a field like a text input's: the surface colour with a focus outline.
	ValueEditBox = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Surface"))), FPrismCornerRadius(FName(TEXT("Radius.Sm"))));
	FPrismStroke EditOutline(FPrismColor(FName(TEXT("Focus"))), 1.f);
	EditOutline.Width = FPrismScalar(FName(TEXT("Border.Thin")), 1.f);
	ValueEditBox.Strokes.Add(EditOutline);
}

UPrismSlider::UPrismSlider(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

const FPrismSliderLook& UPrismSlider::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

EPrismWidgetState UPrismSlider::GetStateFlags() const
{
	EPrismWidgetState States = EPrismWidgetState::None;
	if (!GetIsEnabled())
	{
		States |= EPrismWidgetState::Disabled;
	}
	else if (GetEffectiveLook().bShowChanged && IsChangedFromDefault())
	{
		States |= EPrismWidgetState::Selected;
	}
	if (MySlider.IsValid())
	{
		if (MySlider->IsHovered())
		{
			States |= EPrismWidgetState::Hovered;
		}
		if (MySlider->IsDragging())
		{
			States |= EPrismWidgetState::Pressed;
		}
		// A slider being dragged has focus too, but the ring is for those who got here without a pointer.
		const TOptional<EFocusCause> FocusCause = MySlider->HasAnyUserFocus();
		if (FocusCause.IsSet() && !MySlider->IsDragging() && PrismFocusVisibility::ShouldShow(FocusCause.GetValue(), GetOwningLocalPlayer()))
		{
			States |= EPrismWidgetState::Focused;
		}
	}
	return States;
}

float UPrismSlider::GetNormalizedValue() const
{
	const float Range = MaxValue - MinValue;
	return Range > 0.f ? FMath::Clamp((Value - MinValue) / Range, 0.f, 1.f) : 0.f;
}

TSharedRef<SWidget> UPrismSlider::RebuildWidget()
{
	MySlider = SNew(SPrismSlider)
		.OnValueChanged(BIND_UOBJECT_DELEGATE(FOnPrismSliderValueChanged, HandleSlateValueChanged))
		.OnDragStarted(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleDragStarted))
		.OnDragEnded(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleDragEnded))
		.OnInteractionChanged(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleInteractionChanged))
		.IsAcceptPress(BIND_UOBJECT_DELEGATE(FOnPrismSliderAcceptPress, HandleIsAcceptPress))
		.OnOwnerKeyDown(BIND_UOBJECT_DELEGATE(FOnPrismSliderKeyDown, HandleOwnerKeyDown));
	MyFrame = SNew(SPrismSliderFrame)
		.Slider(MySlider)
		.OnGetEditText(BIND_UOBJECT_DELEGATE(FOnPrismSliderGetEditText, HandleGetEditText))
		.OnTextCommitted(BIND_UOBJECT_DELEGATE(FOnPrismSliderTextCommitted, HandleValueTextCommitted));
	ThemeBinding.Bind(this);
	return MyFrame.ToSharedRef();
}

void UPrismSlider::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	if (!MySlider.IsValid())
	{
		return;
	}
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
	PushValue(Value);
	SoundedValue = GetNormalizedValue();
}

void UPrismSlider::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MySlider.Reset();
	MyFrame.Reset();
}

void UPrismSlider::ApplyLook()
{
	if (!MySlider.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismSliderLook& Source = GetEffectiveLook();

	FPrismShapeDesc Desc;
	Source.Track.Resolve(Theme, Desc);
	MySlider->SetTrackShape(Desc);
	ApplyFill();

	FPrismSliderLayout Layout;
	Layout.Orientation = Orientation;
	Layout.TrackThickness = FMath::Max(Source.TrackThickness.Resolve(Theme), 0.f);
	Layout.ThumbSize = FVector2f(Source.ThumbSize);
	Layout.Length = Length;
	MySlider->SetLayout(Layout);
	MySlider->SetBackEndsAdjusting(bBackEndsAdjusting);
	ApplyValueText();
}

void UPrismSlider::ApplyFill()
{
	const FPrismSliderLook& Source = GetEffectiveLook();
	bShownChanged = Source.bShowChanged && IsChangedFromDefault();
	FPrismShapeDesc Desc;
	(!GetIsEnabled() ? Source.DisabledFill : bShownChanged ? Source.ChangedFill : Source.Fill).Resolve(FPrismThemeRegistry::ResolveTheme(this), Desc);
	MySlider->SetFillShape(Desc);
	ApplyNotch();
}

void UPrismSlider::ApplyNotch()
{
	const float Range = MaxValue - MinValue;
	MySlider->SetNotch(GetEffectiveLook().bShowChanged && Range > 0.f ? FMath::Clamp((DefaultValue - MinValue) / Range, 0.f, 1.f) : TOptional<float>());
}

bool UPrismSlider::IsChangedFromDefault() const
{
	// Half a step: a default between two steps is the step it snaps to. Without steps only rounding is forgiven.
	const float Range = FMath::Max(MaxValue - MinValue, 0.f);
	const float Tolerance = StepSize > 0.f ? StepSize * 0.5f : Range * PrismSliderPrivate::SameValueTolerance;
	return !FMath::IsNearlyEqual(Value, FMath::Clamp(DefaultValue, MinValue, MinValue + Range), Tolerance);
}

void UPrismSlider::RefreshChanged()
{
	if (MySlider.IsValid() && bShownChanged != (GetEffectiveLook().bShowChanged && IsChangedFromDefault()))
	{
		ApplyFill();
		ApplyThumb(/*bAnimate*/ true);
	}
}

void UPrismSlider::SetDefaultValue(float InDefaultValue)
{
	DefaultValue = InDefaultValue;
	if (MySlider.IsValid())
	{
		ApplyNotch();
	}
	RefreshChanged();
}

void UPrismSlider::ApplyValueText()
{
	if (!MyFrame.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismSliderLook& Source = GetEffectiveLook();

	FPrismResolvedTypography Typography;
	if (!Theme->ResolveTypography(Source.ValueTypography, Typography))
	{
		Typography.Font = FCoreStyle::GetDefaultFontStyle("Regular", 12);
	}
	const FPrismColor& Color = GetIsEnabled() ? Source.ValueColor : Source.ValueDisabledColor;
	MyFrame->SetTextStyle(Typography.Font, Color.Resolve(Theme));

	FPrismShapeDesc EditBox;
	Source.ValueEditBox.Resolve(Theme, EditBox);
	MyFrame->SetEditBoxShape(EditBox);
	MyFrame->SetTextEntryAllowed(bAllowTextEntry && GetIsEnabled());

	FPrismSliderValueLayout ValueLayout;
	ValueLayout.Position = Source.ValuePosition;
	ValueLayout.Gap = FMath::Max(Source.ValueGap.Resolve(Theme), 0.f);
	ValueLayout.EditPadding = Source.ValueEditPadding.Resolve(Theme);
	if (ValueLayout.Position != EPrismSliderValuePosition::None && FSlateApplication::IsInitialized())
	{
		// Room for the widest value the range can show: both ends, with every digit written as the font's widest one,
		// since in most fonts 1 is narrower than 8.
		const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		TCHAR WidestDigit = TEXT('0');
		float WidestDigitWidth = 0.f;
		for (TCHAR Digit = TEXT('0'); Digit <= TEXT('9'); ++Digit)
		{
			const float DigitWidth = FontMeasure->Measure(FString::Chr(Digit), Typography.Font).X;
			if (DigitWidth > WidestDigitWidth)
			{
				WidestDigitWidth = DigitWidth;
				WidestDigit = Digit;
			}
		}
		float Width = 0.f;
		for (const float End : { MinValue, MaxValue })
		{
			FString Sample = FormatValue(End).ToString();
			for (TCHAR& Character : Sample)
			{
				Character = FChar::IsDigit(Character) ? WidestDigit : Character;
			}
			Width = FMath::Max(Width, static_cast<float>(FontMeasure->Measure(Sample, Typography.Font).X));
		}
		ValueLayout.Size = FVector2f(FMath::CeilToFloat(Width), static_cast<float>(FontMeasure->GetMaxCharacterHeight(Typography.Font)));
	}
	MyFrame->SetValueLayout(ValueLayout);
	MyFrame->SetValueText(GetValueText());
}

FText UPrismSlider::FormatNumber(float InValue) const
{
	FNumberFormattingOptions Options;
	Options.SetUseGrouping(false);
	Options.SetRoundingMode(ERoundingMode::HalfFromZero);
	Options.SetMinimumFractionalDigits(FMath::Clamp(ValueDecimals, 0, 6));
	Options.SetMaximumFractionalDigits(FMath::Clamp(ValueDecimals, 0, 6));
	return FText::AsNumber(InValue * ValueMultiplier, &Options);
}

FText UPrismSlider::FormatValue(float InValue) const
{
	const FText Number = FormatNumber(InValue);
	if (ValueFormat.IsEmpty())
	{
		return Number;
	}
	FFormatNamedArguments Arguments;
	Arguments.Add(TEXT("Value"), Number);
	return FText::Format(ValueFormat, Arguments);
}

FText UPrismSlider::GetValueText() const
{
	return FormatValue(Value);
}

FString UPrismSlider::HandleGetEditText() const
{
	return FormatNumber(Value).ToString();
}

void UPrismSlider::HandleValueTextCommitted(const FString& Text)
{
	// Either decimal separator works, whatever the culture writes: 0,5 and 0.5 are the same.
	FString Number = Text.TrimStartAndEnd();
	const TCHAR CultureSeparator = FInternationalization::Get().GetCurrentCulture()->GetDecimalNumberFormattingRules().DecimalSeparatorCharacter;
	Number.ReplaceCharInline(CultureSeparator, TEXT('.'));
	Number.ReplaceCharInline(TEXT(','), TEXT('.'));
	double Typed = 0.0;
	if (Number.IsEmpty() || !LexTryParseString(Typed, *Number) || FMath::IsNearlyZero(ValueMultiplier))
	{
		UE_LOG(LogPrismUI, Log, TEXT("[Slider] TextEntry Widget=%s Text=\"%s\" Result=NotANumber: value kept"), *GetName(), *Text);
		MyFrame->SetValueText(GetValueText());
		return;
	}
	const float Previous = Value;
	SetValue(static_cast<float>(Typed / ValueMultiplier));
	if (Value != Previous)
	{
		OnValueChanged.Broadcast(Value);
	}
}

void UPrismSlider::ApplyThumb(bool bAnimate)
{
	if (!MySlider.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismInteractiveLook& Source = GetEffectiveLook().Thumb;

	FPrismVisualState Target;
	Source.Resolve(GetStateFlags(), Theme, Target);

	FPrismResolvedTransition Transition;
	if (bAnimate)
	{
		Source.Transition.Resolve(Theme, Transition);
	}
	MySlider->SetThumbState(Target, Transition);
}

void UPrismSlider::PushValue(float InValue)
{
	InValue = FMath::Clamp(InValue, MinValue, FMath::Max(MinValue, MaxValue));
	if (!MySlider.IsValid())
	{
		StoreValue(InValue);
		return;
	}
	const float Range = FMath::Max(MaxValue - MinValue, 0.f);
	MySlider->SetStep(Range > 0.f && StepSize > 0.f ? StepSize / Range : 0.f);
	MySlider->SetKeyStep(KeyStep);
	ApplyNotch();
	MySlider->SetValue(Range > 0.f ? (InValue - MinValue) / Range : 0.f);

	// Slate may have snapped the value to a step. When it did not, the value stays exactly as given: the way to 0..1 and
	// back adds a rounding error, which a view model bound both ways would take for a change by the user.
	const float Shown = MinValue + MySlider->GetValue() * Range;
	const bool bSnapped = StepSize > 0.f && !FMath::IsNearlyEqual(Shown, InValue, StepSize * PrismSliderPrivate::SameStepTolerance);
	const float Before = Value;
	StoreValue(bSnapped ? Shown : InValue);
	// The value a binding sends back while the player drags is the one the slider has: the way to the next sound goes on.
	if (Value != Before)
	{
		SoundedValue = GetNormalizedValue();
	}
}

void UPrismSlider::StoreValue(float InValue)
{
	const bool bChanged = Value != InValue;
	Value = InValue;
	if (MyFrame.IsValid())
	{
		MyFrame->SetValueText(GetValueText());
	}
	RefreshChanged();
	if (bChanged)
	{
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::Value);
	}
}

void UPrismSlider::HandleSlateValueChanged(float InNormalizedValue)
{
	StoreValue(MinValue + InNormalizedValue * FMath::Max(MaxValue - MinValue, 0.f));
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	OnValueChanged.Broadcast(Value);
	if (PrismSounds::GetPlayCount() == PlayedBefore)
	{
		PlayStepSound();
	}
}

void UPrismSlider::PlayStepSound()
{
	using namespace PrismSliderPrivate;
	const float Now = GetNormalizedValue();
	// With steps every change is one. Without, a drag changes the value every frame: a sound per Key Step keeps count.
	if (StepSize <= 0.f && FMath::Abs(Now - SoundedValue) < KeyStep * (1.f - SameStepTolerance))
	{
		return;
	}
	SoundedValue = Now;
	if (PrismSounds::GetTime() - LastStepSoundTime >= MinStepSoundInterval && PrismSounds::Play(*this, GetEffectiveLook().StepSound))
	{
		LastStepSoundTime = PrismSounds::GetTime();
	}
}

bool UPrismSlider::HandleIsAcceptPress() const
{
	const UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(GetOwningLocalPlayer());
	return Input && Input->GetIsGamepadSimulatedClick();
}

bool UPrismSlider::HandleOwnerKeyDown(const FKeyEvent& InKeyEvent)
{
	// Enter types the value when text entry is on; otherwise it is accept, like the gamepad's.
	if (InKeyEvent.GetKey() == EKeys::Enter && !InKeyEvent.IsRepeat() && MyFrame.IsValid() && MyFrame->BeginEdit(InKeyEvent.GetUserIndex(), EFocusCause::Navigation))
	{
		return true;
	}
	if (!ResetAction || InKeyEvent.IsRepeat())
	{
		return false;
	}
	const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	const UEnhancedInputLocalPlayerSubsystem* EnhancedInput = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!EnhancedInput || !EnhancedInput->QueryKeysMappedToAction(ResetAction).Contains(InKeyEvent.GetKey()))
	{
		return false;
	}
	ResetToDefault();
	return true;
}

void UPrismSlider::ResetToDefault()
{
	const float Previous = Value;
	SetValue(DefaultValue);
	if (Value != Previous)
	{
		OnValueChanged.Broadcast(Value);
	}
}

void UPrismSlider::HandleDragStarted()
{
	OnDragStarted.Broadcast();
}

void UPrismSlider::HandleDragEnded()
{
	OnDragEnded.Broadcast();
}

void UPrismSlider::HandleInteractionChanged()
{
	ApplyThumb(/*bAnimate*/ true);

	// Pressed counts too: a drag that leaves the slider and comes back has not arrived again.
	const bool bWasPointedAt = bPointedAt;
	bPointedAt = EnumHasAnyFlags(GetStateFlags(), EPrismWidgetState::Hovered | EPrismWidgetState::Pressed | EPrismWidgetState::Focused);
	if (bPointedAt && !bWasPointedAt && GetIsEnabled())
	{
		PrismSounds::PlayHover(*this, GetEffectiveLook().HoverSound);
	}
}

void UPrismSlider::HandleThemeChanged()
{
	ApplyLook();
	ApplyThumb(/*bAnimate*/ false);
}

void UPrismSlider::SetValue(float InValue)
{
	PushValue(InValue);
}

void UPrismSlider::SetRange(float InMinValue, float InMaxValue)
{
	MinValue = InMinValue;
	MaxValue = FMath::Max(InMaxValue, InMinValue);
	SetValue(Value);
	RefreshChanged();
	// The widest value may have changed.
	ApplyValueText();
}

void UPrismSlider::SetStepSize(float InStepSize)
{
	StepSize = FMath::Max(InStepSize, 0.f);
	PushValue(Value);
}

void UPrismSlider::SetBackEndsAdjusting(bool bInBackEndsAdjusting)
{
	bBackEndsAdjusting = bInBackEndsAdjusting;
	if (MySlider.IsValid())
	{
		MySlider->SetBackEndsAdjusting(bBackEndsAdjusting);
	}
}

void UPrismSlider::SetValueTextFormat(const FText& Format, float Multiplier, int32 Decimals)
{
	ValueFormat = Format;
	ValueMultiplier = Multiplier;
	ValueDecimals = FMath::Clamp(Decimals, 0, 6);
	ApplyValueText();
}

void UPrismSlider::SetIsEnabled(bool bInIsEnabled)
{
	const bool bChanged = GetIsEnabled() != bInIsEnabled;
	Super::SetIsEnabled(bInIsEnabled);
	if (bChanged)
	{
		ApplyLook();
		ApplyThumb(/*bAnimate*/ true);
	}
}

void UPrismSlider::SetStyle(UPrismSliderStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		HandleThemeChanged();
	}
}

void UPrismSlider::SetLook(const FPrismSliderLook& InLook)
{
	Look = InLook;
	HandleThemeChanged();
}

void UPrismSlider::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		HandleThemeChanged();
	}
}

#if WITH_EDITOR
const FText UPrismSlider::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
