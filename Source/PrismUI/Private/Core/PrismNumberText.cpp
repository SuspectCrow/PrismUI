#include "Core/PrismNumberText.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Internationalization/Culture.h"
#include "Internationalization/FastDecimalFormat.h"
#include "Internationalization/Internationalization.h"
#include "Rendering/SlateRenderer.h"

namespace PrismNumberTextPrivate
{
	constexpr int32 DigitsInGroup = 3;

	const FDecimalNumberFormattingRules& GetRules()
	{
		return FInternationalization::Get().GetCurrentCulture()->GetDecimalNumberFormattingRules();
	}

	/** Takes out the separators that stand before exactly three digits: the 12.500 of a culture that writes it so. */
	FString RemoveGrouping(const FString& Number, TCHAR Separator)
	{
		FString Result;
		for (int32 Index = 0; Index < Number.Len(); ++Index)
		{
			if (Number[Index] == Separator)
			{
				int32 Digits = 0;
				while (Number.IsValidIndex(Index + 1 + Digits) && FChar::IsDigit(Number[Index + 1 + Digits]))
				{
					++Digits;
				}
				if (Digits == DigitsInGroup)
				{
					continue;
				}
			}
			Result.AppendChar(Number[Index]);
		}
		return Result;
	}
}

FText PrismNumberText::Format(double Value, int32 Decimals, bool bGrouping)
{
	FNumberFormattingOptions Options;
	Options.SetUseGrouping(bGrouping);
	Options.SetRoundingMode(ERoundingMode::HalfFromZero);
	Options.SetMinimumFractionalDigits(FMath::Clamp(Decimals, 0, MaxDecimals));
	Options.SetMaximumFractionalDigits(FMath::Clamp(Decimals, 0, MaxDecimals));
	return FText::AsNumber(Value, &Options);
}

FText PrismNumberText::Wrap(const FText& Format, const FText& Number)
{
	if (Format.IsEmpty())
	{
		return Number;
	}
	FFormatNamedArguments Arguments;
	Arguments.Add(TEXT("Value"), Number);
	return FText::Format(Format, Arguments);
}

bool PrismNumberText::Parse(const FString& Text, bool bDecimals, double& OutValue)
{
	using namespace PrismNumberTextPrivate;
	FString Number = Text.TrimStartAndEnd();
	const FDecimalNumberFormattingRules& Rules = GetRules();
	if (!bDecimals)
	{
		Number = RemoveGrouping(Number, Rules.GroupingSeparatorCharacter);
	}
	Number.ReplaceCharInline(Rules.DecimalSeparatorCharacter, TEXT('.'));
	Number.ReplaceCharInline(TEXT(','), TEXT('.'));
	double Typed = 0.0;
	if (Number.IsEmpty() || !LexTryParseString(Typed, *Number) || !FMath::IsFinite(Typed))
	{
		return false;
	}
	OutValue = Typed;
	return true;
}

bool PrismNumberText::IsTypedCharValid(TCHAR Character, bool bDecimals)
{
	return FChar::IsDigit(Character) || Character == TEXT('-') || Character == TEXT('+')
		|| (bDecimals && (Character == TEXT('.') || Character == TEXT(',') || Character == PrismNumberTextPrivate::GetRules().DecimalSeparatorCharacter));
}

float PrismNumberText::MeasureWidest(TConstArrayView<FText> Samples, const FSlateFontInfo& Font)
{
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	TCHAR WidestDigit = TEXT('0');
	float WidestDigitWidth = 0.f;
	for (TCHAR Digit = TEXT('0'); Digit <= TEXT('9'); ++Digit)
	{
		const float DigitWidth = FontMeasure->Measure(FString::Chr(Digit), Font).X;
		if (DigitWidth > WidestDigitWidth)
		{
			WidestDigitWidth = DigitWidth;
			WidestDigit = Digit;
		}
	}
	float Width = 0.f;
	for (const FText& Each : Samples)
	{
		FString Sample = Each.ToString();
		for (TCHAR& Character : Sample)
		{
			Character = FChar::IsDigit(Character) ? WidestDigit : Character;
		}
		Width = FMath::Max(Width, static_cast<float>(FontMeasure->Measure(Sample, Font).X));
	}
	return FMath::CeilToFloat(Width);
}
