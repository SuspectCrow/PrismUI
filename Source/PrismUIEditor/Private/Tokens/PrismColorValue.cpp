#include "Tokens/PrismColorValue.h"

#include "DetailLayoutBuilder.h"
#include "PrismEditorStyle.h"
#include "PropertyHandle.h"
#include "Tokens/PrismDragEdit.h"
#include "Tokens/PrismTokenKind.h"
#include "Tokens/PrismTokenParts.h"
#include "Widgets/Colors/SColorPicker.h"
#include "Widgets/Input/NumericTypeInterface.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "PrismColorValue"

namespace PrismColorValuePrivate
{
	constexpr float BoxHeight = 22.f;
	constexpr float SwatchSize = 14.f;
	constexpr float PercentWidth = 58.f;
	constexpr float Percent = 100.f;
	/** Half of the last digit shown: closer than this, the text did not change, and leaving the box must not round the value. */
	constexpr float PercentTolerance = 0.0005f;

	/** Unset while the selected objects have different colours. */
	TOptional<FLinearColor> ReadColor(const IPropertyHandle& Handle)
	{
		FString Text;
		FLinearColor Color;
		if (Handle.GetValueAsFormattedString(Text, PPF_None) != FPropertyAccess::Success || !Color.InitFromString(Text))
		{
			return {};
		}
		return Color;
	}

	TOptional<float> ReadNumber(const IPropertyHandle& Handle)
	{
		float Number = 0.f;
		return Handle.GetValue(Number) == FPropertyAccess::Success ? Number : TOptional<float>();
	}

	/** Shows 30% and reads 30 or 30%. */
	struct FPercentInterface : TDefaultNumericTypeInterface<float>
	{
		virtual FString ToString(const float& Value) const override
		{
			return TDefaultNumericTypeInterface<float>::ToString(Value) + TEXT("%");
		}

		virtual TOptional<float> FromString(const FString& Text, const float& Existing) override
		{
			return TDefaultNumericTypeInterface<float>::FromString(Text.Replace(TEXT("%"), TEXT("")), Existing);
		}

		virtual bool IsCharacterValid(TCHAR Character) const override
		{
			return Character == TEXT('%') || TDefaultNumericTypeInterface<float>::IsCharacterValid(Character);
		}
	};

	/** The picker's callbacks own the edit: the row can be rebuilt while the picker's window stays open. */
	void OpenPicker(const TSharedRef<IPropertyHandle>& Handle, const TSharedRef<SWidget>& Parent)
	{
		const TSharedRef<FPrismDragEdit> Edit = MakeShared<FPrismDragEdit>(Handle);
		TArray<FString> Before;
		Handle->GetPerObjectValues(Before);

		FColorPickerArgs Args;
		Args.bUseAlpha = true;
		Args.InitialColor = ReadColor(*Handle).Get(FLinearColor::White);
		Args.ParentWidget = Parent;
		Args.OnInteractivePickBegin = FSimpleDelegate::CreateLambda([Edit]() { Edit->Begin(); });
		Args.OnInteractivePickEnd = FSimpleDelegate::CreateLambda([Edit]() { Edit->End(); });
		Args.OnColorCommitted = FOnLinearColorValueChanged::CreateLambda([Edit](FLinearColor Color) { Edit->Set(Color.ToString()); });
		Args.OnColorPickerCancelled = FOnColorPickerCancelled::CreateLambda([Edit, Before](FLinearColor)
		{
			Edit->End();
			TArray<FString> Now;
			if (Edit->GetHandle()->GetPerObjectValues(Now) == FPropertyAccess::Success && Now != Before)
			{
				Edit->GetHandle()->SetPerObjectValues(Before);
			}
		});
		Args.OnColorPickerWindowClosed = FOnWindowClosed::CreateLambda([Edit](const TSharedRef<SWindow>&) { Edit->End(); });
		OpenColorPicker(Args);
	}
}

