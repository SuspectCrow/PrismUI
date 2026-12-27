#include "Layers/PrismLayerCustomizations.h"

#include "Core/PrismTypes.h"
#include "Customizations/PrismDetailRow.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "IDetailChildrenBuilder.h"
#include "IDetailPropertyRow.h"
#include "IPropertyUtilities.h"
#include "Layers/PrismLayerRow.h"
#include "Layers/PrismPaintRows.h"
#include "Layers/PrismStrokeSides.h"
#include "Layout/PrismOpenRows.h"
#include "Layout/PrismRowParts.h"
#include "Layout/PrismSides.h"
#include "Layout/PrismSidesRow.h"
#include "Layout/PrismStructEdit.h"
#include "PrismEditorStyle.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Styling/AppStyle.h"
#include "Tokens/PrismColorValue.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/PrismTokenKind.h"
#include "Tokens/PrismTokenParts.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismLayerCustomizations"

namespace PrismLayerCustomizationsPrivate
{
	constexpr float Gap = 5.f;
	constexpr float WidthWidth = 116.f;
	constexpr float TypeWidth = 72.f;
	constexpr float IconSize = 14.f;
	constexpr float MaxBlur = 64.f;
	constexpr float MinSpread = -16.f;
	constexpr float MaxSpread = 32.f;
	/** Tells a stroke's four widths from the stroke's own arrow. */
	const TCHAR* const SidesPart = TEXT("|Sides");

	TAttribute<EVisibility> ShowWhile(TFunction<bool()> Test)
	{
		return TAttribute<EVisibility>::CreateLambda([Test = MoveTemp(Test)]() { return Test() ? EVisibility::Visible : EVisibility::Collapsed; });
	}

	TSharedPtr<FPrismTokenField> MakeField(const TSharedPtr<IPropertyHandle>& Struct)
	{
		// The same names in FPrismColor and FPrismScalar.
		const TSharedPtr<IPropertyHandle> Token = Struct.IsValid() ? Struct->GetChildHandle(TEXT("Token")) : nullptr;
		const TSharedPtr<IPropertyHandle> Value = Struct.IsValid() ? Struct->GetChildHandle(TEXT("Value")) : nullptr;
		const FPrismTokenKind* Kind = Token.IsValid() && Value.IsValid() ? PrismTokens::FindKind(*Token->GetProperty()) : nullptr;
		return Kind ? MakeShared<FPrismTokenField>(*Kind, Token.ToSharedRef(), Value) : TSharedPtr<FPrismTokenField>();
	}

	/** A stroke's widths for the sides it is on, and the menu that chooses them. */
	class FStrokeWidth : public TSharedFromThis<FStrokeWidth>
	{
	public:
		FStrokeWidth(const TSharedRef<IPropertyHandle>& InStroke, const TSharedPtr<IPropertyUtilities>& Utilities)
			: Stroke(InStroke)
			, Four(InStroke, Utilities, SidesPart)
		{
		}

		/** Four widths can be opened for a stroke that has only one so far. */
		TOptional<EPrismStrokeSides> Get() const
		{
			const TOptional<EPrismStrokeSides> Sides = PrismStrokeSides::Read(*Stroke);
			return Sides.IsSet() && *Sides != EPrismStrokeSides::All && Four.IsOpen() ? EPrismStrokeSides::Custom : Sides;
		}

		void Set(EPrismStrokeSides Sides) const
		{
			Four.SetOpen(Sides == EPrismStrokeSides::Custom);
			PrismStrokeSides::Write(Stroke, Sides);
		}

