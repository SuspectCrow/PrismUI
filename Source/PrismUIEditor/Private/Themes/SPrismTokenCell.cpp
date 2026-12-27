#include "Themes/SPrismTokenCell.h"

#include "Core/PrismTheme.h"
#include "DetailLayoutBuilder.h"
#include "Editor.h"
#include "Framework/Application/SlateApplication.h"
#include "Gradient/PrismGradientModel.h"
#include "Gradient/SPrismGradientStrip.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Layout/PrismNumberBox.h"
#include "Layout/PrismRowParts.h"
#include "PrismEditorStyle.h"
#include "ScopedTransaction.h"
#include "Slate/DeferredCleanupSlateBrush.h"
#include "Sound/SoundBase.h"
#include "Styles/PrismGradientPreset.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Themes/PrismThemeFamily.h"
#include "Themes/PrismTokenAssetBox.h"
#include "Themes/PrismTokenEditorModel.h"
#include "Themes/SPrismAliasPicker.h"
#include "Tokens/PrismColorValue.h"
#include "Tokens/PrismTokenParts.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismTokenCellPrivate
{
	/** A parent's values, which are only read. */
	constexpr float Faint = 0.45f;
	constexpr float BoxHeight = 22.f;
	constexpr float PictureSize = 18.f;
	constexpr int32 InheritedFontSize = 8;
	constexpr float SwatchSize = 14.f;
	constexpr float DiamondSize = 10.f;
	constexpr float BindSize = 14.f;
	constexpr float Gap = 5.f;
	/** As long as the engine lights up a row of the Details panel. */
	constexpr float PulseSeconds = 0.5f;
	constexpr float PulseOpacity = 0.6f;

	/** Opens the colour picker for a token. */
	TFunction<void(const TSharedRef<SWidget>&)> MakePick(const TSharedRef<FPrismThemeTokenEdit>& Edit, const FPrismTokenTable& Table, const TWeakObjectPtr<UPrismTheme>& Weak, FName Name)
	{
		return [Edit, Weak, Kind = &Table, Name](const TSharedRef<SWidget>& Parent)
		{
			const UPrismTheme* Edited = Weak.Get();
			if (!Edited)
			{
				return;
			}
			// Not of the cell: the picker's window stays when the table shows something else.
			const TSharedRef<bool> bDragging = MakeShared<bool>(false);
			const bool bFromParent = PrismThemeTokens::GetSource(*Kind, *Edited, Name) == EPrismTokenSource::Parent;
			FPrismColorPickerArgs Picker;
			Picker.Color = Edited->GetColor(Name);
			Picker.Begin = [Edit, bDragging]() { *bDragging = true; Edit->Begin(); };
			Picker.End = [Edit, bDragging]() { *bDragging = false; Edit->End(); };
			Picker.Set = [Edit, bDragging, bFromParent, Weak, Kind, Name, First = Picker.Color](const FLinearColor& Color)
			{
				UPrismTheme* Now = Weak.Get();
				if (!Now)
				{
					return;
				}
				if (bFromParent && Color == First && !*bDragging)
				{
					// Cancel: the theme had no value of its own.
					PrismThemeTokens::Remove(*Kind, *Now, Name);
				}
				else if (Now->GetColor(Name) != Color)
				{
					Edit->Set(&Color);
				}
			};
			PrismColorValue::OpenPicker(MoveTemp(Picker), Parent);
		};
	}
}

void SPrismTokenCell::Construct(const FArguments&, const TSharedRef<FPrismTokenEditorModel>& InModel, UPrismTheme& InTheme, FName InToken)
{
	Model = InModel;
	Table = &InModel->GetTable();
	Theme = &InTheme;
	Token = InToken;
	bReadOnly = !InModel->CanEdit(InTheme);
	Pulse.AddCurve(0.f, PrismTokenCellPrivate::PulseSeconds, ECurveEaseFunction::CubicInOut);
	if (bReadOnly)
	{
		SetToolTipText(LOCTEXT("ReadOnlyTip", "The parent's value, only to read here. Write your own in the Current Theme column. To change it for every theme, open the parent from the arrow on its heading."));
	}
	InModel->OnValuesChanged.AddSP(this, &SPrismTokenCell::Refresh);
	Refresh();
}

