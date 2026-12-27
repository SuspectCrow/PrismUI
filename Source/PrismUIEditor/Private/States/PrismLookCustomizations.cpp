#include "States/PrismLookCustomizations.h"

#include "Core/PrismTypes.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "IDetailPropertyRow.h"
#include "IPropertyUtilities.h"
#include "Layers/PrismLayerRow.h"
#include "Layout/PrismOpenRows.h"
#include "Layout/PrismRowParts.h"
#include "Layout/PrismStructEdit.h"
#include "ObjectEditorUtils.h"
#include "PrismEditorStyle.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "States/PrismStateParts.h"
#include "Styles/PrismLook.h"
#include "Styling/AppStyle.h"
#include "Tokens/PrismColorValue.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismLookCustomizations"

namespace PrismLookCustomizationsPrivate
{
	constexpr float Gap = 5.f;
	constexpr float DotSize = 5.f;
	constexpr float FaintOpacity = 0.5f;
	constexpr float MaxBackgroundBlur = 64.f;
	/** Figma's iOS setting of its corner smoothing. */
	constexpr float IosSmoothing = 0.6f;

	/** The states in the order of their tabs. */
	const FName States[] = { GET_MEMBER_NAME_CHECKED(FPrismInteractiveLook, Normal), GET_MEMBER_NAME_CHECKED(FPrismInteractiveLook, Hovered),
		GET_MEMBER_NAME_CHECKED(FPrismInteractiveLook, Pressed), GET_MEMBER_NAME_CHECKED(FPrismInteractiveLook, Focused), GET_MEMBER_NAME_CHECKED(FPrismInteractiveLook, Selected),
		GET_MEMBER_NAME_CHECKED(FPrismInteractiveLook, Disabled), GET_MEMBER_NAME_CHECKED(FPrismInteractiveLook, Error), GET_MEMBER_NAME_CHECKED(FPrismInteractiveLook, Loading) };

	const TCHAR* const OnlyInner = TEXT("ShowOnlyInnerProperties");

	/** The open tab of each look, until the editor closes. */
	TMap<FString, FName> OpenTabs;

	TAttribute<EVisibility> ShowWhile(TFunction<bool()> Test)
	{
		return TAttribute<EVisibility>::CreateLambda([Test = MoveTemp(Test)]() { return Test() ? EVisibility::Visible : EVisibility::Collapsed; });
	}

	/** True when the category around the property says the same as its name would, or the property asks for no name. */
	bool IsNamedByCategory(const IPropertyHandle& Handle)
	{
		const FProperty* Property = Handle.GetProperty();
		if (!Property || Property->HasMetaData(OnlyInner))
		{
			return Property != nullptr;
		}
		// A struct's own categories are in the panel only when the struct itself shows no row.
		const TSharedPtr<IPropertyHandle> Parent = Handle.GetParentHandle();
		const FProperty* Outer = Parent.IsValid() ? Parent->GetProperty() : nullptr;
		return (Property->GetOwnerClass() || (Outer && Outer->HasMetaData(OnlyInner)))
			&& FObjectEditorUtils::GetCategory(Property) == Property->GetDisplayNameText().ToString();
	}

	/** Without any content the panel shows the rows below in the struct's place. */
	void SetTitleRow(const TSharedRef<IPropertyHandle>& Handle, FDetailWidgetRow& Row, bool bHidden)
	{
		if (!bHidden)
		{
			Row.NameContent()[Handle->CreatePropertyNameWidget()];
		}
	}

	/** Adds the members nobody has added yet: a new one is seen without a change here. */
	void AddRest(IDetailChildrenBuilder& Builder, const TSharedRef<IPropertyHandle>& Struct, const TSet<FName>& Added)
	{
		uint32 Num = 0;
		Struct->GetNumChildren(Num);
		for (uint32 Index = 0; Index < Num; ++Index)
		{
			const TSharedPtr<IPropertyHandle> Child = Struct->GetChildHandle(Index);
			if (Child.IsValid() && Child->GetProperty() && !Added.Contains(Child->GetProperty()->GetFName()))
			{
				Builder.AddProperty(Child.ToSharedRef());
			}
		}
	}

