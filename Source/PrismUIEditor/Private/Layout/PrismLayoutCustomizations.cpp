#include "Layout/PrismLayoutCustomizations.h"

#include "Components/PanelSlot.h"
#include "Components/Widget.h"
#include "Core/PrismTypes.h"
#include "Customizations/PrismDetailRow.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "Layout/PrismOpenRows.h"
#include "Layout/PrismSides.h"
#include "Layout/PrismSidesRow.h"
#include "Layout/PrismSizeLimits.h"
#include "Layout/PrismSizeRow.h"
#include "PrismEditorClasses.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismLayoutCustomizations"

namespace PrismLayoutCustomizationsPrivate
{
	/** The engine's name for FMargin, which it customizes itself. */
	const FName MarginType(TEXT("Margin"));

	/** True when every selected object is the slot of a Prism widget. */
	bool IsInPrismSlots(const IPropertyHandle& Handle)
	{
		TArray<UObject*> Objects;
		Handle.GetOuterObjects(Objects);
		return !Objects.IsEmpty() && !Objects.ContainsByPredicate([](const UObject* Object)
		{
			const UPanelSlot* Slot = Cast<UPanelSlot>(Object);
			return !Slot || !Slot->Content || !PrismEditorClasses::FindPrismClass(Slot->Content->GetClass());
		});
	}

	/** Picks the margins Prism's own classes and structs hold, and the padding of the slot around a Prism widget. */
	class FMarginIdentifier : public IPropertyTypeIdentifier
	{
	public:
		virtual bool IsPropertyTypeCustomized(const IPropertyHandle& Handle) const override
		{
			const FProperty* Property = Handle.GetProperty();
			const UStruct* Owner = Property ? Property->GetOwnerStruct() : nullptr;
			// A canvas slot's Offsets are a place and a size, not a padding: they belong to a struct, not to the slot.
			return PrismEditorClasses::IsPrism(Owner) || (Owner && Owner->IsChildOf(UPanelSlot::StaticClass()) && IsInPrismSlots(Handle));
		}
	};

	/** Picks the tokens that stand beside a margin of Prism's: they show in the margin's row. */
	class FMarginTokensIdentifier : public IPropertyTypeIdentifier
	{
	public:
		virtual bool IsPropertyTypeCustomized(const IPropertyHandle& Handle) const override
		{
			const FProperty* Property = Handle.GetProperty();
			return Property && PrismEditorClasses::IsPrism(Property->GetOwnerStruct()) && FPrismSides::AreTokensOfMargin(*Property);
		}
	};

	/** A row that is not there. */
	class FHiddenRowCustomization : public IPropertyTypeCustomization
	{
	public:
		virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override
		{
			HeaderRow.Visibility(EVisibility::Collapsed);
		}
		virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override {}
	};

	TSharedPtr<IPropertyTypeIdentifier> Identifier;
	TSharedPtr<IPropertyTypeIdentifier> TokensIdentifier;

	/** The row's arrow gives back the margin and the tokens beside it, in one undo step. */
	FResetToDefaultOverride MakeReset(const TSharedRef<IPropertyHandle>& Margin, const TSharedRef<IPropertyHandle>& Tokens)
	{
		return FResetToDefaultOverride::Create(
			FIsResetToDefaultVisible::CreateLambda([Margin, Tokens](TSharedPtr<IPropertyHandle>) { return Margin->DiffersFromDefault() || Tokens->DiffersFromDefault(); }),
			FResetToDefaultHandler::CreateLambda([Margin, Tokens](TSharedPtr<IPropertyHandle>)
			{
				const FScopedTransaction Transaction(LOCTEXT("Reset", "Reset to Default"));
				for (const TSharedRef<IPropertyHandle>& Handle : { Margin, Tokens })
				{
					if (Handle->DiffersFromDefault())
					{
						Handle->ResetToDefault();
					}
				}
			}));
	}

	void AddRow(IDetailChildrenBuilder& ChildBuilder, const FText& Name, TFunction<bool()> IsShown, const TSharedRef<SWidget>& Value)
	{
		ChildBuilder.AddCustomRow(Name)
		.Visibility(TAttribute<EVisibility>::CreateLambda([IsShown = MoveTemp(IsShown)]() { return IsShown() ? EVisibility::Visible : EVisibility::Collapsed; }))
		.NameContent()
		[
			SNew(STextBlock)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.Text(Name)
		]
		.ValueContent()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Center)
		[
			Value
		];
	}
}

void PrismLayoutCustomizations::Register(FPropertyEditorModule& PropertyEditor)
{
	using namespace PrismLayoutCustomizationsPrivate;
	Identifier = MakeShared<FMarginIdentifier>();
	const FOnGetPropertyTypeCustomizationInstance MakeSidesRow = FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismSidesCustomization>(); });
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismPadding::StaticStruct()->GetFName(), MakeSidesRow);
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismCornerRadius::StaticStruct()->GetFName(), MakeSidesRow);
	PropertyEditor.RegisterCustomPropertyTypeLayout(MarginType, MakeSidesRow, Identifier);
	TokensIdentifier = MakeShared<FMarginTokensIdentifier>();
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismSideTokens::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FHiddenRowCustomization>(); }), TokensIdentifier);
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismSizeConstraints::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismSizeCustomization>(); }));
}

