#include "Tokens/PrismTokenParts.h"

#include "Core/PrismTheme.h"
#include "DetailLayoutBuilder.h"
#include "Editor.h"
#include "InputCoreTypes.h"
#include "PrismEditorStyle.h"
#include "Sound/SoundBase.h"
#include "Styling/AppStyle.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/SPrismTokenPicker.h"
#include "Widgets/Colors/SColorBlock.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismTokenParts"

namespace PrismTokenPartsPrivate
{
	constexpr float ChipHeight = 22.f;
	constexpr float SwatchSize = 14.f;
	constexpr float DiamondSize = 10.f;
	constexpr float BindSize = 14.f;
	constexpr float PlaySize = 12.f;
	constexpr float Gap = 6.f;
	/** The chip's own value keeps clear of the play button on top of it. */
	constexpr float PlayRoom = 28.f;
	/** The left end of the chip, up to the diamond. */
	constexpr float ChipSwatchWidth = 25.f;
	const FVector4 SwatchCorners(3.0, 3.0, 3.0, 3.0);

	/** The button a content is in, for its hovered look. Set once the button is made. */
	using FButtonRef = TSharedRef<TWeakPtr<SComboButton>>;

	/** Takes Alt and a click before the button inside gets it. */
	class SDetachOnAltClick : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SDetachOnAltClick) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<FPrismTokenField>& InField)
		{
			Field = InField;
			ChildSlot[InArgs._Content.Widget];
		}

		virtual FReply OnPreviewMouseButtonDown(const FGeometry&, const FPointerEvent& Event) override
		{
			if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Event.IsAltDown() || !Field->HasToken() || !Field->CanEdit())
			{
				return FReply::Unhandled();
			}
			Field->Detach();
			return FReply::Handled();
		}

	private:
		TSharedPtr<FPrismTokenField> Field;
	};

	bool IsActive(const FButtonRef& Ref)
	{
		const TSharedPtr<SComboButton> Button = Ref->Pin();
		return Button.IsValid() && (Button->IsHovered() || Button->IsOpen());
	}

	bool IsMissing(const FPrismTokenField& Field)
	{
		const TOptional<FName> Token = Field.GetToken();
		return Token.IsSet() && !Token->IsNone() && !Field.GetPreview().bFound;
	}

	FText GetChipName(const FPrismTokenField& Field)
	{
		const TOptional<FName> Token = Field.GetToken();
		if (!Token.IsSet())
		{
			return LOCTEXT("Several", "Multiple Values");
		}
		return Token->IsNone() ? LOCTEXT("Pick", "Pick a token...") : FText::FromName(*Token);
	}

	/** The faint text at the end of the chip. A colour says enough with its swatch, a sound with its play button. */
	FText GetChipValue(const FPrismTokenField& Field)
	{
		const TOptional<FName> Token = Field.GetToken();
		if (!Token.IsSet() || Token->IsNone())
		{
			return FText::GetEmpty();
		}
		const FPrismTokenPreview& Preview = Field.GetPreview();
		if (!Preview.bFound)
		{
			return PrismTokenParts::GetMissingText();
		}
		if (!Preview.AliasOf.IsNone())
		{
			return FText::Format(LOCTEXT("Alias", "\u2192 {0}"), FText::FromName(Preview.AliasOf));
		}
		return Preview.Color.IsSet() || !Preview.Sound.IsNull() ? FText::GetEmpty() : Preview.Text;
	}

	FText GetChipTooltip(const FPrismTokenField& Field)
	{
		const TOptional<FName> Token = Field.GetToken();
		if (!Token.IsSet())
		{
			return LOCTEXT("SeveralTip", "The selected objects have different tokens. Click to give them all the same one.");
		}
		const FText Kind = Field.GetKind().Name;
		if (Token->IsNone())
		{
			return FText::Format(LOCTEXT("PickTip", "No {0} token. Click to pick one."), Kind);
		}
		const FText Name = FText::FromName(*Token);
		const FText Theme = FText::FromString(Field.GetTheme().GetName());
		const FPrismTokenPreview& Preview = Field.GetPreview();
		return Preview.bFound
			? FText::Format(LOCTEXT("ChipTip", "The {0} token {1}: {2} in {3}. Click to pick another, Alt+click to detach."), Kind, Name, Preview.Text, Theme)
			: FText::Format(LOCTEXT("MissingTip", "{0} has no {1} token named {2}, so the fallback is used. It may have been removed, or the name is wrong. Click to pick another."), Theme, Kind, Name);
	}

	const FSlateBrush* GetChipBrush(const FPrismTokenField& Field, bool bActive)
	{
		using namespace PrismEditorStyle;
		if (!Field.HasToken())
		{
			return GetBrush(PrismEditorStyle::Field);
		}
		return IsMissing(Field) ? GetBrush(bActive ? ChipMissingHovered : ChipMissing) : GetBrush(bActive ? ChipHovered : Chip);
	}

	FSlateColor GetChipColor(const FPrismTokenField& Field, const FLinearColor& Normal, const FLinearColor& Missing)
	{
		return Field.HasToken() ? FSlateColor(IsMissing(Field) ? Missing : Normal) : FSlateColor::UseSubduedForeground();
	}

	/** A button without a frame of its own that opens the picker for a field. */
	TSharedRef<SComboButton> MakePickerButton(const TSharedRef<FPrismTokenField>& Field, const FButtonRef& Ref, TAttribute<FText> Tooltip, const TSharedRef<SWidget>& Content)
	{
		const TSharedRef<SComboButton> Button = SNew(SComboButton)
			.ButtonStyle(FAppStyle::Get(), "NoBorder")
			.ContentPadding(FMargin(0.f))
			.HasDownArrow(false)
			.ToolTipText(MoveTemp(Tooltip))
			// Chosen or not, what was only tried goes.
			.OnMenuOpenChanged_Lambda([Field](bool bOpen)
			{
				if (!bOpen)
				{
					Field->EndTry();
				}
			})
			.ButtonContent()
			[
				Content
			];
		*Ref = Button;
		Button->SetOnGetMenuContent(FOnGetContent::CreateLambda([Field, Ref]()
		{
			const TSharedRef<SPrismTokenPicker> Picker = SNew(SPrismTokenPicker)
				.Field(Field)
				.OnDone_Lambda([Ref]()
				{
					if (const TSharedPtr<SComboButton> Open = Ref->Pin())
					{
						Open->SetIsOpen(false);
					}
				});
			if (const TSharedPtr<SComboButton> Open = Ref->Pin())
			{
				Open->SetMenuContentWidgetToFocus(Picker->GetSearchBox());
			}
			return StaticCastSharedRef<SWidget>(Picker);
		}));
		return Button;
	}
}