		/** One control: the width of all sides, of the one side, or of four that may differ. */
		TSharedRef<SWidget> MakeControl() const
		{
			const FText Name = LOCTEXT("Width", "Width");
			const TSharedRef<SWidgetSwitcher> Switcher = SNew(SWidgetSwitcher)
				.WidgetIndex_Lambda([Keep = AsShared()]() { return static_cast<int32>(Keep->Get().Get(EPrismStrokeSides::Custom)); });
			Switcher->AddSlot().VAlign(VAlign_Center)
			[
				SNew(SPrismLazy, [Keep = AsShared()]() -> TSharedRef<SWidget>
				{
					const TSharedPtr<IPropertyHandle> Width = Keep->Stroke->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismStroke, Width));
					const TSharedPtr<FPrismTokenField> Field = MakeField(Width);
					return Field.IsValid()
						? PrismTokenParts::MakeRow(Field.ToSharedRef(), PrismRowParts::MakeNumber(Width->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismScalar, Value)).ToSharedRef(), 0.f))
						: SNullWidget::NullWidget;
				})
			];
			// Left, top, right, bottom, and all four at once.
			for (int32 Index = 0; Index <= FPrismSides::Num; ++Index)
			{
				const uint8 Mask = Index < FPrismSides::Num ? PrismSideMask::Of(Index) : PrismSideMask::All;
				Switcher->AddSlot().VAlign(VAlign_Center)
				[
					SNew(SPrismLazy, [Keep = AsShared(), Mask, Name]() -> TSharedRef<SWidget>
					{
						const TSharedPtr<FPrismSides> Sides = Keep->MakeSides();
						return Sides.IsValid() ? PrismSidesRow::MakeOne(Sides.ToSharedRef(), Mask, Name, 0.f) : SNullWidget::NullWidget;
					})
				];
			}
			return Switcher;
		}

		TSharedRef<SWidget> MakeFour() const
		{
			const TSharedPtr<FPrismSides> Sides = MakeSides();
			return Sides.IsValid() ? PrismSidesRow::MakeFour(Sides.ToSharedRef(), EPrismSidesLook::Sides, 0.f) : SNullWidget::NullWidget;
		}

		TSharedRef<SWidget> MakeMenuButton() const
		{
			return SNew(SComboButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ContentPadding(FMargin(3.f))
				.HasDownArrow(false)
				.ToolTipText(LOCTEXT("SidesTip", "Which sides the stroke is on"))
				.OnGetMenuContent_Lambda([Keep = AsShared()]() { return Keep->MakeMenu(); })
				.ButtonContent()
				[
					SNew(SImage)
					.DesiredSizeOverride(FVector2D(IconSize))
					.ColorAndOpacity(FSlateColor::UseForeground())
					.Image_Lambda([Keep = AsShared()]()
					{
						return PrismEditorStyle::GetBrush(PrismEditorStyle::StrokeSides[static_cast<int32>(Keep->Get().Get(EPrismStrokeSides::Custom))]);
					})
				];
		}

	private:
		TSharedPtr<FPrismSides> MakeSides() const
		{
			return FPrismSides::MakeWithTokens(Stroke->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismStroke, SideWidths)),
				Stroke->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismStroke, SideWidthTokens)));
		}

		TSharedRef<SWidget> MakeMenu() const
		{
			const FText Names[] = { LOCTEXT("All", "All"), LOCTEXT("Left", "Left"), LOCTEXT("Top", "Top"), LOCTEXT("Right", "Right"), LOCTEXT("Bottom", "Bottom"), LOCTEXT("Custom", "Custom") };
			FMenuBuilder Menu(/*bInShouldCloseWindowAfterMenuSelection*/ true, nullptr);
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
			{
				const EPrismStrokeSides Sides = static_cast<EPrismStrokeSides>(Index);
				if (Sides == EPrismStrokeSides::Custom)
				{
					Menu.AddMenuSeparator();
				}
				Menu.AddMenuEntry(Names[Index], FText::GetEmpty(), PrismEditorStyle::GetIcon(PrismEditorStyle::StrokeSides[Index]),
					FUIAction(FExecuteAction::CreateLambda([Keep = AsShared(), Sides]() { Keep->Set(Sides); }), FCanExecuteAction(),
						FIsActionChecked::CreateLambda([Keep = AsShared(), Sides]() { return Keep->Get() == Sides; })),
					NAME_None, EUserInterfaceActionType::RadioButton);
			}
			return Menu.MakeWidget();
		}

		TSharedRef<IPropertyHandle> Stroke;
		FPrismOpenRow Four;
	};
}

