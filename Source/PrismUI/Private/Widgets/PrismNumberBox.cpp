#include "Widgets/PrismNumberBox.h"

#include "CommonInputSubsystem.h"
#include "Core/PrismFocusVisibility.h"
#include "Core/PrismNumberText.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTheme.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "PrismUIModule.h"
#include "Slate/SPrismNumberBox.h"
#include "Styles/PrismDefaultStyles.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismNumberBoxPrivate
{
	/** This close to a multiple, as a share of the step, a number is that multiple: the difference is rounding. */
	constexpr double SameStepTolerance = 1e-6;

	constexpr int32 MeasureFallbackFontSize = 12;

	/**
	 * Count steps as a number. A step such as 0.05 has no exact value in the computer, but 1 / 20 is exact enough to come out
	 * as the number a designer or a view model writes: dividing keeps 3 x 0.05 at 0.15.
	 */
	double CountToValue(double Count, double Step)
	{
		const double PerUnit = 1.0 / Step;
		const double Whole = FMath::RoundToDouble(PerUnit);
		return Whole >= 1.0 && FMath::IsNearlyEqual(PerUnit, Whole, SameStepTolerance * Whole) ? Count / Whole : Count * Step;
	}
}

UPrismNumberBox::UPrismNumberBox(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsVariable = true;
}

//~ UWidget

TSharedRef<SWidget> UPrismNumberBox::RebuildWidget()
{
	MyBox = SNew(SPrismNumberBox)
		.OnStep(BIND_UOBJECT_DELEGATE(FPrismOnNumberStep, HandleStep))
		.OnStepsDone(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleStepsDone))
		.OnGetEditText(BIND_UOBJECT_DELEGATE(FPrismOnGetNumberEditText, HandleGetEditText))
		.OnTyped(BIND_UOBJECT_DELEGATE(FPrismOnNumberTyped, HandleTyped))
		.IsAcceptPress(BIND_UOBJECT_DELEGATE(FPrismIsNumberAcceptPress, HandleIsAcceptPress))
		.OnInteractionChanged(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleInteractionChanged));
	ThemeBinding.Bind(this);
	return MyBox.ToSharedRef();
}

void UPrismNumberBox::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (!MyBox.IsValid())
	{
		return;
	}
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	MyBox->SetShowButtons(bShowButtons);
	StoreValue(ToAllowed(Value));
	RefreshStyle();
}

void UPrismNumberBox::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyBox.Reset();
}

void UPrismNumberBox::SetIsEnabled(bool bInIsEnabled)
{
	const bool bChanged = GetIsEnabled() != bInIsEnabled;
	if (bChanged && !bInIsEnabled && MyBox.IsValid())
	{
		MyBox->StopHold();
		MyBox->EndEdit(/*bKeep*/ false);
	}
	Super::SetIsEnabled(bInIsEnabled);
	if (bChanged)
	{
		RefreshLook();
		RefreshStates(/*bAnimate*/ true);
	}
}

#if WITH_EDITOR
const FText UPrismNumberBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

//~ The number

double UPrismNumberBox::GetStep() const
{
	return StepSize > 0.0 ? StepSize : FMath::Pow(10.0, -static_cast<double>(FMath::Clamp(Decimals, 0, PrismNumberText::MaxDecimals)));
}

double UPrismNumberBox::GetLargeStep() const
{
	// On the step's own numbers, or a large step could be taken back by the rounding and lead nowhere.
	const double Step = GetStep();
	return PrismNumberBoxPrivate::CountToValue(FMath::Max(FMath::RoundToDouble(LargeStep / Step), 1.0), Step);
}

double UPrismNumberBox::ToAllowed(double InValue) const
{
	const double Step = GetStep();
	double Allowed = PrismNumberBoxPrivate::CountToValue(FMath::RoundToDouble(InValue / Step), Step);
	// A limit is allowed also where no step is.
	if (bHasMaxValue && (InValue >= MaxValue || Allowed > MaxValue))
	{
		Allowed = MaxValue;
	}
	if (bHasMinValue && (InValue <= MinValue || Allowed < MinValue))
	{
		Allowed = MinValue;
	}
	return Allowed;
}

void UPrismNumberBox::SetValue(double InValue)
{
	if (!FMath::IsFinite(InValue))
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[NumberBox] SetValue Widget=%s Result=NotANumber: value kept"), *GetPathName());
		return;
	}
	StoreValue(ToAllowed(InValue));
}

void UPrismNumberBox::SetWholeValue(int32 InValue)
{
	// A view model hands every number straight back, here without what an Integer cannot hold.
	if (InValue != WholeValue)
	{
		SetValue(InValue);
	}
}