	FText GetFillTitle() { return LOCTEXT("Fill", "Fill"); }
	FText GetStrokeTitle() { return LOCTEXT("Stroke", "Stroke"); }
	FText GetEffectsTitle() { return LOCTEXT("Effects", "Effects"); }

	/** One state's rows. A part that is turned on or off, here or by an undo, has the panel build them again. */
	class FStateRows
	{
	public:
		FStateRows(IDetailChildrenBuilder& InBuilder, const TSharedRef<IPropertyHandle>& InState, const TSharedPtr<IPropertyUtilities>& InUtilities)
			: Builder(InBuilder)
			, State(InState)
			, Utilities(InUtilities)
		{
		}

		void AddList(EPrismLookPart Part, FName Member, const FText& Title)
		{
			const TSharedPtr<IPropertyHandle> Array = Find(Member);
			if (!Array.IsValid())
			{
				return;
			}
			if (PrismStateParts::IsOn(*State, Part))
			{
				PrismLayerRow::AddList(Builder, Array.ToSharedRef(), { Title, MakeOffButton(Part), Part != EPrismLookPart::Shadows });
				return;
			}
			IDetailPropertyRow& Row = Builder.AddProperty(Array.ToSharedRef());
			Row.CustomWidget(/*bShowChildren*/ false)
			.FilterString(Title)
			.NameContent()[MakeFaint(PrismRowParts::MakeTitle(Title))]
			.ValueContent().HAlign(HAlign_Fill)[MakeUnchanged(Part)];
			// The panel's own buttons fill an array that this state does not use.
			Row.ShowPropertyButtons(false);
			SetUp(Row, Part, false);
		}