void PrismColorValue::OpenPicker(FPrismColorPickerArgs&& InArgs, const TSharedRef<SWidget>& Parent)
{
	const TSharedRef<FPrismColorPickerArgs> Edit = MakeShared<FPrismColorPickerArgs>(MoveTemp(InArgs));
	FColorPickerArgs Args;
	Args.bUseAlpha = Edit->bAlpha;
	Args.InitialColor = Edit->Color;
	Args.ParentWidget = Parent;
	Args.OnInteractivePickBegin = FSimpleDelegate::CreateLambda([Edit]() { Edit->Begin(); });
	Args.OnInteractivePickEnd = FSimpleDelegate::CreateLambda([Edit]() { Edit->End(); });
	Args.OnColorCommitted = FOnLinearColorValueChanged::CreateLambda([Edit](FLinearColor Color) { Edit->Set(Color); });
	Args.OnColorPickerCancelled = FOnColorPickerCancelled::CreateLambda([Edit](FLinearColor)
	{
		Edit->End();
		Edit->Set(Edit->Color);
	});
	Args.OnColorPickerWindowClosed = FOnWindowClosed::CreateLambda([Edit](const TSharedRef<SWindow>&) { Edit->End(); });
	OpenColorPicker(Args);
}

TSharedRef<SWidget> PrismColorValue::MakeColorBox(const TSharedRef<IPropertyHandle>& Color)
{
	return MakeColorBox(Color, [Color](const TSharedRef<SWidget>& Parent) { PrismColorValuePrivate::OpenPicker(Color, Parent); });
}

TSharedRef<SWidget> PrismColorValue::MakeColorBox(const TSharedRef<IPropertyHandle>& Color, TFunction<void(const TSharedRef<SWidget>&)> Pick)
{
	using namespace PrismColorValuePrivate;
	FPrismColorBoxArgs Args;
	Args.Color = TAttribute<TOptional<FLinearColor>>::CreateLambda([Color]() { return ReadColor(*Color); });
	Args.Set = [Color](const FLinearColor& Typed) { Color->SetValueFromFormattedString(Typed.ToString()); };
	Args.Pick = MoveTemp(Pick);
	return MakeColorBox(MoveTemp(Args));
}

TSharedRef<SWidget> PrismColorValue::MakeColorBox(FPrismColorBoxArgs&& Args)
{
	using namespace PrismColorValuePrivate;
	const TAttribute<TOptional<FLinearColor>> Color = MoveTemp(Args.Color);
	const auto GetHex = [Color]()
	{
		const TOptional<FLinearColor> Current = Color.Get();
		return Current.IsSet() ? FText::FromString(PrismTokens::ToHex(*Current)) : FText::GetEmpty();
	};

	const TSharedRef<SBorder> Swatch = SNew(SBorder)
		.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::Field))
		.Padding(0.f)
		.Cursor(EMouseCursor::Hand)
		.ToolTipText(LOCTEXT("SwatchTip", "Click to pick a colour"))
		[
			PrismTokenParts::MakeSwatch(TAttribute<FLinearColor>::CreateLambda([Color]() { return Color.Get().Get(FLinearColor::Transparent); }), SwatchSize)
		];
	Swatch->SetOnMouseButtonDown(FPointerEventHandler::CreateLambda([Pick = MoveTemp(Args.Pick), Weak = TWeakPtr<SWidget>(Swatch)](const FGeometry&, const FPointerEvent& Event)
	{
		const TSharedPtr<SWidget> Parent = Weak.Pin();
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Parent.IsValid())
		{
			return FReply::Unhandled();
		}
		Pick(Parent.ToSharedRef());
		return FReply::Handled();
	}));

	return SNew(SBox)
		.HeightOverride(BoxHeight)
		[
			SNew(SBorder)
			.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::Field))
			.Padding(FMargin(6.f, 0.f))
			.VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, 6.f, 0.f)
				[
					Swatch
				]
				+ SHorizontalBox::Slot()
				.VAlign(VAlign_Center)
				[
					SNew(SEditableText)
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.Text_Lambda(GetHex)
					.HintText(LOCTEXT("Several", "Multiple Values"))
					.ToolTipText(LOCTEXT("HexTip", "The colour's sRGB hex, as in Figma: RRGGBB, or RRGGBBAA with its own alpha."))
					.SelectAllTextWhenFocused(true)
					.RevertTextOnEscape(true)
					.OnTextCommitted_Lambda([Set = MoveTemp(Args.Set), GetHex](const FText& Text, ETextCommit::Type Type)
					{
						// Text that did not change is not written: hex is coarser than the colour, and leaving the box must not round it.
						const TOptional<FLinearColor> Typed = PrismTokens::FromHex(Text.ToString());
						if (Type != ETextCommit::OnCleared && Typed.IsSet() && !Text.EqualTo(GetHex()))
						{
							Set(*Typed);
						}
					})
				]
			]
		];
}