void UPrismNumberBox::StoreValue(double InValue)
{
	const bool bChanged = Value != InValue;
	const int32 OldWhole = WholeValue;
	Value = InValue;
	WholeValue = static_cast<int32>(FMath::Clamp(FMath::TruncToDouble(InValue), static_cast<double>(MIN_int32), static_cast<double>(MAX_int32)));
	RefreshValue();
	if (bChanged)
	{
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::Value);
	}
	if (WholeValue != OldWhole)
	{
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::WholeValue);
	}
}

void UPrismNumberBox::RefreshValue()
{
	if (!MyBox.IsValid())
	{
		return;
	}
	MyBox->SetValueText(GetValueText());
	MyBox->SetAtLimits(bHasMinValue && Value <= MinValue, bHasMaxValue && Value >= MaxValue);
	if (!bHasMinValue || !bHasMaxValue)
	{
		// Without both limits the widest number is not known.
		RefreshWidth();
	}
}

void UPrismNumberBox::RefreshWidth()
{
	if (!MyBox.IsValid() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	FPrismResolvedTypography Typography;
	if (!FPrismThemeRegistry::ResolveTheme(this)->ResolveTypography(GetEffectiveLook().Typography, Typography))
	{
		Typography.Font = FCoreStyle::GetDefaultFontStyle("Regular", PrismNumberBoxPrivate::MeasureFallbackFontSize);
	}
	TArray<FText, TInlineAllocator<3>> Samples;
	if (bHasMinValue)
	{
		Samples.Add(FormatValue(MinValue));
	}
	if (bHasMaxValue)
	{
		Samples.Add(FormatValue(MaxValue));
	}
	if (Samples.Num() < 2)
	{
		Samples.Add(GetValueText());
	}
	MyBox->SetNumberWidth(PrismNumberText::MeasureWidest(Samples, Typography.Font));
}

FText UPrismNumberBox::FormatValue(double InValue) const
{
	return PrismNumberText::Wrap(ValueFormat, PrismNumberText::Format(InValue, Decimals, bUseGrouping));
}

FText UPrismNumberBox::GetValueText() const
{
	return FormatValue(Value);
}

void UPrismNumberBox::SetRange(double InMinValue, double InMaxValue)
{
	if (!FMath::IsFinite(InMinValue) || !FMath::IsFinite(InMaxValue))
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[NumberBox] SetRange Widget=%s Result=NotANumber: range kept"), *GetPathName());
		return;
	}
	bHasMinValue = bHasMaxValue = true;
	MinValue = InMinValue;
	MaxValue = FMath::Max(InMinValue, InMaxValue);
	StoreValue(ToAllowed(Value));
	RefreshWidth();
}

void UPrismNumberBox::SetSteps(double InStepSize, double InLargeStep)
{
	StepSize = FMath::Max(InStepSize, 0.0);
	LargeStep = FMath::Max(InLargeStep, 0.0);
	StoreValue(ToAllowed(Value));
	RefreshLook();
}

void UPrismNumberBox::SetValueFormat(const FText& Format, int32 InDecimals, bool bInUseGrouping)
{
	ValueFormat = Format;
	Decimals = FMath::Clamp(InDecimals, 0, PrismNumberText::MaxDecimals);
	bUseGrouping = bInUseGrouping;
	StoreValue(ToAllowed(Value));
	RefreshLook();
}

void UPrismNumberBox::SetShowButtons(bool bInShow)
{
	bShowButtons = bInShow;
	if (MyBox.IsValid())
	{
		MyBox->SetShowButtons(bShowButtons);
	}
}

//~ The player

bool UPrismNumberBox::HandleStep(int32 Direction, EPrismNumberStep Step)
{
	using namespace PrismNumberBoxPrivate;
	double Target = Value;
	if (Step == EPrismNumberStep::ToLimit)
	{
		Target = Direction > 0 ? (bHasMaxValue ? MaxValue : Value) : (bHasMinValue ? MinValue : Value);
	}
	else
	{
		// The next multiple on that side: from a limit beside the steps, or from 12 in steps of 10, that is less than a step.
		const double Size = Step == EPrismNumberStep::Large ? GetLargeStep() : GetStep();
		const double Count = Value / Size;
		const double Next = Direction > 0 ? FMath::FloorToDouble(Count + SameStepTolerance) + 1.0 : FMath::CeilToDouble(Count - SameStepTolerance) - 1.0;
		Target = ToAllowed(CountToValue(Next, Size));
	}
	if (Target == Value)
	{
		return false;
	}
	StoreValue(Target);
	bCommitPending = true;
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	OnValueChanged.Broadcast(Value);
	if (PrismSounds::GetPlayCount() == PlayedBefore)
	{
		PrismSounds::Play(*this, GetEffectiveLook().StepSound);
	}
	return true;
}

