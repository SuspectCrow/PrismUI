#include "Tokens/PrismTokenField.h"

#include "Layout/PrismNumberBox.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"
#include "UObject/Package.h"

#define LOCTEXT_NAMESPACE "PrismTokenField"

FPrismTokenField::FPrismTokenField(const FPrismTokenKind& InKind, TSharedRef<IPropertyHandle> InToken, TSharedPtr<IPropertyHandle> InValue)
	: Kind(InKind)
	, Token(MoveTemp(InToken))
	, Value(MoveTemp(InValue))
{
}

FPrismTokenField::~FPrismTokenField()
{
	EndTry();
}

TOptional<FName> FPrismTokenField::GetToken() const
{
	FName Name;
	return Token->GetValue(Name) == FPropertyAccess::MultipleValues ? TOptional<FName>() : Name;
}

bool FPrismTokenField::HasToken() const
{
	const TOptional<FName> Current = GetToken();
	return !Current.IsSet() || !Current->IsNone();
}

bool FPrismTokenField::CanEdit() const
{
	return Token->IsEditable();
}

void FPrismTokenField::SetToken(FName InToken)
{
	EndTry();
	const TOptional<FName> Current = GetToken();
	if (!Current.IsSet() || *Current != InToken)
	{
		// The handle opens no transaction of its own for the first write after a try: to it that one ends a drag.
		const FScopedTransaction Transaction(FText::Format(LOCTEXT("Set", "Set {0} Token"), Kind.Name));
		WriteToken(InToken, EPropertyValueSetFlags::DefaultFlags);
		ForgetPreview();
	}
}

void FPrismTokenField::Detach()
{
	EndTry();
	WriteDetached();
	ForgetPreview();
}

void FPrismTokenField::Try(FName InToken)
{
	if (!CanEdit())
	{
		return;
	}
	// Each try starts from what was there: one side's token can move the others' when it is written.
	EndTry();
	if (!Remember())
	{
		return;
	}
	CleanPackages.Reset();
	TArray<UPackage*> Packages;
	Token->GetOuterPackages(Packages);
	for (UPackage* Package : Packages)
	{
		if (Package && !Package->IsDirty())
		{
			CleanPackages.AddUnique(Package);
		}
	}
	bTrying = true;
	WriteToken(InToken, EPropertyValueSetFlags::InteractiveChange | EPropertyValueSetFlags::NotTransactable);
	ForgetPreview();
}

void FPrismTokenField::EndTry()
{
	if (!bTrying)
	{
		return;
	}
	bTrying = false;
	PutBack();
	for (const TWeakObjectPtr<UPackage>& Package : CleanPackages)
	{
		if (Package.IsValid())
		{
			Package->SetDirtyFlag(false);
		}
	}
	ForgetPreview();
}

bool FPrismTokenField::Remember()
{
	TriedHandles = GetWritten();
	TriedValues.Reset();
	for (const TSharedRef<IPropertyHandle>& Handle : TriedHandles)
	{
		if (Handle->GetPerObjectValues(TriedValues.AddDefaulted_GetRef()) != FPropertyAccess::Success)
		{
			return false;
		}
	}
	return true;
}

void FPrismTokenField::PutBack()
{
	for (int32 Index = 0; Index < TriedHandles.Num(); ++Index)
	{
		TArray<FString> Now;
		if (TriedHandles[Index]->GetPerObjectValues(Now) == FPropertyAccess::Success && Now != TriedValues[Index])
		{
			TriedHandles[Index]->SetPerObjectValues(TriedValues[Index], EPropertyValueSetFlags::InteractiveChange | EPropertyValueSetFlags::NotTransactable);
		}
	}
}

TArray<TSharedRef<IPropertyHandle>> FPrismTokenField::GetWritten() const
{
	return { Token };
}

void FPrismTokenField::WriteToken(FName InToken, uint32 Flags)
{
	Token->SetValue(InToken, Flags);
}

void FPrismTokenField::WriteDetached()
{
	const FScopedTransaction Transaction(FText::Format(LOCTEXT("Detach", "Detach {0} from Token"), Kind.Name));
	TArray<FString> Tokens;
	TArray<FString> Values;
	if (Value.IsValid() && Token->GetPerObjectValues(Tokens) == FPropertyAccess::Success && Value->GetPerObjectValues(Values) == FPropertyAccess::Success
		&& Tokens.Num() == Values.Num())
	{
		TArray<UObject*> Objects;
		Token->GetOuterObjects(Objects);
		for (int32 Index = 0; Index < Tokens.Num(); ++Index)
		{
			const UPrismTheme& Theme = PrismTokens::FindThemeFor(Objects.IsValidIndex(Index) ? Objects[Index] : nullptr);
			const FPrismTokenPreview Given = PrismTokens::Describe(Kind, Theme, FName(*Tokens[Index]));
			if (Given.Color.IsSet())
			{
				Values[Index] = Given.Color->ToString();
			}
			else if (Given.Number.IsSet())
			{
				Values[Index] = LexToString(*Given.Number);
			}
		}
		Value->SetPerObjectValues(Values);
	}
	Token->SetValue(FName());
}

const UPrismTheme& FPrismTokenField::GetTheme() const
{
	TArray<UObject*> Objects;
	Token->GetOuterObjects(Objects);
	return PrismTokens::FindThemeFor(Objects.IsEmpty() ? nullptr : Objects[0]);
}

const FPrismTokenPreview& FPrismTokenField::GetPreview() const
{
	if (!PreviewFrame.IsSet() || *PreviewFrame != GFrameCounter)
	{
		Preview = PrismTokens::Describe(Kind, GetTheme(), GetToken().Get(NAME_None));
		PreviewFrame = GFrameCounter;
	}
	return Preview;
}

FPrismTokenPreview FPrismTokenField::GetShownValue() const
{
	if (GetPreview().bFound)
	{
		return GetPreview();
	}
	FPrismTokenPreview Shown;
	Shown.Color = ReadColor();
	Shown.Number = ReadNumber();
	return Shown;
}

TOptional<FLinearColor> FPrismTokenField::GetShownColor() const
{
	const TOptional<FName> Current = GetToken();
	if (!Current.IsSet() || Current->IsNone())
	{
		return {};
	}
	return GetPreview().bFound ? GetPreview().Color : ReadColor();
}

TOptional<FLinearColor> FPrismTokenField::ReadColor() const
{
	if (!Value.IsValid() || !CastField<FStructProperty>(Value->GetProperty()))
	{
		return {};
	}
	FString Text;
	FLinearColor Color;
	return Value->GetValueAsFormattedString(Text, PPF_None) == FPropertyAccess::Success && Color.InitFromString(Text) ? Color : TOptional<FLinearColor>();
}

TOptional<float> FPrismTokenField::ReadNumber() const
{
	return Value.IsValid() && Value->GetProperty() && Value->GetProperty()->IsA<FNumericProperty>() ? PrismNumberBox::Read(*Value) : TOptional<float>();
}

#undef LOCTEXT_NAMESPACE