TSharedRef<FPrismThemeTokenEdit> SPrismTokenCell::MakeEdit() const
{
	return MakeShared<FPrismThemeTokenEdit>(*Table, *Theme, Token);
}

bool SPrismTokenCell::IsActive() const
{
	return HasFocusedDescendants() || (Model->GetCellTheme() == Theme.Get() && Model->GetCellToken() == Token);
}

void SPrismTokenCell::Refresh()
{
	const UPrismTheme* Shown = Theme.Get();
	if (!Shown)
	{
		return;
	}
	Source = PrismThemeTokens::GetSource(*Table, *Shown, Token);
	bHasParentValue = PrismThemeTokens::HasParentValue(*Table, *Shown, Token);
	Preview = PrismTokens::Describe(*Table->Kind, *Shown, Token);

	const void* Value = PrismThemeTokens::FindValue(*Table, *Shown, Token);
	if (Table->AssetClass && Value)
	{
		const FSoftObjectPtr& Asset = *static_cast<const FSoftObjectPtr*>(Value);
		if (Table->IsIcon() && Asset.ToSoftObjectPath() != PicturePath)
		{
			PicturePath = Asset.ToSoftObjectPath();
			FSlateBrush Brush;
			Brush.SetResourceObject(Asset.LoadSynchronous());
			Brush.ImageSize = FVector2f(PrismTokenCellPrivate::PictureSize);
			Picture = Brush.GetResourceObject() ? FDeferredCleanupSlateBrush::CreateBrush(Brush).ToSharedPtr() : nullptr;
		}
		if (Table->AssetClass == UPrismGradientPreset::StaticClass())
		{
			const UPrismGradientPreset* Preset = Cast<UPrismGradientPreset>(Asset.LoadSynchronous());
			Gradient = Gradient.IsValid() ? Gradient : MakeShared<FPrismGradientModel>();
			Gradient->SetGradient(Preset ? Preset->Stops : TArray<FPrismGradientStop>(), !Preset || Preset->bBlendLikeFigma, Shown);
		}
	}

	const EContent Now = Source == EPrismTokenSource::Missing ? EContent::Missing
		: Source == EPrismTokenSource::Parent && !bReadOnly ? EContent::Inherited : Value ? EContent::Value : EContent::Alias;
	if (Now != Content)
	{
		Content = Now;
		// Shown as it is, not greyed out: only the mouse does not reach it.
		const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			[
				SNew(SBox).Visibility(bReadOnly ? EVisibility::HitTestInvisible : EVisibility::SelfHitTestInvisible)[MakeContent()]
			];
		if (Table->AssetClass)
		{
			Line->AddSlot().AutoWidth().VAlign(VAlign_Center)[MakeAssetButtons()];
		}
		ChildSlot[Line];
	}
}

