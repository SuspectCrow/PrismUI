#include "Tokens/PrismTokenCustomizations.h"

#include "Core/PrismTypes.h"
#include "Customizations/PrismDetailRow.h"
#include "DetailWidgetRow.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Tokens/PrismColorValue.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/PrismTokenKind.h"
#include "Tokens/PrismTokenParts.h"

namespace PrismTokenCustomizationsPrivate
{
	/** The engine's name for the type of every FName property. */
	const FName NameType(TEXT("NameProperty"));

	/** The property with the metadata: for an element of an array, the array. */
	const FPrismTokenKind* FindKindOf(const IPropertyHandle& Handle)
	{
		const FProperty* Property = Handle.GetProperty();
		const FPrismTokenKind* Kind = Property ? PrismTokens::FindKind(*Property) : nullptr;
		const FArrayProperty* Array = Property && !Kind ? Property->GetOwner<FArrayProperty>() : nullptr;
		return Array ? PrismTokens::FindKind(*Array) : Kind;
	}

	/** Picks the names with a Prism token list out of all FName properties. */
	class FTokenIdentifier : public IPropertyTypeIdentifier
	{
	public:
		virtual bool IsPropertyTypeCustomized(const IPropertyHandle& Handle) const override
		{
			return FindKindOf(Handle) != nullptr;
		}
	};

	TSharedPtr<IPropertyTypeIdentifier> Identifier;
}

void PrismTokenCustomizations::Register(FPropertyEditorModule& PropertyEditor)
{
	using namespace PrismTokenCustomizationsPrivate;
	Identifier = MakeShared<FTokenIdentifier>();
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismColor::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismColorCustomization>(); }));
	PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismScalar::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismScalarCustomization>(); }));
	PropertyEditor.RegisterCustomPropertyTypeLayout(NameType,
		FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismTokenCustomization>(); }), Identifier);
}

void PrismTokenCustomizations::Unregister(FPropertyEditorModule& PropertyEditor)
{
	using namespace PrismTokenCustomizationsPrivate;
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismColor::StaticStruct()->GetFName());
	PropertyEditor.UnregisterCustomPropertyTypeLayout(FPrismScalar::StaticStruct()->GetFName());
	PropertyEditor.UnregisterCustomPropertyTypeLayout(NameType, Identifier);
	Identifier.Reset();
}

void FPrismColorCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils&)
{
	using namespace PrismTokenCustomizationsPrivate;
	const TSharedPtr<IPropertyHandle> Token = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Token));
	const TSharedPtr<IPropertyHandle> Value = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Value));
	const TSharedPtr<IPropertyHandle> Opacity = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Opacity));
	const FPrismTokenKind* Kind = Token.IsValid() ? FindKindOf(*Token) : nullptr;
	if (!Kind || !Value.IsValid() || !Opacity.IsValid())
	{
		PrismDetailRow::SetPlain(HeaderRow, StructHandle);
		return;
	}
	const TSharedRef<FPrismTokenField> Field = MakeShared<FPrismTokenField>(*Kind, Token.ToSharedRef(), Value);
	PrismDetailRow::Set(HeaderRow, StructHandle, PrismTokenParts::MakeRow(Field,
		PrismColorValue::MakeColorBox(Value.ToSharedRef()), PrismColorValue::MakePercentBox(Opacity.ToSharedRef())));
}

void FPrismScalarCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils&)
{
	using namespace PrismTokenCustomizationsPrivate;
	const TSharedPtr<IPropertyHandle> Token = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismScalar, Token));
	const TSharedPtr<IPropertyHandle> Value = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismScalar, Value));
	const FPrismTokenKind* Kind = Token.IsValid() ? FindKindOf(*Token) : nullptr;
	if (!Kind || !Value.IsValid())
	{
		PrismDetailRow::SetPlain(HeaderRow, StructHandle);
		return;
	}
	const TSharedRef<FPrismTokenField> Field = MakeShared<FPrismTokenField>(*Kind, Token.ToSharedRef(), Value);
	PrismDetailRow::Set(HeaderRow, StructHandle, PrismTokenParts::MakeRow(Field, Value->CreatePropertyValueWidget(false)));
}

void FPrismTokenCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> NameHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils&)
{
	using namespace PrismTokenCustomizationsPrivate;
	if (const FPrismTokenKind* Kind = FindKindOf(*NameHandle))
	{
		PrismDetailRow::Set(HeaderRow, NameHandle, PrismTokenParts::MakeRow(MakeShared<FPrismTokenField>(*Kind, NameHandle)));
		return;
	}
	PrismDetailRow::SetPlain(HeaderRow, NameHandle);
}