TSharedRef<SWidget> PrismColorValue::MakePercentBox(const TSharedRef<IPropertyHandle>& Value)
{
	using namespace PrismColorValuePrivate;
	const TSharedRef<FPrismDragEdit> Edit = MakeShared<FPrismDragEdit>(Value);
	FPrismPercentBoxArgs Args;
	Args.Value = TAttribute<TOptional<float>>::CreateLambda([Value]() { return ReadNumber(*Value); });
	Args.Tooltip = LOCTEXT("OpacityTip", "Opacity: multiplies the alpha of the token or the colour");
	Args.Begin = [Edit]() { Edit->Begin(); };
	Args.End = [Edit]() { Edit->End(); };
	Args.Set = [Edit](float Share) { Edit->Set(LexToString(Share)); };
	return MakePercentBox(MoveTemp(Args));
}

TSharedRef<SWidget> PrismColorValue::MakePercentBox(FPrismPercentBoxArgs&& InArgs)
{
	using namespace PrismColorValuePrivate;
	const TSharedRef<FPrismPercentBoxArgs> Args = MakeShared<FPrismPercentBoxArgs>(MoveTemp(InArgs));
	const TSharedRef<FPercentInterface> Interface = MakeShared<FPercentInterface>();
	Interface->SetMinFractionalDigits(0);
	Interface->SetMaxFractionalDigits(1);
	const auto Write = [Args](float Shown)
	{
		const float Share = Args->bClamped ? FMath::Clamp(Shown / Percent, 0.f, 1.f) : Shown / Percent;
		const TOptional<float> Current = Args->Value.Get();
		if (!Current.IsSet() || !FMath::IsNearlyEqual(*Current, Share, PercentTolerance))
		{
			Args->Set(Share);
		}
	};
	const TOptional<float> Least = Args->bClamped ? 0.f : TOptional<float>();
	const TOptional<float> Most = Args->bClamped ? Percent : TOptional<float>();

	return SNew(SBox)
		.WidthOverride(PercentWidth)
		.HeightOverride(BoxHeight)
		[
			SNew(SNumericEntryBox<float>)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.ToolTipText(Args->Tooltip)
			.TypeInterface(Interface)
			.AllowSpin(true)
			.MinValue(Least)
			.MaxValue(Most)
			.MinSliderValue(Least)
			.MaxSliderValue(Most)
			// Without both ends the drag has no length to go by: one pixel is one percent.
			.LinearDeltaSensitivity(Args->bClamped ? 0 : 1)
			.MinFractionalDigits(0)
			.MaxFractionalDigits(1)
			.Delta(1.f)
			.Value_Lambda([Args]()
			{
				const TOptional<float> Current = Args->Value.Get();
				return Current.IsSet() ? *Current * Percent : TOptional<float>();
			})
			.OnBeginSliderMovement_Lambda([Args]() { Args->Begin(); })
			.OnEndSliderMovement_Lambda([Args](float) { Args->End(); })
			.OnValueChanged_Lambda(Write)
			.OnValueCommitted_Lambda([Write](float Shown, ETextCommit::Type) { Write(Shown); })
		];
}

#undef LOCTEXT_NAMESPACE