TSharedRef<SWidget> SPrismTokenCell::MakeContent()
{
	using namespace PrismTokenCellPrivate;
	if (Content == EContent::Missing && bReadOnly)
	{
		return SNew(SBox)
			.VAlign(VAlign_Center)
			.Padding(8.f, 0.f)
			[
				SNew(STextBlock).Text(INVTEXT("-")).Font(IDetailLayoutBuilder::GetDetailFont()).ColorAndOpacity(FSlateColor::UseSubduedForeground())
			];
	}
	if (Content == EContent::Missing)
	{
		return SNew(SBox)
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			.Padding(4.f, 0.f)
			[
				PrismRowParts::MakeIconButton(FAppStyle::GetBrush("Icons.Plus"),
					FText::Format(LOCTEXT("AddHereTip", "{0} is in neither this theme nor its parents, so widgets that use it fall back. Click to write it here."), FText::FromName(Token)),
					[this]() { AddHere(); })
			];
	}
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetNoBrush())
			.Padding(0.f)
			.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, bReadOnly ? Faint : 1.f))
			[
				Content == EContent::Inherited ? MakeInherited() : MakeValue()
			]
		];
	if (Table->Aliases && (Content == EContent::Value || Content == EContent::Inherited) && !bReadOnly)
	{
		const TSharedRef<SComboButton> Bind = MakeAliasButton(
			SNew(SBox)
			.Padding(FMargin(Gap, 0.f, 0.f, 0.f))
			[
				SNew(SImage)
				.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::TokenEmpty))
				.DesiredSizeOverride(FVector2D(BindSize))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			],
			LOCTEXT("MakeAliasTip", "Make it an alias: it takes the value of another token and follows it"), /*bDetach*/ false);
		Bind->SetVisibility(TAttribute<EVisibility>::CreateLambda([this, Weak = TWeakPtr<SComboButton>(Bind)]()
		{
			const TSharedPtr<SComboButton> Button = Weak.Pin();
			return IsHovered() || (Button.IsValid() && Button->IsOpen()) ? EVisibility::Visible : EVisibility::Hidden;
		}));
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Bind];
	}
	Row->AddSlot()
	.AutoWidth()
	.VAlign(VAlign_Center)
	[
		SNew(SBox)
		.Visibility_Lambda([this]() { return Source == EPrismTokenSource::Own && bHasParentValue && !bReadOnly ? EVisibility::Visible : EVisibility::Hidden; })
		[
			PrismRowParts::MakeIconButton(FAppStyle::GetBrush("PropertyWindow.DiffersFromDefault"),
				LOCTEXT("GiveBackTip", "Give it back to the parent: this theme's value goes and the parent's counts again"), [this]() { GiveBack(); })
		]
	];
	return SNew(SBorder)
		.BorderImage_Lambda([this]() { return IsActive() ? PrismEditorStyle::GetBrush(PrismEditorStyle::CellActive) : FAppStyle::GetNoBrush(); })
		.Padding(FMargin(3.f, 2.f))
		.VAlign(VAlign_Center)
		[
			Row
		];
}

TSharedRef<SWidget> SPrismTokenCell::MakeValue()
{
	using namespace PrismTokenCellPrivate;
	if (Content == EContent::Alias)
	{
		const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		if (Table->IsColor())
		{
			Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)
			[
				PrismTokenParts::MakeSwatch(TAttribute<FLinearColor>::CreateLambda([this]() { return Preview.Color.Get(FLinearColor::Transparent); }), SwatchSize)
			];
		}
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)
		[
			SNew(SImage)
			.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::Token))
			.DesiredSizeOverride(FVector2D(DiamondSize))
			.ColorAndOpacity(PrismEditorStyle::Purple)
		];
		Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text_Lambda([this]() { return FText::FromName(Preview.AliasOf); })
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
			.ColorAndOpacity(PrismEditorStyle::ChipText)
		];
		return MakeAliasButton(
			SNew(SBox)
			.HeightOverride(BoxHeight)
			[
				SNew(SBorder)
				.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::Chip))
				.Padding(FMargin(8.f, 0.f))
				.VAlign(VAlign_Center)
				[
					Line
				]
			],
			LOCTEXT("AliasTip", "An alias: it follows the token named here. Click to follow another or to give it a value of its own."), /*bDetach*/ true);
	}
	return Table->IsColor() ? MakeColor() : Table->IsNumber() ? MakeNumber() : Table->AssetClass ? MakeAsset() : MakeStruct();
}

TSharedRef<SWidget> SPrismTokenCell::MakeInherited()
{
	using namespace PrismTokenCellPrivate;
	const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
	if (Table->IsColor())
	{
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)
		[
			PrismTokenParts::MakeSwatch(TAttribute<FLinearColor>::CreateLambda([this]() { return Preview.Color.Get(FLinearColor::Transparent); }), SwatchSize)
		];
	}
	if (Table->IsIcon())
	{
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)[MakePicture()];
	}
	Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)
	[
		SNew(STextBlock)
		.Text(LOCTEXT("FromParent", "From Parent"))
		.Font(FCoreStyle::GetDefaultFontStyle("Italic", InheritedFontSize))
		.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
		.ColorAndOpacity(FSlateColor::UseSubduedForeground())
	];
	Line->AddSlot().AutoWidth().VAlign(VAlign_Center)
	[
		SNew(SImage)
		.Image(FAppStyle::GetBrush("Icons.Link"))
		.DesiredSizeOverride(FVector2D(DiamondSize))
		.ColorAndOpacity(FSlateColor::UseSubduedForeground())
	];
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.ContentPadding(FMargin(6.f, 0.f))
			.ToolTipText(this, &SPrismTokenCell::GetInheritedTooltip)
			.OnClicked(this, &SPrismTokenCell::OnInheritedClicked)
			[
				SNew(SBox).HeightOverride(BoxHeight).VAlign(VAlign_Center)[Line]
			]
		];
	if (Table->AssetClass == USoundBase::StaticClass())
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			PrismTokenParts::MakePlayButton([this]() { return Preview.Sound; })
		];
	}
	return Row;
}