void PrismLayerCustomizations::Register(FPropertyEditorModule& PropertyEditor)
{
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismFill::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismFillCustomization>(); }));
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismStroke::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismStrokeCustomization>(); }));
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismShadow::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismShadowCustomization>(); }));
}

void PrismLayerCustomizations::Unregister(FPropertyEditorModule& PropertyEditor)
{
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismFill::StaticStruct()->GetFName());
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismStroke::StaticStruct()->GetFName());
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismShadow::StaticStruct()->GetFName());
}

void FPrismFillCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils)
{
	using namespace PrismLayerCustomizationsPrivate;
	Paint = FPrismPaintRows::Make(StructHandle);
	if (!Paint.IsValid())
	{
		PrismDetailRow::SetPlain(HeaderRow, StructHandle);
		return;
	}
	const auto MakeLine = [Rows = Paint.ToSharedRef()]() -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Rows->MakePaint()]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Gap, 0.f, 0.f, 0.f)[Rows->MakeOpacity()];
	};
	if (PrismLayerRow::IsLayer(*StructHandle))
	{
		PrismLayerRow::Set(HeaderRow, StructHandle, Utils.GetPropertyUtilities(), LOCTEXT("FillSearch", "Fill Color Gradient Image"), MakeLine);
		return;
	}
	PrismDetailRow::Set(HeaderRow, StructHandle, MakeLine());
}

void FPrismFillCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils)
{
	using namespace PrismLayerCustomizationsPrivate;
	if (!Paint.IsValid())
	{
		return;
	}
	const bool bLayer = PrismLayerRow::IsLayer(*StructHandle);
	const TFunction<bool()> IsShown = bLayer ? PrismLayerRow::MakeIsShown(StructHandle, Utils.GetPropertyUtilities(), ChildBuilder) : []() { return true; };
	const auto Add = [&](FName Member, const FText& Name = FText::GetEmpty())
	{
		if (const TSharedPtr<IPropertyHandle> Handle = StructHandle->GetChildHandle(Member))
		{
			IDetailPropertyRow& Row = ChildBuilder.AddProperty(Handle.ToSharedRef()).Visibility(ShowWhile(IsShown));
			if (!Name.IsEmpty())
			{
				Row.DisplayName(Name);
			}
		}
	};
	if (!bLayer)
	{
		Add(GET_MEMBER_NAME_CHECKED(FPrismFill, bVisible));
	}
	Paint->AddRows(ChildBuilder, IsShown, /*bOpacityAbove*/ true);
	Add(GET_MEMBER_NAME_CHECKED(FPrismFill, Padding), LOCTEXT("Inset", "Inset"));
	Add(GET_MEMBER_NAME_CHECKED(FPrismFill, CornerRadius), LOCTEXT("OwnCorners", "Own Corners"));
}

void FPrismStrokeCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils)
{
	using namespace PrismLayerCustomizationsPrivate;
	const TSharedPtr<IPropertyHandle> PaintHandle = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismStroke, Paint));
	Paint = PaintHandle.IsValid() ? FPrismPaintRows::Make(PaintHandle.ToSharedRef()) : nullptr;
	if (!Paint.IsValid())
	{
		PrismDetailRow::SetPlain(HeaderRow, StructHandle);
		return;
	}
	const TSharedRef<FStrokeWidth> Width = MakeShared<FStrokeWidth>(StructHandle, Utils.GetPropertyUtilities());
	const auto MakeLine = [StructHandle, Width, Rows = Paint.ToSharedRef()]() -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(SWidgetSwitcher)
				.WidgetIndex_Lambda([StructHandle]() { return PrismStructEdit::Any<FPrismStroke>(*StructHandle, [](const FPrismStroke& Stroke) { return Stroke.bPerSideColor; }) ? 1 : 0; })
				+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[Rows->MakePaint()]
				+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.ColorAndOpacity(FSlateColor::UseSubduedForeground())
					.Text(LOCTEXT("SideColors", "A color for each side"))
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(Gap, 0.f, 0.f, 0.f)
			[
				SNew(SBox)
				.WidthOverride(WidthWidth)
				[
					Width->MakeControl()
				]
			];
	};
	const FText Search = LOCTEXT("StrokeSearch", "Stroke Border Color Width");
	if (PrismLayerRow::IsLayer(*StructHandle))
	{
		PrismLayerRow::Set(HeaderRow, StructHandle, Utils.GetPropertyUtilities(), Search, MakeLine);
		return;
	}
	PrismDetailRow::Set(HeaderRow, StructHandle, MakeLine());
}

void FPrismStrokeCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils)
{
	using namespace PrismLayerCustomizationsPrivate;
	if (!Paint.IsValid())
	{
		return;
	}
	const bool bLayer = PrismLayerRow::IsLayer(*StructHandle);
	const TFunction<bool()> IsShown = bLayer ? PrismLayerRow::MakeIsShown(StructHandle, Utils.GetPropertyUtilities(), ChildBuilder) : []() { return true; };
	const auto Find = [&StructHandle](FName Member) { return StructHandle->GetChildHandle(Member); };
	const auto Is = [StructHandle](bool FPrismStroke::* Member)
	{
		return PrismStructEdit::Any<FPrismStroke>(*StructHandle, [Member](const FPrismStroke& Stroke) { return Stroke.*Member; });
	};
	const auto SetFlag = [StructHandle](bool FPrismStroke::* Member, bool bOn, const FText& Title)
	{
		PrismStructEdit::Edit<FPrismStroke>(StructHandle, Title, [Member, bOn](FPrismStroke& Stroke, int32) { Stroke.*Member = bOn; });
	};

	if (!bLayer)
	{
		if (const TSharedPtr<IPropertyHandle> Visible = Find(GET_MEMBER_NAME_CHECKED(FPrismStroke, bVisible)))
		{
			ChildBuilder.AddProperty(Visible.ToSharedRef());
		}
	}
	if (const TSharedPtr<IPropertyHandle> Alignment = Find(GET_MEMBER_NAME_CHECKED(FPrismStroke, Alignment)))
	{
		PrismRowParts::AddRow(ChildBuilder, Alignment.ToSharedRef(), PrismRowParts::MakeEnumSegments(Alignment.ToSharedRef(),
			{ LOCTEXT("Inside", "Inside"), LOCTEXT("Center", "Center"), LOCTEXT("Outside", "Outside") }), LOCTEXT("Position", "Position"))
			.Visibility(ShowWhile(IsShown));
	}

	const TSharedRef<FStrokeWidth> Width = MakeShared<FStrokeWidth>(StructHandle, Utils.GetPropertyUtilities());
	if (const TSharedPtr<IPropertyHandle> WidthHandle = Find(GET_MEMBER_NAME_CHECKED(FPrismStroke, Width)))
	{
		PrismRowParts::AddRow(ChildBuilder, WidthHandle.ToSharedRef(),
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Width->MakeControl()]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Gap, 0.f, 0.f, 0.f)[Width->MakeMenuButton()])
			// The property's own condition turns it off for a stroke on one side.
			.EditCondition(true, FOnBooleanValueChanged())
			.Visibility(ShowWhile(IsShown));
	}
	ChildBuilder.AddCustomRow(LOCTEXT("FourSearch", "Side Widths Left Top Right Bottom"))
	.Visibility(ShowWhile([IsShown, Width]() { return IsShown() && Width->Get() == EPrismStrokeSides::Custom; }))
	.WholeRowContent()
	.HAlign(HAlign_Fill)
	[
		SNew(SPrismLazy, [Width]() { return Width->MakeFour(); })
	];

	// Dashes need one width all around.
	const auto CanDash = [IsShown, Is]() { return IsShown() && !Is(&FPrismStroke::bPerSideWidth); };
	if (const TSharedPtr<IPropertyHandle> Dashed = Find(GET_MEMBER_NAME_CHECKED(FPrismStroke, bDashed)))
	{
		PrismRowParts::AddRow(ChildBuilder, Dashed.ToSharedRef(), PrismRowParts::MakeSegments({ LOCTEXT("SolidLine", "Solid"), LOCTEXT("DashedLine", "Dashed") },
			[Dashed]()
			{
				bool bDashed = false;
				return Dashed->GetValue(bDashed) == FPropertyAccess::Success ? TOptional<int32>(bDashed ? 1 : 0) : TOptional<int32>();
			},
			[Dashed](int32 Index) { Dashed->SetValue(Index == 1); }), LOCTEXT("Line", "Line"))
			.Visibility(ShowWhile(CanDash));
	}
	const TSharedPtr<IPropertyHandle> Dash = Find(GET_MEMBER_NAME_CHECKED(FPrismStroke, Dash));
	const TSharedPtr<IPropertyHandle> DashGap = Find(GET_MEMBER_NAME_CHECKED(FPrismStroke, Gap));
	if (Dash.IsValid() && DashGap.IsValid())
	{
		ChildBuilder.AddCustomRow(LOCTEXT("DashGap", "Dash / Gap"))
		.PropertyHandleList({ Dash, DashGap })
		.Visibility(ShowWhile([CanDash, Is]() { return CanDash() && Is(&FPrismStroke::bDashed); }))
		.NameContent()
		[
			SNew(STextBlock)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.Text(LOCTEXT("DashGap", "Dash / Gap"))
		]
		.ValueContent()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, Gap, 0.f)[PrismRowParts::MakeNumber(Dash.ToSharedRef(), 0.f)]
			+ SHorizontalBox::Slot().FillWidth(1.f)[PrismRowParts::MakeNumber(DashGap.ToSharedRef(), 0.f)]
		];
	}
	if (const TSharedPtr<IPropertyHandle> Caps = Find(GET_MEMBER_NAME_CHECKED(FPrismStroke, bRoundCaps)))
	{
		ChildBuilder.AddProperty(Caps.ToSharedRef()).Visibility(ShowWhile(IsShown));
	}

	const auto HasOnePaint = [IsShown, Is]() { return IsShown() && !Is(&FPrismStroke::bPerSideColor); };
	if (const TSharedPtr<IPropertyHandle> PaintVisible = Find(GET_MEMBER_NAME_CHECKED(FPrismStroke, Paint))->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bVisible)))
	{
		// The layer's eye is the stroke's. A paint hidden before there was one has to be found.
		ChildBuilder.AddProperty(PaintVisible.ToSharedRef())
			.DisplayName(LOCTEXT("PaintVisible", "Paint Visible"))
			.Visibility(ShowWhile([HasOnePaint, PaintVisible]()
			{
				bool bVisible = true;
				return HasOnePaint() && PaintVisible->GetValue(bVisible) == FPropertyAccess::Success && !bVisible;
			}));
	}
	Paint->AddRows(ChildBuilder, HasOnePaint, /*bOpacityAbove*/ false);

	const FText SideColors = LOCTEXT("SideColorsName", "Side Colors");
	ChildBuilder.AddCustomRow(SideColors)
	.Visibility(ShowWhile(IsShown))
	.NameContent()
	[
		SNew(STextBlock)
		.Font(IDetailLayoutBuilder::GetDetailFont())
		.Text(SideColors)
	]
	.ValueContent()
	[
		PrismRowParts::MakeSegments({ LOCTEXT("OneColor", "One for all"), LOCTEXT("EachColor", "Each side") },
			[Is]() { return TOptional<int32>(Is(&FPrismStroke::bPerSideColor) ? 1 : 0); },
			[SetFlag, SideColors](int32 Index) { SetFlag(&FPrismStroke::bPerSideColor, Index == 1, SideColors); })
	];
	for (const FName Side : { GET_MEMBER_NAME_CHECKED(FPrismStroke, LeftColor), GET_MEMBER_NAME_CHECKED(FPrismStroke, TopColor),
		GET_MEMBER_NAME_CHECKED(FPrismStroke, RightColor), GET_MEMBER_NAME_CHECKED(FPrismStroke, BottomColor) })
	{
		if (const TSharedPtr<IPropertyHandle> SideColor = Find(Side))
		{
			ChildBuilder.AddProperty(SideColor.ToSharedRef())
				.Visibility(ShowWhile([IsShown, Is]() { return IsShown() && Is(&FPrismStroke::bPerSideColor); }));
		}
	}
	if (const TSharedPtr<IPropertyHandle> Opacity = Find(GET_MEMBER_NAME_CHECKED(FPrismStroke, Opacity)))
	{
		PrismRowParts::AddRow(ChildBuilder, Opacity.ToSharedRef(), PrismColorValue::MakePercentBox(Opacity.ToSharedRef()), LOCTEXT("StrokeOpacity", "Stroke Opacity")).Visibility(ShowWhile(IsShown));
	}
}

void FPrismShadowCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils)
{
	using namespace PrismLayerCustomizationsPrivate;
	const TSharedPtr<IPropertyHandle> Type = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismShadow, Type));
	const TSharedPtr<IPropertyHandle> Color = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismShadow, Color));
	const TSharedPtr<FPrismTokenField> Field = MakeField(Color);
	const TSharedPtr<IPropertyHandle> Opacity = Color.IsValid() ? Color->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Opacity)) : nullptr;
	if (!Type.IsValid() || !Field.IsValid() || !Opacity.IsValid())
	{
		PrismDetailRow::SetPlain(HeaderRow, StructHandle);
		return;
	}
	const auto MakeLine = [Type, Color, Field, Opacity]() -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)
			[
				SNew(SBox)
				.WidthOverride(TypeWidth)
				[
					Type->CreatePropertyValueWidget(false)
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				PrismTokenParts::MakeRow(Field.ToSharedRef(), PrismColorValue::MakeColorBox(Color->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Value)).ToSharedRef()),
					PrismColorValue::MakePercentBox(Opacity.ToSharedRef()))
			];
	};
	if (PrismLayerRow::IsLayer(*StructHandle))
	{
		PrismLayerRow::Set(HeaderRow, StructHandle, Utils.GetPropertyUtilities(), LOCTEXT("ShadowSearch", "Effect Shadow Drop Inner Color"), MakeLine);
		return;
	}
	PrismDetailRow::Set(HeaderRow, StructHandle, MakeLine());
}

void FPrismShadowCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils)
{
	using namespace PrismLayerCustomizationsPrivate;
	const bool bLayer = PrismLayerRow::IsLayer(*StructHandle);
	const TFunction<bool()> IsShown = bLayer ? PrismLayerRow::MakeIsShown(StructHandle, Utils.GetPropertyUtilities(), ChildBuilder) : []() { return true; };
	const TSharedPtr<IPropertyHandle> Visible = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismShadow, bVisible));
	if (!bLayer && Visible.IsValid())
	{
		ChildBuilder.AddProperty(Visible.ToSharedRef());
	}
	if (const TSharedPtr<IPropertyHandle> Offset = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismShadow, Offset)))
	{
		ChildBuilder.AddProperty(Offset.ToSharedRef()).Visibility(ShowWhile(IsShown));
	}
	const auto AddSlider = [&](FName Member, float Min, float Max)
	{
		if (const TSharedPtr<IPropertyHandle> Number = StructHandle->GetChildHandle(Member))
		{
			FPrismSliderArgs Args;
			Args.Min = Min;
			Args.Max = Max;
			PrismRowParts::AddRow(ChildBuilder, Number.ToSharedRef(), PrismRowParts::MakeSlider(Number.ToSharedRef(), Args)).Visibility(ShowWhile(IsShown));
		}
	};
	AddSlider(GET_MEMBER_NAME_CHECKED(FPrismShadow, Blur), 0.f, MaxBlur);
	AddSlider(GET_MEMBER_NAME_CHECKED(FPrismShadow, Spread), MinSpread, MaxSpread);
}

#undef LOCTEXT_NAMESPACE
