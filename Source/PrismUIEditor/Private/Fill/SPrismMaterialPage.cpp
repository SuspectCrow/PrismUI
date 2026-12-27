#include "Fill/SPrismMaterialPage.h"

#include "DetailLayoutBuilder.h"
#include "Editor.h"
#include "Engine/Texture.h"
#include "Fill/PrismFillEdit.h"
#include "Fill/PrismFillRows.h"
#include "Fill/PrismMaterialEdit.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Layout/PrismNumberBox.h"
#include "Layout/PrismRowParts.h"
#include "Materials/MaterialInterface.h"
#include "PrismEditorStyle.h"
#include "PropertyCustomizationHelpers.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tokens/PrismColorValue.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismFillWindow"

namespace PrismMaterialPagePrivate
{
	constexpr float NotificationSeconds = 4.f;
	constexpr float ControlGap = 6.f;
	constexpr float TitleGap = 4.f;

	/** About a hundredth of the slider, as a round number: 1 for 0 to 1000, 0.01 for 0 to 4. */
	float GetStep(const FPrismMaterialParameter& Parameter)
	{
		const float Range = Parameter.Max - Parameter.Min;
		return FMath::Pow(10.f, FMath::Min(FMath::FloorToFloat(FMath::LogX(10.f, Range)) - 2.f, 0.f));
	}
}

void SPrismMaterialPage::Construct(const FArguments& InArgs, const TSharedRef<FPrismFillEdit>& InFill)
{
	using namespace PrismMaterialPagePrivate;
	using namespace PrismFillRows;
	Fill = InFill;
	OnPick = InArgs._OnPick;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			MakeHeader()
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			MakeNote()
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			.Padding(Margin, 0.f, Margin, Gap)
			[
				SAssignNew(Settings, SVerticalBox)
			]
			+ SScrollBox::Slot()
			.Padding(Margin, 0.f, Margin, Gap)
			[
				SNew(SVerticalBox)
				.Visibility_Lambda([this]() { return Fill->GetMaterial() ? EVisibility::Visible : EVisibility::Collapsed; })
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, TitleGap)[PrismRowParts::MakeTitle(LOCTEXT("Placement", "On the Shape"))]
				+ SVerticalBox::Slot().AutoHeight()[MakePlacement(InFill)]
			]
		]
	];
	Update();
}

void SPrismMaterialPage::Tick(const FGeometry&, const double, const float)
{
	if (Shown.Get() != Fill->GetMaterial())
	{
		Update();
	}
}

void SPrismMaterialPage::Update()
{
	using namespace PrismMaterialPagePrivate;
	UMaterialInterface* const Material = Fill->GetMaterial();
	Shown = Material;
	Settings->ClearChildren();
	Edit = Material ? MakeShared<FPrismMaterialEdit>(*Material).ToSharedPtr() : nullptr;
	bShared = Material && Fill->IsMaterialShared();
	if (!Edit.IsValid())
	{
		return;
	}
	Settings->SetEnabled(Edit->CanEdit());
	TOptional<FName> Group;
	for (const FPrismMaterialParameter& Parameter : Edit->GetParameters())
	{
		if (Group != Parameter.Group)
		{
			Group = Parameter.Group;
			Settings->AddSlot()
			.AutoHeight()
			.Padding(0.f, Settings->NumSlots() > 0 ? PrismFillRows::Gap : 0.f, 0.f, TitleGap)
			[
				PrismRowParts::MakeTitle(Parameter.Group.IsNone() ? LOCTEXT("NoGroup", "Settings") : FText::FromName(Parameter.Group))
			];
		}
		Settings->AddSlot().AutoHeight()[PrismFillRows::MakeRow(FText::FromName(Parameter.Info.Name), MakeParameter(Parameter), EVisibility::Visible, Parameter.Tooltip)];
	}
}

TSharedRef<SWidget> SPrismMaterialPage::MakeHeader()
{
	using namespace PrismMaterialPagePrivate;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		[
			SNew(SButton)
			.ToolTipText(LOCTEXT("PickMaterialTip", "The material. Click to pick another by its picture."))
			.OnClicked_Lambda([this]()
			{
				OnPick.ExecuteIfBound();
				return FReply::Handled();
			})
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					.Text_Lambda([this]()
					{
						const UMaterialInterface* Material = Fill->GetMaterial();
						return Material ? FText::FromString(Material->GetName()) : LOCTEXT("PickMaterial", "Pick a material...");
					})
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SImage).Image(FAppStyle::GetBrush("Icons.ChevronDown")).ColorAndOpacity(FSlateColor::UseForeground())
				]
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(ControlGap, 0.f, 0.f, 0.f)
		[
			PrismRowParts::MakeIconButton(FAppStyle::GetBrush("Icons.ChevronRight"), LOCTEXT("OpenMaterialTip", "Opens the material in its own editor"), [this]()
			{
				if (UMaterialInterface* Material = Fill->GetMaterial(); Material && GEditor)
				{
					GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Material);
				}
			})
		];
}