FText PrismTokenParts::GetMissingText()
{
	return LOCTEXT("Missing", "not in the theme");
}

TSharedRef<SWidget> PrismTokenParts::MakeSwatch(TAttribute<FLinearColor> Color, float Size)
{
	return SNew(SBox)
		.WidthOverride(Size)
		.HeightOverride(Size)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SColorBlock)
				.Color(MoveTemp(Color))
				.ShowBackgroundForAlpha(true)
				.CornerRadius(PrismTokenPartsPrivate::SwatchCorners)
				.Size(FVector2D(Size))
			]
			+ SOverlay::Slot()
			[
				SNew(SImage)
				.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::SwatchOutline))
				.Visibility(EVisibility::HitTestInvisible)
			]
		];
}

TSharedRef<SWidget> PrismTokenParts::MakePlayButton(TFunction<TSoftObjectPtr<USoundBase>()> GetSound)
{
	return SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.ContentPadding(FMargin(4.f, 0.f))
		.ToolTipText(LOCTEXT("PlayTip", "Play the sound"))
		.OnClicked_Lambda([GetSound = MoveTemp(GetSound)]()
		{
			USoundBase* Sound = GetSound().LoadSynchronous();
			if (Sound && GEditor)
			{
				GEditor->PlayPreviewSound(Sound);
			}
			return FReply::Handled();
		})
		[
			SNew(SImage)
			.Image(FAppStyle::GetBrush("Icons.Play"))
			.DesiredSizeOverride(FVector2D(PrismTokenPartsPrivate::PlaySize))
			.ColorAndOpacity(PrismEditorStyle::Purple)
		];
}