FReply SPrismTokenCell::OnInheritedClicked()
{
	if (Table->IsStruct())
	{
		// Its first edit at the right of the table makes it the theme's own.
		Model->SelectCell(Theme.Get(), Token);
	}
	else if (Table->IsColor())
	{
		PrismTokenCellPrivate::MakePick(MakeEdit(), *Table, Theme, Token)(AsShared());
	}
	else
	{
		Override();
	}
	return FReply::Handled();
}

FText SPrismTokenCell::GetInheritedTooltip() const
{
	const UPrismTheme* Shown = Theme.Get();
	const UPrismTheme* From = nullptr;
	for (const UPrismTheme* Parent : Shown ? PrismThemeFamily::GetParents(*Shown) : TArray<UPrismTheme*>())
	{
		// The nearest one counts, and the highest comes first.
		From = PrismThemeTokens::GetSource(*Table, *Parent, Token) == EPrismTokenSource::Own ? Parent : From;
	}
	return From ? FText::Format(LOCTEXT("FromParentTip", "{0}, from {1}. Click to give this theme a value of its own; {1} stays as it is."), Preview.Text, PrismThemeFamily::GetTitle(*From)) : FText::GetEmpty();
}

TSharedRef<SWidget> SPrismTokenCell::MakePicture()
{
	using namespace PrismTokenCellPrivate;
	return SNew(SBox)
		.WidthOverride(PictureSize)
		.HeightOverride(PictureSize)
		[
			SNew(SImage).Image_Lambda([this]() { return Picture.IsValid() ? Picture->GetSlateBrush() : FAppStyle::GetNoBrush(); })
		];
}

TSharedRef<SWidget> SPrismTokenCell::MakeColor()
{
	const TSharedRef<FPrismThemeTokenEdit> Edit = MakeEdit();
	FPrismColorBoxArgs Args;
	Args.Color = TAttribute<TOptional<FLinearColor>>::CreateLambda([this]() { return Preview.Color; });
	Args.Set = [Edit](const FLinearColor& Color) { Edit->Set(&Color); };
	Args.Pick = PrismTokenCellPrivate::MakePick(Edit, *Table, Theme, Token);
	return PrismColorValue::MakeColorBox(MoveTemp(Args));
}

TSharedRef<SWidget> SPrismTokenCell::MakeNumber()
{
	const TSharedRef<FPrismThemeTokenEdit> Edit = MakeEdit();
	FPrismNumberBoxArgs Args;
	Args.Value = TAttribute<TOptional<float>>::CreateLambda([this]() { return Preview.Number; });
	Args.Tooltip = LOCTEXT("NumberTip", "Type a number or drag it");
	Args.Begin = [Edit]() { Edit->Begin(); };
	Args.End = [Edit]() { Edit->End(); };
	Args.Set = [Edit](float Number) { Edit->Set(&Number); };
	return PrismNumberBox::Make(MoveTemp(Args));
}

TSharedRef<SWidget> SPrismTokenCell::MakeAsset()
{
	using namespace PrismTokenCellPrivate;
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	if (Table->IsIcon())
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)
		[
			MakePicture()
		];
	}
	if (Gradient.IsValid())
	{
		Row->AddSlot().FillWidth(0.6f).VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)
		[
			SNew(SBox).HeightOverride(PictureSize)[SNew(SPrismGradientStrip, Gradient.ToSharedRef())]
		];
	}
	const TSharedRef<FPrismThemeTokenEdit> Edit = MakeEdit();
	Row->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)
	[
		PrismTokenAssetBox::Make(*Table,
			TAttribute<FString>::CreateLambda([this]() { return GetAsset().ToString(); }),
			[Edit](const FSoftObjectPath& Path)
			{
				const FSoftObjectPtr Chosen(Path);
				Edit->Set(&Chosen);
			})
	];
	if (Table->AssetClass == USoundBase::StaticClass())
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			PrismTokenParts::MakePlayButton([this]() { return Preview.Sound; })
		];
	}
	return Row;
}