FText SPrismMaterialPage::GetNote() const
{
	if (Edit.IsValid() && !Edit->CanEdit())
	{
		return LOCTEXT("GraphNote", "The settings of this material are in its graph. A copy of its own lets you change them here.");
	}
	return bShared ? LOCTEXT("SharedNote", "Shared material: a change shows everywhere it is used.") : FText::GetEmpty();
}

TSharedRef<SWidget> SPrismMaterialPage::MakeNote()
{
	using namespace PrismMaterialPagePrivate;
	return SNew(SBorder)
		.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::ChipMissing))
		.Padding(FMargin(PrismFillRows::Gap, ControlGap))
		.Visibility_Lambda([this]() { return GetNote().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.ColorAndOpacity(PrismEditorStyle::AmberText)
				.AutoWrapText(true)
				.Text(this, &SPrismMaterialPage::GetNote)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(ControlGap, 0.f, 0.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ToolTipText(LOCTEXT("OwnCopyTip", "Makes a new material instance beside the edited asset, with the same settings, and draws this fill with it. Its changes then show only here. Save it like any other new asset."))
				.OnClicked_Lambda([this]()
				{
					OnMakeOwnCopy();
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Font(IDetailLayoutBuilder::GetDetailFontBold()).ColorAndOpacity(PrismEditorStyle::ChipText).Text(LOCTEXT("OwnCopy", "Make Own Copy"))
				]
			]
		];
}

void SPrismMaterialPage::OnMakeOwnCopy()
{
	const UMaterialInterface* Copy = Fill->MakeOwnCopy();
	FNotificationInfo Info(Copy ? FText::Format(LOCTEXT("Copied", "Made {0}. It is not saved yet."), FText::FromString(Copy->GetPackage()->GetName()))
		: LOCTEXT("CopyFailed", "Could not make a copy of the material. See the Output Log."));
	Info.ExpireDuration = PrismMaterialPagePrivate::NotificationSeconds;
	if (const TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
	{
		Item->SetCompletionState(Copy ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
	}
}

TSharedRef<SWidget> SPrismMaterialPage::MakeParameter(const FPrismMaterialParameter& Parameter) const
{
	const TSharedRef<FPrismMaterialEdit> Target = Edit.ToSharedRef();
	switch (Parameter.Type)
	{
	case EMaterialParameterType::Vector:
		return MakeColor(Parameter);
	case EMaterialParameterType::Texture:
		return SNew(SObjectPropertyEntryBox)
			.AllowedClass(UTexture::StaticClass())
			.AllowClear(false)
			.DisplayThumbnail(false)
			.ObjectPath_Lambda([Target, Parameter]()
			{
				const UTexture* Texture = Target->GetTexture(Parameter);
				return Texture ? Texture->GetPathName() : FString();
			})
			.OnObjectChanged_Lambda([Target, Parameter](const FAssetData& Asset)
			{
				if (UTexture* Texture = Cast<UTexture>(Asset.GetAsset()))
				{
					Target->SetTexture(Parameter, Texture);
				}
			});
	case EMaterialParameterType::StaticSwitch:
		return SNew(SCheckBox)
			.ToolTipText(Parameter.Tooltip)
			.IsChecked_Lambda([Target, Parameter]() { return Target->GetSwitch(Parameter) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([Target, Parameter](ECheckBoxState State) { Target->SetSwitch(Parameter, State == ECheckBoxState::Checked); });
	default:
		return MakeNumber(Parameter);
	}
}

TSharedRef<SWidget> SPrismMaterialPage::MakeNumber(const FPrismMaterialParameter& Parameter) const
{
	const TSharedRef<FPrismMaterialEdit> Target = Edit.ToSharedRef();
	if (const UEnum* Choices = Parameter.Choices.Get())
	{
		const auto GetName = [Target, Parameter]()
		{
			const UEnum* Names = Parameter.Choices.Get();
			return Names ? Names->GetDisplayNameTextByValue(FMath::RoundToInt64(Target->GetNumber(Parameter))) : FText::GetEmpty();
		};
		return SNew(SComboButton)
			.ToolTipText(Parameter.Tooltip)
			.OnGetMenuContent_Lambda([Target, Parameter]()
			{
				FMenuBuilder Menu(true, nullptr);
				const UEnum* Names = Parameter.Choices.Get();
				for (int32 Index = 0; Names && Index < Names->NumEnums() - (Names->ContainsExistingMax() ? 1 : 0); ++Index)
				{
					const float Value = static_cast<float>(Names->GetValueByIndex(Index));
					Menu.AddMenuEntry(Names->GetDisplayNameTextByIndex(Index), Names->GetToolTipTextByIndex(Index), FSlateIcon(),
						FUIAction(FExecuteAction::CreateLambda([Target, Parameter, Value]() { Target->SetNumber(Parameter, Value); })));
				}
				return Menu.MakeWidget();
			})
			.ButtonContent()
			[
				SNew(STextBlock).Font(IDetailLayoutBuilder::GetDetailFont()).Text_Lambda(GetName)
			];
	}

	FPrismNumberBoxArgs Number;
	Number.Tooltip = Parameter.Tooltip.IsEmpty() ? FText::FromName(Parameter.Info.Name) : Parameter.Tooltip;
	Number.Value = TAttribute<TOptional<float>>::CreateLambda([Target, Parameter]() { return TOptional<float>(Target->GetNumber(Parameter)); });
	Number.Begin = [Target, Parameter]() { Target->Begin(Parameter); };
	Number.End = [Target]() { Target->End(); };
	Number.Set = [Target, Parameter](float Value) { Target->SetNumber(Parameter, Value); };
	if (Parameter.Max <= Parameter.Min)
	{
		return PrismNumberBox::Make(MoveTemp(Number));
	}
	FPrismSliderArgs Slider;
	Slider.Min = Parameter.Min;
	Slider.Max = Parameter.Max;
	Slider.Step = PrismMaterialPagePrivate::GetStep(Parameter);
	return PrismRowParts::MakeSlider(MoveTemp(Number), Slider);
}

TSharedRef<SWidget> SPrismMaterialPage::MakeColor(const FPrismMaterialParameter& Parameter) const
{
	const TSharedRef<FPrismMaterialEdit> Target = Edit.ToSharedRef();
	// The alpha stands beside the hex, not in it.
	const auto SetColor = [Target, Parameter](const FLinearColor& Color) { Target->SetColor(Parameter, Color.CopyWithNewOpacity(Target->GetColor(Parameter).A)); };
	FPrismColorBoxArgs Color;
	Color.Color = TAttribute<TOptional<FLinearColor>>::CreateLambda([Target, Parameter]() { return TOptional<FLinearColor>(Target->GetColor(Parameter).CopyWithNewOpacity(1.f)); });
	Color.Set = SetColor;
	Color.Pick = [Target, Parameter, SetColor](const TSharedRef<SWidget>& Parent)
	{
		FPrismColorPickerArgs Picker;
		Picker.Color = Target->GetColor(Parameter);
		Picker.bAlpha = false;
		Picker.Begin = [Target, Parameter]() { Target->Begin(Parameter); };
		Picker.Set = SetColor;
		Picker.End = [Target]() { Target->End(); };
		PrismColorValue::OpenPicker(MoveTemp(Picker), Parent);
	};
	FPrismPercentBoxArgs Alpha;
	Alpha.Tooltip = LOCTEXT("ColorAlphaTip", "The colour's alpha");
	Alpha.Value = TAttribute<TOptional<float>>::CreateLambda([Target, Parameter]() { return TOptional<float>(Target->GetColor(Parameter).A); });
	Alpha.Begin = [Target, Parameter]() { Target->Begin(Parameter); };
	Alpha.End = [Target]() { Target->End(); };
	Alpha.Set = [Target, Parameter](float Share) { Target->SetColor(Parameter, Target->GetColor(Parameter).CopyWithNewOpacity(Share)); };
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)[PrismColorValue::MakeColorBox(MoveTemp(Color))]
		+ SHorizontalBox::Slot().AutoWidth().Padding(PrismMaterialPagePrivate::ControlGap, 0.f, 0.f, 0.f)[PrismColorValue::MakePercentBox(MoveTemp(Alpha))];
}

#undef LOCTEXT_NAMESPACE