void UPrismNumberBox::HandleStepsDone()
{
	if (bCommitPending)
	{
		bCommitPending = false;
		OnValueCommitted.Broadcast(Value);
	}
}

FString UPrismNumberBox::HandleGetEditText() const
{
	return PrismNumberText::Format(Value, Decimals, /*bGrouping*/ false).ToString();
}

void UPrismNumberBox::HandleTyped(const FString& Text)
{
	double Typed = 0.0;
	if (!PrismNumberText::Parse(Text, /*bDecimals*/ Decimals > 0, Typed))
	{
		UE_LOG(LogPrismUI, Log, TEXT("[NumberBox] TextEntry Widget=%s Text=\"%s\" Result=NotANumber: value kept"), *GetName(), *Text);
		return;
	}
	const double Previous = Value;
	SetValue(Typed);
	if (Value != Previous)
	{
		OnValueChanged.Broadcast(Value);
		OnValueCommitted.Broadcast(Value);
	}
}

bool UPrismNumberBox::HandleIsAcceptPress() const
{
	const UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(GetOwningLocalPlayer());
	return Input && Input->GetIsGamepadSimulatedClick();
}

void UPrismNumberBox::HandleInteractionChanged()
{
	RefreshStates(/*bAnimate*/ true);

	const bool bWasPointedAt = bPointedAt;
	bPointedAt = EnumHasAnyFlags(GetStateFlags(), EPrismWidgetState::Hovered | EPrismWidgetState::Focused);
	if (bPointedAt && !bWasPointedAt && GetIsEnabled())
	{
		PrismSounds::PlayHover(*this, GetEffectiveLook().HoverSound);
	}
}

//~ Look

EPrismWidgetState UPrismNumberBox::GetStateFlags() const
{
	EPrismWidgetState States = EPrismWidgetState::None;
	if (!GetIsEnabled())
	{
		States |= EPrismWidgetState::Disabled;
	}
	if (MyBox.IsValid())
	{
		if (MyBox->IsHovered())
		{
			States |= EPrismWidgetState::Hovered;
		}
		// A field that is typed into is lit however it was reached, as a text input is.
		const TOptional<EFocusCause> Cause = MyBox->HasAnyUserFocus();
		if (MyBox->IsEditing() || (Cause.IsSet() && PrismFocusVisibility::ShouldShow(Cause.GetValue(), GetOwningLocalPlayer())))
		{
			States |= EPrismWidgetState::Focused;
		}
	}
	return States;
}

const FPrismNumberBoxLook& UPrismNumberBox::GetEffectiveLook() const
{
	if (Style)
	{
		return Style->Look;
	}
	const UPrismNumberBoxStyle* Named = NamedStyle.Get<UPrismNumberBoxStyle>();
	return Named ? Named->Look : Look;
}

void UPrismNumberBox::SetStyle(UPrismNumberBoxStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		RefreshStyle();
	}
}

void UPrismNumberBox::SetStyleName(FName InName)
{
	if (StyleName != InName)
	{
		StyleName = InName;
		RefreshStyle();
	}
}

void UPrismNumberBox::SetLook(const FPrismNumberBoxLook& InLook)
{
	Look = InLook;
	RefreshStyle();
}

void UPrismNumberBox::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		HandleThemeChanged();
	}
}

void UPrismNumberBox::HandleThemeChanged()
{
	RefreshStyle();
}

void UPrismNumberBox::RefreshStyle()
{
	NamedStyle.Resolve(*this, Style, StyleName, PrismDefaultStyles::Get(*UPrismNumberBoxStyle::StaticClass()), FPrismNamedStyle::IsUntouched(Look, GetDefault<UPrismNumberBox>()->Look));
	RefreshLook();
	RefreshStates(/*bAnimate*/ false);
}

void UPrismNumberBox::RefreshLook()
{
	if (!MyBox.IsValid())
	{
		return;
	}
	MyBox->SetAllowDecimals(Decimals > 0);
	MyBox->SetSpeedsUp(LargeStep > 0.0);
	MyBox->SetLook(GetEffectiveLook(), FPrismThemeRegistry::ResolveTheme(this), GetIsEnabled());
	RefreshValue();
	RefreshWidth();
}

void UPrismNumberBox::RefreshStates(bool bAnimate)
{
	if (MyBox.IsValid())
	{
		MyBox->ApplyStates(GetEffectiveLook(), FPrismThemeRegistry::ResolveTheme(this), GetStateFlags(), bAnimate && !IsDesignTime());
	}
}

#undef LOCTEXT_NAMESPACE
