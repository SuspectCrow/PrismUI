#include "Layout/PrismNumberBox.h"

#include "DetailLayoutBuilder.h"
#include "Layout/SPrismDragHandle.h"
#include "PrismEditorStyle.h"
#include "PropertyHandle.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace PrismNumberBoxPrivate
{
	constexpr float BoxHeight = 22.f;
	constexpr float Gap = 5.f;
	constexpr int32 MaxDigits = 3;
	/** Half of the last digit shown: closer than this, the text did not change, and leaving the box must not round the value. */
	constexpr float Tolerance = 0.0005f;
}

TSharedRef<SWidget> PrismNumberBox::Make(FPrismNumberBoxArgs&& InArgs)
{
	using namespace PrismNumberBoxPrivate;
	const TSharedRef<FPrismNumberBoxArgs> Args = MakeShared<FPrismNumberBoxArgs>(MoveTemp(InArgs));
	const TSharedRef<bool> Dragging = MakeShared<bool>(false);
	const auto Write = [Args](float Number)
	{
		const TOptional<float> Current = Args->Value.Get();
		if (!Current.IsSet() || !FMath::IsNearlyEqual(*Current, Number, Tolerance))
		{
			Args->Set(Number);
		}
	};

	const TSharedRef<SWidget> Entry = SNew(SNumericEntryBox<float>)
		.Font(IDetailLayoutBuilder::GetDetailFont())
		.SpinBoxStyle(&PrismEditorStyle::GetBareSpinBoxStyle())
		.OverrideTextMargin(FMargin(0.f))
		.ToolTipTextFormat(TOptional<FTextFormat>(FTextFormat(Args->Tooltip)))
		.UndeterminedString(FText::GetEmpty())
		.AllowSpin(true)
		.AllowWheel(false)
		.Delta(1.f)
		.LinearDeltaSensitivity(1)
		.MinFractionalDigits(0)
		.MaxFractionalDigits(MaxDigits)
		.MinValue(Args->Min)
		.MaxValue(TOptional<float>())
		.MinSliderValue(TOptional<float>())
		.MaxSliderValue(TOptional<float>())
		.Value(Args->Value)
		.OnBeginSliderMovement_Lambda([Args, Dragging]()
		{
			*Dragging = true;
			Args->Begin();
		})
		.OnEndSliderMovement_Lambda([Args, Dragging](float)
		{
			*Dragging = false;
			Args->End();
		})
		.OnValueChanged_Lambda([Args, Dragging, Write](float Number)
		{
			// Without a number the box is a plain text field, and this is called for every key: only the finished text counts.
			if (*Dragging || Args->Value.Get().IsSet())
			{
				Write(Number);
			}
		})
		.OnValueCommitted_Lambda([Write](float Number, ETextCommit::Type) { Write(Number); });

	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	if (Args->Lead.IsValid())
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)[SNew(SPrismDragHandle, Args)[Args->Lead.ToSharedRef()]];
	}
	Row->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)
	[
		SNew(SOverlay)
		+ SOverlay::Slot().VAlign(VAlign_Center)[Entry]
		+ SOverlay::Slot()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(Args->Hint)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
			.Visibility_Lambda([Args, Weak = TWeakPtr<SWidget>(Entry)]()
			{
				const TSharedPtr<SWidget> Box = Weak.Pin();
				const bool bTyping = Box.IsValid() && Box->HasFocusedDescendants();
				return Args->Value.Get().IsSet() || bTyping ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
			})
		]
	];
	if (Args->Trail.IsValid())
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Args->Trail.ToSharedRef()];
	}

	return SNew(SBox)
		.HeightOverride(BoxHeight)
		.ToolTipText(Args->Tooltip)
		[
			SNew(SBorder)
			.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::Field))
			.Padding(FMargin(6.f, 0.f, 4.f, 0.f))
			.VAlign(VAlign_Center)
			[
				Row
			]
		];
}

TOptional<float> PrismNumberBox::Read(const IPropertyHandle& Handle)
{
	if (CastField<FDoubleProperty>(Handle.GetProperty()))
	{
		double Number = 0.0;
		return Handle.GetValue(Number) == FPropertyAccess::Success ? static_cast<float>(Number) : TOptional<float>();
	}
	float Number = 0.f;
	return Handle.GetValue(Number) == FPropertyAccess::Success ? Number : TOptional<float>();
}