TSharedRef<SWidget> PrismTokenParts::MakeChip(const TSharedRef<FPrismTokenField>& Field)
{
	using namespace PrismTokenPartsPrivate;
	const FButtonRef Ref = MakeShared<TWeakPtr<SComboButton>>();
	const auto ShowsSound = [Field]() { return Field->GetToken().IsSet() && !Field->GetPreview().Sound.IsNull(); };

	const TSharedRef<SWidget> Content = SNew(SBox)
		.HeightOverride(ChipHeight)
		[
			SNew(SBorder)
			.BorderImage_Lambda([Field, Ref]() { return GetChipBrush(*Field, IsActive(Ref)); })
			.Padding(FMargin(8.f, 0.f))
			.VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SBox)
					.Padding(FMargin(0.f, 0.f, Gap, 0.f))
					.Visibility_Lambda([Field]() { return Field->GetShownColor().IsSet() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					[
						MakeSwatch(TAttribute<FLinearColor>::CreateLambda([Field]() { return Field->GetShownColor().Get(FLinearColor::Transparent); }), SwatchSize)
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SBox)
					.Padding(FMargin(0.f, 0.f, Gap, 0.f))
					.Visibility_Lambda([Field]() { return Field->HasToken() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					[
						SNew(SImage)
						.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::Token))
						.DesiredSizeOverride(FVector2D(DiamondSize))
						.ColorAndOpacity_Lambda([Field]() { return GetChipColor(*Field, PrismEditorStyle::Purple, PrismEditorStyle::Amber); })
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([Field]() { return GetChipName(*Field); })
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					.ColorAndOpacity_Lambda([Field]() { return GetChipColor(*Field, PrismEditorStyle::ChipText, PrismEditorStyle::AmberText); })
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SBox)
					.Padding_Lambda([ShowsSound]() { return FMargin(Gap, 0.f, ShowsSound() ? PlayRoom : 0.f, 0.f); })
					[
						SNew(STextBlock)
						.Text_Lambda([Field]() { return GetChipValue(*Field); })
						.Font(IDetailLayoutBuilder::GetDetailFont())
						.ColorAndOpacity_Lambda([Field]() { return GetChipColor(*Field, PrismEditorStyle::ChipValue, PrismEditorStyle::AmberText); })
					]
				]
			]
		];

	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SDetachOnAltClick, Field)
			[
				MakePickerButton(Field, Ref, TAttribute<FText>::CreateLambda([Field]() { return GetChipTooltip(*Field); }), Content)
			]
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Center)
		.Padding(0.f, 0.f, 4.f, 0.f)
		[
			SNew(SBox)
			.Visibility_Lambda([ShowsSound]() { return ShowsSound() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
			[
				MakePlayButton([Field]() { return Field->GetPreview().Sound; })
			]
		];
}

TSharedRef<SWidget> PrismTokenParts::MakeBindButton(const TSharedRef<FPrismTokenField>& Field, TFunction<bool()> Shows)
{
	using namespace PrismTokenPartsPrivate;
	const FButtonRef Ref = MakeShared<TWeakPtr<SComboButton>>();
	const TSharedRef<SComboButton> Button = MakePickerButton(Field, Ref,
		FText::Format(LOCTEXT("BindTip", "Bind to a {0} token of the theme"), Field->GetKind().Name),
		SNew(SBox)
		.HeightOverride(ChipHeight)
		.VAlign(VAlign_Center)
		.Padding(FMargin(Gap, 0.f, 0.f, 0.f))
		[
			SNew(SImage)
			.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::TokenEmpty))
			.DesiredSizeOverride(FVector2D(BindSize))
			.ColorAndOpacity_Lambda([Ref]() { return IsActive(Ref) ? FSlateColor(PrismEditorStyle::Purple) : FSlateColor::UseSubduedForeground(); })
		]);
	Button->SetVisibility(TAttribute<EVisibility>::CreateLambda([Field, Ref, Shows = MoveTemp(Shows)]()
	{
		// While its list is open it stays, though a token tried from it counts as one: the list would vanish with it, and
		// the token stay.
		const TSharedPtr<SComboButton> Open = Ref->Pin();
		const bool bShown = (Open.IsValid() && Open->IsOpen()) || (Shows ? Shows() : !Field->HasToken());
		return bShown ? EVisibility::Visible : EVisibility::Collapsed;
	}));
	return Button;
}

TSharedRef<SWidget> PrismTokenParts::MakeRow(const TSharedRef<FPrismTokenField>& Field, TSharedPtr<SWidget> Manual, TSharedPtr<SWidget> Always,
	TFunction<void(const TSharedRef<SWidget>&)> OnSwatch)
{
	using namespace PrismTokenPartsPrivate;
	TSharedRef<SWidget> Main = MakeChip(Field);
	if (OnSwatch)
	{
		const TSharedRef<SBorder> Swatch = SNew(SBorder)
			.BorderImage(FAppStyle::GetNoBrush())
			.Cursor(EMouseCursor::Hand)
			.ToolTipText(LOCTEXT("SwatchTip", "Click the colour to edit the fill in its window"))
			.Visibility_Lambda([Field]() { return Field->GetShownColor().IsSet() ? EVisibility::Visible : EVisibility::Collapsed; });
		Swatch->SetOnMouseButtonDown(FPointerEventHandler::CreateLambda([OnSwatch, Field, Weak = TWeakPtr<SWidget>(Swatch)](const FGeometry&, const FPointerEvent& Event)
		{
			const TSharedPtr<SWidget> Parent = Weak.Pin();
			if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Parent.IsValid())
			{
				return FReply::Unhandled();
			}
			if (Event.IsAltDown())
			{
				// As on the rest of the chip.
				Field->Detach();
				return FReply::Handled();
			}
			OnSwatch(Parent.ToSharedRef());
			return FReply::Handled();
		}));
		Main = SNew(SOverlay)
			+ SOverlay::Slot()[Main]
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			[
				SNew(SBox).WidthOverride(ChipSwatchWidth)[Swatch]
			];
	}
	if (Manual.IsValid())
	{
		Main = SNew(SWidgetSwitcher)
			.WidgetIndex_Lambda([Field]() { return Field->HasToken() ? 1 : 0; })
			+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[Manual.ToSharedRef()]
			+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[Main];
	}
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		.IsEnabled_Lambda([Field]() { return Field->CanEdit(); });
	Row->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[Main];
	if (Always.IsValid())
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Gap, 0.f, 0.f, 0.f)[Always.ToSharedRef()];
	}
	Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[MakeBindButton(Field)];
	return Row;
}

#undef LOCTEXT_NAMESPACE