		void AddValue(EPrismLookPart Part, FName Member, TFunction<TSharedRef<SWidget>(const TSharedRef<IPropertyHandle>&)> MakeValue = nullptr)
		{
			const TSharedPtr<IPropertyHandle> Handle = Find(Member);
			if (!Handle.IsValid())
			{
				return;
			}
			const bool bOn = PrismStateParts::IsOn(*State, Part);
			IDetailPropertyRow& Row = Builder.AddProperty(Handle.ToSharedRef());
			SetUp(Row, Part, bOn);
			if (!bOn)
			{
				Row.CustomWidget(/*bShowChildren*/ false)
				.NameContent()[MakeFaint(Handle->CreatePropertyNameWidget())]
				.ValueContent().HAlign(HAlign_Fill)[MakeUnchanged(Part)];
				return;
			}
			TSharedPtr<SWidget> Name;
			TSharedPtr<SWidget> Value;
			Row.GetDefaultWidgets(Name, Value);
			if (MakeValue)
			{
				Value = MakeValue(Handle.ToSharedRef());
			}
			Row.ShouldAutoExpand(true);
			Row.CustomWidget(/*bShowChildren*/ true)
			.NameContent()[Name.ToSharedRef()]
			.ValueContent()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Value.ToSharedRef()]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Gap, 0.f, 0.f, 0.f)[MakeOffButton(Part)]
			];
		}

		TSharedPtr<IPropertyHandle> Find(FName Member)
		{
			Added.Add(Member);
			return State->GetChildHandle(Member);
		}

		TSet<FName> Added;

	private:
		void SetUp(IDetailPropertyRow& Row, EPrismLookPart Part, bool bOn) const
		{
			// The panel's check box is the plus and the bin here, and an unchanged row must not turn its plus off.
			Row.EditCondition(true, FOnBooleanValueChanged());
			Row.Visibility(TAttribute<EVisibility>::CreateLambda([State = State, Utilities = Utilities, Part, bOn]()
			{
				const TSharedPtr<IPropertyUtilities> Panel = Utilities.Pin();
				if (Panel.IsValid() && PrismStateParts::IsOn(*State, Part) != bOn)
				{
					Panel->RequestForceRefresh();
				}
				return EVisibility::Visible;
			}));
		}

		static TSharedRef<SWidget> MakeFaint(const TSharedRef<SWidget>& Content)
		{
			return SNew(SBorder)
				.BorderImage(FAppStyle::GetNoBrush())
				.Padding(0.f)
				.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, FaintOpacity))
				[
					Content
				];
		}

		void Refresh() const
		{
			if (const TSharedPtr<IPropertyUtilities> Panel = Utilities.Pin())
			{
				Panel->RequestForceRefresh();
			}
		}

		TSharedRef<SWidget> MakeUnchanged(EPrismLookPart Part) const
		{
			return SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					MakeFaint(SNew(STextBlock)
						.Font(IDetailLayoutBuilder::GetDetailFontItalic())
						.ColorAndOpacity(FSlateColor::UseSubduedForeground())
						.Text(LOCTEXT("Unchanged", "Not changed")))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					PrismRowParts::MakeIconButton(FAppStyle::GetBrush("Icons.Plus"), LOCTEXT("OnTip", "Change this in this state. It starts as it is in Normal."), [Rows = *this, Part]()
					{
						PrismStateParts::TurnOn(Rows.State, Part);
						Rows.Refresh();
					})
				];
		}

		TSharedRef<SWidget> MakeOffButton(EPrismLookPart Part) const
		{
			return PrismRowParts::MakeDeleteButton(LOCTEXT("OffTip", "Do not change this in this state"), [Rows = *this, Part]()
			{
				PrismStateParts::TurnOff(Rows.State, Part);
				Rows.Refresh();
			});
		}

		IDetailChildrenBuilder& Builder;
		TSharedRef<IPropertyHandle> State;
		TWeakPtr<IPropertyUtilities> Utilities;
	};

	/** A tab for each state, with a dot at those that change something. */
	TSharedRef<SWidget> MakeTabs(const TSharedRef<IPropertyHandle>& Look, const FString& Key)
	{
		const TSharedRef<SWrapBox> Tabs = SNew(SWrapBox)
			.UseAllottedSize(true)
			.InnerSlotPadding(FVector2D(2.0, 2.0));
		for (const FName State : States)
		{
			const TSharedPtr<IPropertyHandle> Handle = Look->GetChildHandle(State);
			if (!Handle.IsValid())
			{
				continue;
			}
			const bool bNormal = State == States[0];
			const auto IsOpen = [Key, State]() { return OpenTabs.FindRef(Key, States[0]) == State; };
			Tabs->AddSlot()
			[
				SNew(SBorder)
				.BorderImage_Lambda([IsOpen]() { return IsOpen() ? PrismEditorStyle::GetBrush(PrismEditorStyle::ButtonOn) : FAppStyle::GetNoBrush(); })
				.Padding(0.f)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ContentPadding(FMargin(7.f, 3.f))
					.ToolTipText(Handle->GetToolTipText())
					.OnClicked_Lambda([Key, State]()
					{
						OpenTabs.Add(Key, State);
						return FReply::Handled();
					})
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Font(IDetailLayoutBuilder::GetDetailFont())
							.Text(Handle->GetPropertyDisplayName())
							.ColorAndOpacity_Lambda([IsOpen]() { return IsOpen() ? FSlateColor(PrismEditorStyle::ChipText) : FSlateColor::UseForeground(); })
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						.Padding(Gap, 0.f, 0.f, 0.f)
						[
							SNew(SImage)
							.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::Dot))
							.DesiredSizeOverride(FVector2D(DotSize))
							.ColorAndOpacity(PrismEditorStyle::Purple)
							.Visibility_Lambda([Handle, bNormal]()
							{
								return !bNormal && PrismStructEdit::Any<FPrismLookOverride>(*Handle, &PrismStateParts::ChangesAnything) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
							})
						]
					]
				]
			];
		}
		return Tabs;
	}
}

void PrismLookCustomizations::Register(FPropertyEditorModule& PropertyEditor)
{
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismShapeAppearance::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismAppearanceCustomization>(); }));
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismLookOverride::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismStateCustomization>(); }));
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismInteractiveLook::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismInteractiveLookCustomization>(); }));
}