TSharedRef<SWidget> SPrismTokenCell::MakeAssetButtons()
{
	return SNew(SHorizontalBox)
		.Visibility_Lambda([this]() { return IsHovered() && !GetAsset().IsNull() ? EVisibility::SelfHitTestInvisible : EVisibility::Hidden; })
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			PrismRowParts::MakeIconButton(FAppStyle::GetBrush("Icons.BrowseContent"), LOCTEXT("BrowseAssetTip", "Show the asset in the Content Browser"), [this]() { BrowseToAsset(); })
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			PrismRowParts::MakeIconButton(FAppStyle::GetBrush("Icons.Edit"), LOCTEXT("OpenAssetTip", "Open the asset in its own window. A change there shows everywhere the asset is used."), [this]() { OpenAsset(); })
		];
}

FSoftObjectPath SPrismTokenCell::GetAsset() const
{
	const UPrismTheme* Shown = Theme.Get();
	const void* Value = Shown && Table->AssetClass ? PrismThemeTokens::FindValue(*Table, *Shown, Token) : nullptr;
	return Value ? static_cast<const FSoftObjectPtr*>(Value)->ToSoftObjectPath() : FSoftObjectPath();
}

void SPrismTokenCell::OpenAsset() const
{
	if (UObject* Asset = GetAsset().TryLoad())
	{
		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Asset);
	}
}

void SPrismTokenCell::BrowseToAsset() const
{
	if (UObject* Asset = GetAsset().TryLoad())
	{
		TArray<UObject*> Assets = { Asset };
		GEditor->SyncBrowserToObjects(Assets);
	}
}

TSharedRef<SWidget> SPrismTokenCell::MakeStruct()
{
	using namespace PrismTokenCellPrivate;
	return SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), "NoBorder")
		.ContentPadding(0.f)
		.ToolTipText(LOCTEXT("StructTip", "Click to edit it at the right of the table"))
		.OnClicked_Lambda([this]()
		{
			Model->SelectCell(Theme.Get(), Token);
			return FReply::Handled();
		})
		[
			SNew(SBox)
			.HeightOverride(BoxHeight)
			[
				SNew(SBorder)
				.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::Field))
				.Padding(FMargin(6.f, 0.f))
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return Preview.Text; })
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
				]
			]
		];
}

TSharedRef<SComboButton> SPrismTokenCell::MakeAliasButton(const TSharedRef<SWidget>& InContent, const FText& Tooltip, bool bDetach)
{
	const TSharedRef<SComboButton> Button = SNew(SComboButton)
		.ButtonStyle(FAppStyle::Get(), "NoBorder")
		.ContentPadding(0.f)
		.HasDownArrow(false)
		.ToolTipText(Tooltip)
		.ButtonContent()
		[
			InContent
		];
	AliasButton = Button;
	Button->SetOnGetMenuContent(FOnGetContent::CreateSPLambda(this, [this, bDetach]() -> TSharedRef<SWidget>
	{
		const UPrismTheme* Edited = Theme.Get();
		if (!Edited)
		{
			return SNullWidget::NullWidget;
		}
		// The menu goes before the write: that can put other controls in the button's place.
		const auto Close = [this]()
		{
			if (const TSharedPtr<SComboButton> Open = AliasButton.Pin())
			{
				Open->SetIsOpen(false);
			}
		};
		const TSharedRef<SPrismAliasPicker> Picker = SNew(SPrismAliasPicker, *Table, *Edited, Token)
			.OnChosen(SPrismAliasPicker::FOnChosen::CreateSPLambda(this, [this, Close](FName Target)
			{
				Close();
				if (UPrismTheme* Now = Theme.Get())
				{
					PrismThemeTokens::SetAlias(*Table, *Now, Token, Target);
				}
			}))
			.OnDetach(bDetach ? FSimpleDelegate::CreateSPLambda(this, [this, Close]()
			{
				Close();
				Override();
			}) : FSimpleDelegate());
		if (const TSharedPtr<SComboButton> Open = AliasButton.Pin())
		{
			Open->SetMenuContentWidgetToFocus(Picker->GetSearchBox());
		}
		return Picker;
	}));
	return Button;
}