void PrismLayoutCustomizations::Unregister(FPropertyEditorModule& PropertyEditor)
{
	using namespace PrismLayoutCustomizationsPrivate;
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismPadding::StaticStruct()->GetFName());
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismCornerRadius::StaticStruct()->GetFName());
	PropertyEditor.UnregisterCustomPropertyTypeLayout(MarginType, Identifier);
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismSizeConstraints::StaticStruct()->GetFName());
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismSideTokens::StaticStruct()->GetFName(), TokensIdentifier);
	Identifier.Reset();
	TokensIdentifier.Reset();
}

void FPrismSidesCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils)
{
	using namespace PrismLayoutCustomizationsPrivate;
	Sides = FPrismSides::Make(StructHandle);
	bCorners = Sides.IsValid() && Sides->AreCorners();
	if (!Sides.IsValid())
	{
		PrismDetailRow::SetPlain(HeaderRow, StructHandle);
		return;
	}
	const FPrismOpenRow Row(StructHandle, Utils.GetPropertyUtilities());
	PrismDetailRow::Set(HeaderRow, StructHandle, PrismSidesRow::MakeHeader(Sides.ToSharedRef(), bCorners ? EPrismSidesLook::Corners : EPrismSidesLook::Sides,
		[Row]() { return Row.IsOpen(); }, [Row]() { Row.Toggle(); }));
	if (const TSharedPtr<IPropertyHandle> Tokens = FPrismSides::FindTokensOf(*StructHandle))
	{
		HeaderRow.OverrideResetToDefault(MakeReset(StructHandle, Tokens.ToSharedRef()));
	}
	// Always open for the panel; the row below hides itself while it is closed, and with it the panel's arrow.
	HeaderRow.ShouldAutoExpand(true);
}

void FPrismSidesCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils)
{
	if (!Sides.IsValid())
	{
		return;
	}
	const FText Search = bCorners ? LOCTEXT("CornerSearch", "Top Left Right Bottom Corner") : LOCTEXT("SideSearch", "Left Top Right Bottom");
	ChildBuilder.AddCustomRow(Search)
	.Visibility(TAttribute<EVisibility>::CreateLambda([Row = FPrismOpenRow(StructHandle, Utils.GetPropertyUtilities())]() { return Row.IsOpen() ? EVisibility::Visible : EVisibility::Collapsed; }))
	.WholeRowContent()
	.HAlign(HAlign_Fill)
	[
		PrismSidesRow::MakeFour(Sides.ToSharedRef(), bCorners ? EPrismSidesLook::Corners : EPrismSidesLook::Sides)
	];
}

void FPrismSizeCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils&)
{
	Limits = FPrismSizeLimits::Make(StructHandle);
	if (!Limits.IsValid())
	{
		PrismDetailRow::SetPlain(HeaderRow, StructHandle);
		return;
	}
	PrismDetailRow::Set(HeaderRow, StructHandle, PrismSizeRow::MakeHeader(Limits.ToSharedRef()));
	HeaderRow.FilterString(LOCTEXT("SizeSearch", "Size Width Height Min Max Aspect Ratio"));
	// A limit that is set has to be seen.
	HeaderRow.ShouldAutoExpand(true);
}

void FPrismSizeCustomization::CustomizeChildren(TSharedRef<IPropertyHandle>, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils&)
{
	using namespace PrismLayoutCustomizationsPrivate;
	if (!Limits.IsValid())
	{
		return;
	}
	const TSharedRef<FPrismSizeLimits> Shown = Limits.ToSharedRef();
	const auto AddPair = [&ChildBuilder, &Shown](const FText& Name, EPrismSizeLimit Width, EPrismSizeLimit Height)
	{
		AddRow(ChildBuilder, Name, [Shown, Width, Height]() { return Shown->IsOnAnywhere(Width) || Shown->IsOnAnywhere(Height); }, PrismSizeRow::MakePair(Shown, Width, Height));
	};
	AddPair(LOCTEXT("Min", "Min"), EPrismSizeLimit::MinWidth, EPrismSizeLimit::MinHeight);
	AddPair(LOCTEXT("Max", "Max"), EPrismSizeLimit::MaxWidth, EPrismSizeLimit::MaxHeight);
	AddRow(ChildBuilder, LOCTEXT("Ratio", "Aspect Ratio"), [Shown]() { return Shown->IsOnAnywhere(EPrismSizeLimit::Ratio); }, PrismSizeRow::MakeRatio(Shown));
}

#undef LOCTEXT_NAMESPACE