void PrismLookCustomizations::Unregister(FPropertyEditorModule& PropertyEditor)
{
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismShapeAppearance::StaticStruct()->GetFName());
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismLookOverride::StaticStruct()->GetFName());
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismInteractiveLook::StaticStruct()->GetFName());
}

void FPrismAppearanceCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils&)
{
	const FProperty* Property = StructHandle->GetProperty();
	const bool bInLook = Property && Property->GetOwnerStruct() == FPrismLook::StaticStruct();
	PrismLookCustomizationsPrivate::SetTitleRow(StructHandle, HeaderRow, bInLook || PrismLookCustomizationsPrivate::IsNamedByCategory(*StructHandle));
}

void FPrismAppearanceCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils&)
{
	using namespace PrismLookCustomizationsPrivate;
	TSet<FName> Added;
	const auto Find = [&StructHandle, &Added](FName Member)
	{
		Added.Add(Member);
		return StructHandle->GetChildHandle(Member);
	};
	const auto AddList = [&](FName Member, const FText& Title)
	{
		if (const TSharedPtr<IPropertyHandle> Array = Find(Member))
		{
			PrismLayerRow::AddList(ChildBuilder, Array.ToSharedRef(), { Title, nullptr, Member != GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, Shadows) });
		}
	};

	AddList(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, Fills), GetFillTitle());
	if (const TSharedPtr<IPropertyHandle> Radius = Find(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, CornerRadius)))
	{
		ChildBuilder.AddProperty(Radius.ToSharedRef());
	}
	if (const TSharedPtr<IPropertyHandle> Corners = Find(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, CornerShape)))
	{
		PrismRowParts::AddRow(ChildBuilder, Corners.ToSharedRef(), PrismRowParts::MakeEnumSegments(Corners.ToSharedRef(),
			{ LOCTEXT("Round", "Round"), LOCTEXT("Cut", "Cut"), LOCTEXT("Smooth", "Smooth") }));
	}
	if (const TSharedPtr<IPropertyHandle> Smoothing = Find(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, CornerSmoothing)))
	{
		FPrismSliderArgs Args;
		Args.bPercent = true;
		Args.Mark = IosSmoothing;
		Args.MarkName = LOCTEXT("iOS", "iOS");
		PrismRowParts::AddRow(ChildBuilder, Smoothing.ToSharedRef(), PrismRowParts::MakeSlider(Smoothing.ToSharedRef(), Args));
	}
	AddList(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, Strokes), GetStrokeTitle());
	AddList(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, Shadows), GetEffectsTitle());
	if (const TSharedPtr<IPropertyHandle> Preset = Find(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, ShadowPreset)))
	{
		ChildBuilder.AddProperty(Preset.ToSharedRef());
	}
	if (const TSharedPtr<IPropertyHandle> Blur = Find(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, BackgroundBlur)))
	{
		FPrismSliderArgs Args;
		Args.Max = MaxBackgroundBlur;
		PrismRowParts::AddRow(ChildBuilder, Blur.ToSharedRef(), PrismRowParts::MakeSlider(Blur.ToSharedRef(), Args));
	}
	if (const TSharedPtr<IPropertyHandle> Opacity = Find(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, Opacity)))
	{
		PrismRowParts::AddRow(ChildBuilder, Opacity.ToSharedRef(), PrismColorValue::MakePercentBox(Opacity.ToSharedRef()));
	}
	AddRest(ChildBuilder, StructHandle, Added);
}

void FPrismStateCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils&)
{
	PrismLookCustomizationsPrivate::SetTitleRow(StructHandle, HeaderRow, false);
}

void FPrismStateCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils)
{
	using namespace PrismLookCustomizationsPrivate;
	const auto MakePercent = [](const TSharedRef<IPropertyHandle>& Handle) { return PrismColorValue::MakePercentBox(Handle); };
	// The order of Normal's rows, so that a part is at the same place in every tab.
	FStateRows Rows(ChildBuilder, StructHandle, Utils.GetPropertyUtilities());
	Rows.AddList(EPrismLookPart::Fills, GET_MEMBER_NAME_CHECKED(FPrismLookOverride, Fills), GetFillTitle());
	Rows.AddValue(EPrismLookPart::CornerRadius, GET_MEMBER_NAME_CHECKED(FPrismLookOverride, CornerRadius));
	Rows.AddList(EPrismLookPart::Strokes, GET_MEMBER_NAME_CHECKED(FPrismLookOverride, Strokes), GetStrokeTitle());
	if (const TSharedPtr<IPropertyHandle> AddedStrokes = Rows.Find(GET_MEMBER_NAME_CHECKED(FPrismLookOverride, AddedStrokes)))
	{
		PrismLayerRow::AddList(ChildBuilder, AddedStrokes.ToSharedRef(), { LOCTEXT("AddedStroke", "Added Stroke"), nullptr, /*bLastOnTop*/ true });
	}
	Rows.AddList(EPrismLookPart::Shadows, GET_MEMBER_NAME_CHECKED(FPrismLookOverride, Shadows), GetEffectsTitle());
	const TSharedPtr<IPropertyHandle> Preset = Rows.Find(GET_MEMBER_NAME_CHECKED(FPrismLookOverride, ShadowPreset));
	if (Preset.IsValid() && PrismStateParts::IsOn(*StructHandle, EPrismLookPart::Shadows))
	{
		// The switch is the one of the list above.
		ChildBuilder.AddProperty(Preset.ToSharedRef()).EditCondition(true, FOnBooleanValueChanged());
	}
	Rows.AddValue(EPrismLookPart::ContentColor, GET_MEMBER_NAME_CHECKED(FPrismLookOverride, ContentColor));
	Rows.AddValue(EPrismLookPart::Opacity, GET_MEMBER_NAME_CHECKED(FPrismLookOverride, Opacity), MakePercent);
	Rows.AddValue(EPrismLookPart::Scale, GET_MEMBER_NAME_CHECKED(FPrismLookOverride, Scale));
	Rows.AddValue(EPrismLookPart::Translation, GET_MEMBER_NAME_CHECKED(FPrismLookOverride, Translation));
	Rows.AddValue(EPrismLookPart::Rotation, GET_MEMBER_NAME_CHECKED(FPrismLookOverride, Rotation));
	AddRest(ChildBuilder, StructHandle, Rows.Added);
}

void FPrismInteractiveLookCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils&)
{
	PrismLookCustomizationsPrivate::SetTitleRow(StructHandle, HeaderRow, PrismLookCustomizationsPrivate::IsNamedByCategory(*StructHandle));
}

void FPrismInteractiveLookCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils&)
{
	using namespace PrismLookCustomizationsPrivate;
	const FString Key = FPrismOpenRow::GetKey(*StructHandle);
	const FPrismPanelSearch Search(ChildBuilder);
	TSet<FName> Added;
	for (const FName State : States)
	{
		Added.Add(State);
		const TSharedPtr<IPropertyHandle> Handle = StructHandle->GetChildHandle(State);
		if (!Handle.IsValid())
		{
			continue;
		}
		// Only the open state's row is there, so its place can hold the tabs. In a search every state is, by its name.
		IDetailPropertyRow& Row = ChildBuilder.AddProperty(Handle.ToSharedRef());
		Row.ShouldAutoExpand(true);
		Row.Visibility(ShowWhile([Key, State, Search]() { return Search.IsActive() || OpenTabs.FindRef(Key, States[0]) == State; }));
		Row.CustomWidget(/*bShowChildren*/ true)
		.FilterString(Handle->GetPropertyDisplayName())
		.WholeRowContent()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Center)
		[
			SNew(SPrismLazy, [StructHandle, Handle, Key, Search]() -> TSharedRef<SWidget>
			{
				return SNew(SWidgetSwitcher)
					.WidgetIndex_Lambda([Search]() { return Search.IsActive() ? 1 : 0; })
					+ SWidgetSwitcher::Slot().Padding(0.f, Gap)[MakeTabs(StructHandle, Key)]
					+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[PrismRowParts::MakeTitle(Handle->GetPropertyDisplayName())];
			})
		];
	}
	AddRest(ChildBuilder, StructHandle, Added);
}

#undef LOCTEXT_NAMESPACE