void SPrismTokenCell::Override()
{
	if (Preview.Color.IsSet())
	{
		const FLinearColor Color = *Preview.Color;
		MakeEdit()->Set(&Color);
	}
	else if (Preview.Number.IsSet())
	{
		const float Number = *Preview.Number;
		MakeEdit()->Set(&Number);
	}
	else if (const UPrismTheme* Edited = Theme.Get())
	{
		if (const void* Value = PrismThemeTokens::FindValue(*Table, *Edited, Token))
		{
			MakeEdit()->Set(Value);
		}
	}
}

FReply SPrismTokenCell::OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	// Before the boxes and buttons in the cell, which take the mouse for themselves.
	const FKey Button = Event.GetEffectingButton();
	if (!Event.IsShiftDown() || (Button != EKeys::RightMouseButton && (Button != EKeys::LeftMouseButton || bReadOnly)))
	{
		return FReply::Unhandled();
	}
	if (HasFocusedDescendants())
	{
		// A number being typed is written now, not over the pasted one later.
		FSlateApplication::Get().ClearKeyboardFocus(EFocusCause::Mouse);
	}
	Pressed = Button;
	return FReply::Handled().CaptureMouse(AsShared());
}

FReply SPrismTokenCell::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!Pressed.IsValid() || Event.GetEffectingButton() != Pressed)
	{
		return FReply::Unhandled();
	}
	const bool bCopy = Pressed == EKeys::RightMouseButton;
	Pressed = FKey();
	UPrismTheme* Shown = Theme.Get();
	if (Shown && Geometry.IsUnderLocation(Event.GetScreenSpacePosition()))
	{
		FString Text;
		bool bDone = false;
		if (bCopy)
		{
			Text = PrismThemeTokens::ExportToken(*Table, *Shown, Token);
			bDone = !Text.IsEmpty();
			if (bDone)
			{
				FPlatformApplicationMisc::ClipboardCopy(*Text);
			}
		}
		else
		{
			FPlatformApplicationMisc::ClipboardPaste(Text);
			bDone = PrismThemeTokens::ImportToken(*Table, *Shown, Token, Text);
		}
		if (bDone)
		{
			Pulse.Play(AsShared());
		}
	}
	return FReply::Handled().ReleaseMouseCapture();
}

int32 SPrismTokenCell::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& Elements, int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const int32 Layer = SCompoundWidget::OnPaint(Args, Geometry, CullingRect, Elements, LayerId, Style, bParentEnabled);
	if (!Pulse.IsPlaying())
	{
		return Layer;
	}
	const FLinearColor Light = FAppStyle::Get().GetSlateColor("Colors.Hover2").GetSpecifiedColor().CopyWithNewOpacity(PrismTokenCellPrivate::PulseOpacity * (1.f - Pulse.GetLerp()));
	FSlateDrawElement::MakeBox(Elements, Layer + 1, Geometry.ToPaintGeometry(), FAppStyle::GetBrush("WhiteBrush"), ESlateDrawEffect::None, Light);
	return Layer + 1;
}

void SPrismTokenCell::GiveBack()
{
	if (UPrismTheme* Edited = Theme.Get())
	{
		PrismThemeTokens::Remove(*Table, *Edited, Token);
	}
}

void SPrismTokenCell::AddHere()
{
	const void* Value = nullptr;
	FPrismTokenPreview Other;
	for (const UPrismTheme* Column : Model->GetColumns())
	{
		Other = PrismTokens::Describe(*Table->Kind, *Column, Token);
		if (Other.bFound)
		{
			// An alias of another theme can lead to a name this one does not have: its colour or number is taken.
			Value = Other.Color.IsSet() ? static_cast<const void*>(&Other.Color.GetValue())
				: Other.Number.IsSet() ? static_cast<const void*>(&Other.Number.GetValue())
				: PrismThemeTokens::FindValue(*Table, *Column, Token);
			break;
		}
	}
	MakeEdit()->Set(Value);
}

#undef LOCTEXT_NAMESPACE
