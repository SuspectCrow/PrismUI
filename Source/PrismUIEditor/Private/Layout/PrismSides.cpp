#include "Layout/PrismSides.h"

#include "Core/PrismTypes.h"
#include "Layout/PrismNumberBox.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "PrismSides"

namespace PrismSidesPrivate
{
	bool Has(uint8 Mask, int32 Index)
	{
		return (Mask & PrismSideMask::Of(Index)) != 0;
	}

	/** One entry for each object. A handle the struct does not have gives Default for each. */
	template <typename ValueType, typename ParseType>
	bool ReadEach(const TSharedPtr<IPropertyHandle>& Handle, int32 Count, ValueType Default, ParseType Parse, TArray<ValueType>& Out)
	{
		Out.Init(Default, Count);
		if (!Handle.IsValid())
		{
			return true;
		}
		TArray<FString> Texts;
		if (Handle->GetPerObjectValues(Texts) != FPropertyAccess::Success || Texts.Num() != Count)
		{
			return false;
		}
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Out[Index] = Parse(Texts[Index]);
		}
		return true;
	}

	template <typename ValueType>
	void WriteEach(const TSharedPtr<IPropertyHandle>& Handle, const TArray<ValueType>& Before, const TArray<ValueType>& After, uint32 Flags)
	{
		if (Handle.IsValid() && Before != After)
		{
			TArray<FString> Texts;
			for (const ValueType& Value : After)
			{
				Texts.Add(LexToString(Value));
			}
			Handle->SetPerObjectValues(Texts, Flags);
		}
	}

	/** Some of the sides as the one token a chip shows. */
	class FSidesTokenField : public FPrismTokenField
	{
	public:
		FSidesTokenField(const FPrismTokenKind& InKind, TSharedRef<IPropertyHandle> InToken, TSharedPtr<IPropertyHandle> InValue, TSharedRef<FPrismSides> InSides, uint8 InMask)
			: FPrismTokenField(InKind, MoveTemp(InToken), MoveTemp(InValue))
			, Sides(MoveTemp(InSides))
			, Mask(InMask)
		{
		}

		virtual TOptional<FName> GetToken() const override { return Sides->GetToken(Mask); }

	protected:
		virtual void WriteToken(FName InToken, uint32 Flags) override { Sides->SetToken(Mask, InToken, Flags); }
		virtual void WriteDetached() override { Sides->Detach(Mask); }
		virtual TArray<TSharedRef<IPropertyHandle>> GetWritten() const override { return Sides->GetTokenHandles(); }

	private:
		TSharedRef<FPrismSides> Sides;
		uint8 Mask;
	};

	/** What the tokens beside a margin are called: the margin's name and this. */
	const TCHAR* TokensSuffix = TEXT("Tokens");

	bool IsStruct(const FProperty* Property, const UScriptStruct* Type)
	{
		const FStructProperty* Struct = CastField<FStructProperty>(Property);
		return Struct && Struct->Struct == Type;
	}

	void FindCornerTokens(const TSharedPtr<IPropertyHandle>& CornerTokens, FPrismSides::FHandles& Handles)
	{
		const FName Names[] = { GET_MEMBER_NAME_CHECKED(FPrismCornerTokens, TopLeft), GET_MEMBER_NAME_CHECKED(FPrismCornerTokens, TopRight),
			GET_MEMBER_NAME_CHECKED(FPrismCornerTokens, BottomRight), GET_MEMBER_NAME_CHECKED(FPrismCornerTokens, BottomLeft) };
		for (int32 Index = 0; Index < FPrismSides::Num && CornerTokens.IsValid(); ++Index)
		{
			Handles.SideTokens[Index] = CornerTokens->GetChildHandle(Names[Index]);
		}
	}

	void FindSideTokens(const TSharedPtr<IPropertyHandle>& SideTokens, FPrismSides::FHandles& Handles)
	{
		const FName Names[] = { GET_MEMBER_NAME_CHECKED(FPrismSideTokens, Left), GET_MEMBER_NAME_CHECKED(FPrismSideTokens, Top),
			GET_MEMBER_NAME_CHECKED(FPrismSideTokens, Right), GET_MEMBER_NAME_CHECKED(FPrismSideTokens, Bottom) };
		for (int32 Index = 0; Index < FPrismSides::Num && SideTokens.IsValid(); ++Index)
		{
			Handles.SideTokens[Index] = SideTokens->GetChildHandle(Names[Index]);
		}
	}

	bool FindValues(const TSharedPtr<IPropertyHandle>& Values, FPrismSides::FHandles& Handles)
	{
		const FName Members[2][FPrismSides::Num] =
		{
			{ TEXT("Left"), TEXT("Top"), TEXT("Right"), TEXT("Bottom") },
			// FPrismCornerRadius stores them clockwise from the top left.
			{ TEXT("X"), TEXT("Y"), TEXT("Z"), TEXT("W") }
		};
		for (int32 Index = 0; Index < FPrismSides::Num; ++Index)
		{
			Handles.Values[Index] = Values.IsValid() ? Values->GetChildHandle(Members[Handles.bCorners ? 1 : 0][Index]) : nullptr;
			if (!Handles.Values[Index].IsValid())
			{
				return false;
			}
		}
		return true;
	}
}

TSharedPtr<FPrismSides> FPrismSides::Make(const TSharedRef<IPropertyHandle>& Struct)
{
	const FStructProperty* Property = CastField<FStructProperty>(Struct->GetProperty());
	const UScriptStruct* Type = Property ? Property->Struct.Get() : nullptr;
	FHandles Handles;
	TSharedPtr<IPropertyHandle> Values = Struct;
	Handles.bCorners = Type == FPrismCornerRadius::StaticStruct();
	if (Handles.bCorners)
	{
		Handles.Token = Struct->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismCornerRadius, Token));
		Values = Struct->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismCornerRadius, Radii));
		PrismSidesPrivate::FindCornerTokens(Struct->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismCornerRadius, CornerTokens)), Handles);
	}
	else if (Type == FPrismPadding::StaticStruct())
	{
		Handles.Token = Struct->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismPadding, Token));
		Values = Struct->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismPadding, Values));
		const TSharedPtr<IPropertyHandle> SideTokens = Struct->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismPadding, SideTokens));
		PrismSidesPrivate::FindSideTokens(SideTokens, Handles);
	}
	else
	{
		PrismSidesPrivate::FindSideTokens(FindTokensOf(*Struct), Handles);
	}
	return PrismSidesPrivate::FindValues(Values, Handles) ? MakeShared<FPrismSides>(MoveTemp(Handles)) : TSharedPtr<FPrismSides>();
}

TSharedPtr<FPrismSides> FPrismSides::MakeWithTokens(const TSharedPtr<IPropertyHandle>& Margin, const TSharedPtr<IPropertyHandle>& SideTokens)
{
	FHandles Handles;
	PrismSidesPrivate::FindSideTokens(SideTokens, Handles);
	return PrismSidesPrivate::FindValues(Margin, Handles) ? MakeShared<FPrismSides>(MoveTemp(Handles)) : TSharedPtr<FPrismSides>();
}

TSharedPtr<IPropertyHandle> FPrismSides::FindTokensOf(const IPropertyHandle& Margin)
{
	const FProperty* Property = Margin.GetProperty();
	const UStruct* Owner = Property ? Property->GetOwnerStruct() : nullptr;
	const FName Name = Owner ? FName(Property->GetName() + PrismSidesPrivate::TokensSuffix) : FName();
	if (!Owner || !PrismSidesPrivate::IsStruct(Owner->FindPropertyByName(Name), FPrismSideTokens::StaticStruct()))
	{
		return nullptr;
	}
	const TSharedPtr<IPropertyHandle> Parent = Margin.GetParentHandle();
	return Parent.IsValid() ? Parent->GetChildHandle(Name, /*bRecurse*/ false) : nullptr;
}

bool FPrismSides::AreTokensOfMargin(const FProperty& Property)
{
	FString Name = Property.GetName();
	const UStruct* Owner = Property.GetOwnerStruct();
	return Owner && Name.RemoveFromEnd(PrismSidesPrivate::TokensSuffix)
		&& PrismSidesPrivate::IsStruct(Owner->FindPropertyByName(FName(Name)), TBaseStructure<FMargin>::Get());
}

FPrismSides::FPrismSides(FHandles InHandles)
	: Handles(MoveTemp(InHandles))
{
	const TSharedPtr<IPropertyHandle>& Any = Handles.Token.IsValid() ? Handles.Token : Handles.SideTokens[0];
	Kind = Any.IsValid() && Any->GetProperty() ? PrismTokens::FindKind(*Any->GetProperty()) : nullptr;
}

bool FPrismSides::CanHaveToken(uint8 Mask) const
{
	return Kind && (Handles.SideTokens[0].IsValid() || (Mask == PrismSideMask::All && Handles.Token.IsValid()));
}

TOptional<FName> FPrismSides::GetToken(uint8 Mask) const
{
	const auto Get = [](const TSharedPtr<IPropertyHandle>& Handle)
	{
		FName Name;
		return Handle.IsValid() && Handle->GetValue(Name) == FPropertyAccess::MultipleValues ? TOptional<FName>() : Name;
	};
	TOptional<FName> Result;
	for (int32 Index = 0; Index < Num; ++Index)
	{
		if (!PrismSidesPrivate::Has(Mask, Index))
		{
			continue;
		}
		TOptional<FName> Token = Get(Handles.SideTokens[Index]);
		if (Token.IsSet() && Token->IsNone())
		{
			Token = Get(Handles.Token);
		}
		if (!Token.IsSet() || (Result.IsSet() && *Result != *Token))
		{
			return {};
		}
		Result = Token;
	}
	return Result;
}

TOptional<float> FPrismSides::GetNumber(uint8 Mask) const
{
	TOptional<float> Result;
	for (int32 Index = 0; Index < Num; ++Index)
	{
		if (PrismSidesPrivate::Has(Mask, Index))
		{
			const TOptional<float> Number = PrismNumberBox::Read(*Handles.Values[Index]);
			if (!Number.IsSet() || (Result.IsSet() && *Result != *Number))
			{
				return {};
			}
			Result = Number;
		}
	}
	return Result;
}

TOptional<float> FPrismSides::GetShownNumber(uint8 Mask) const
{
	const TOptional<FName> Token = GetToken(Mask);
	if (!Token.IsSet())
	{
		return {};
	}
	if (!Token->IsNone())
	{
		TArray<UObject*> Objects;
		Handles.Values[0]->GetOuterObjects(Objects);
		const FPrismTokenPreview Given = PrismTokens::Describe(*Kind, PrismTokens::FindThemeFor(Objects.IsEmpty() ? nullptr : Objects[0]), *Token);
		if (Given.Number.IsSet())
		{
			return Given.Number;
		}
	}
	return GetNumber(Mask);
}

void FPrismSides::ReleaseForNumber(uint8 Mask)
{
	const TOptional<FName> Token = GetToken(Mask);
	if (!Token.IsSet() || !Token->IsNone())
	{
		Detach(CanHaveToken(Mask) ? Mask : PrismSideMask::All);
	}
}

void FPrismSides::SetToken(uint8 Mask, FName Token, uint32 Flags)
{
	FState Before;
	if (!CanHaveToken(Mask) || !Read(Before))
	{
		return;
	}
	FState After = Before;
	for (int32 Object = 0; Object < Before.Objects.Num(); ++Object)
	{
		// The same token on every side is the token for all four, so that the asset says it once.
		bool bSame = Handles.Token.IsValid();
		for (int32 Index = 0; Index < Num; ++Index)
		{
			FName& Side = After.SideTokens[Index][Object];
			if (PrismSidesPrivate::Has(Mask, Index))
			{
				Side = Token;
			}
			bSame &= (Side.IsNone() ? After.Token[Object] : Side) == Token;
		}
		if (bSame)
		{
			After.Token[Object] = Token;
			for (TArray<FName>& Side : After.SideTokens)
			{
				Side[Object] = FName();
			}
		}
	}
	Write(Before, After, LOCTEXT("SetToken", "Set Token"), Flags);
}

void FPrismSides::Detach(uint8 Mask)
{
	FState Before;
	if (!CanHaveToken(Mask) || !Read(Before))
	{
		return;
	}
	FState After = Before;
	for (int32 Object = 0; Object < Before.Objects.Num(); ++Object)
	{
		const UPrismTheme& Theme = PrismTokens::FindThemeFor(Before.Objects[Object]);
		const auto Find = [this, &Theme](FName Token)
		{
			return Token.IsNone() ? TOptional<float>() : PrismTokens::Describe(*Kind, Theme, Token).Number;
		};
		const FName Shared = Before.Token[Object];
		const TOptional<float> SharedNumber = Find(Shared);
		for (int32 Index = 0; Index < Num; ++Index)
		{
			FName& Side = After.SideTokens[Index][Object];
			float& Value = After.Values[Index][Object];
			const TOptional<float> SideNumber = Find(Side);
			if (PrismSidesPrivate::Has(Mask, Index))
			{
				Value = SideNumber.IsSet() ? *SideNumber : SharedNumber.Get(Value);
				Side = FName();
			}
			else if (Side.IsNone())
			{
				// The token for all four goes away below: the sides that stay with it take it as their own.
				Side = Shared;
			}
			else if (!SideNumber.IsSet())
			{
				// A lost token of its own: the side was drawn with the shared one's number.
				Value = SharedNumber.Get(Value);
			}
		}
		After.Token[Object] = FName();
	}
	Write(Before, After, LOCTEXT("Detach", "Detach from Token"));
}

bool FPrismSides::CanEdit() const
{
	return Handles.Values[0]->IsEditable();
}

TArray<TSharedRef<IPropertyHandle>> FPrismSides::GetTokenHandles() const
{
	TArray<TSharedRef<IPropertyHandle>> Result;
	if (Handles.Token.IsValid())
	{
		Result.Add(Handles.Token.ToSharedRef());
	}
	for (const TSharedPtr<IPropertyHandle>& Side : Handles.SideTokens)
	{
		if (Side.IsValid())
		{
			Result.Add(Side.ToSharedRef());
		}
	}
	return Result;
}

TArray<TSharedRef<IPropertyHandle>> FPrismSides::GetValueHandles(uint8 Mask) const
{
	TArray<TSharedRef<IPropertyHandle>> Result;
	for (int32 Index = 0; Index < Num; ++Index)
	{
		if (PrismSidesPrivate::Has(Mask, Index))
		{
			Result.Add(Handles.Values[Index].ToSharedRef());
		}
	}
	return Result;
}

TSharedRef<FPrismTokenField> FPrismSides::MakeTokenField(uint8 Mask)
{
	check(CanHaveToken(Mask));
	const TSharedPtr<IPropertyHandle>& Any = Handles.Token.IsValid() ? Handles.Token : Handles.SideTokens[0];
	return MakeShared<PrismSidesPrivate::FSidesTokenField>(*Kind, Any.ToSharedRef(), Handles.Values[0], AsShared(), Mask);
}

bool FPrismSides::Read(FState& Out) const
{
	using namespace PrismSidesPrivate;
	Handles.Values[0]->GetOuterObjects(Out.Objects);
	const int32 Count = Out.Objects.Num();
	const auto ToName = [](const FString& Text) { return FName(*Text); };
	const auto ToNumber = [](const FString& Text) { return FCString::Atof(*Text); };
	bool bRead = Count > 0 && ReadEach(Handles.Token, Count, FName(), ToName, Out.Token);
	for (int32 Index = 0; Index < Num; ++Index)
	{
		bRead = bRead && ReadEach(Handles.SideTokens[Index], Count, FName(), ToName, Out.SideTokens[Index])
			&& ReadEach(Handles.Values[Index], Count, 0.f, ToNumber, Out.Values[Index]);
	}
	return bRead;
}

void FPrismSides::Write(const FState& Before, const FState& After, const FText& Title, uint32 Flags)
{
	using namespace PrismSidesPrivate;
	const FScopedTransaction Transaction(Title, (Flags & EPropertyValueSetFlags::NotTransactable) == 0);
	for (int32 Index = 0; Index < Num; ++Index)
	{
		WriteEach(Handles.Values[Index], Before.Values[Index], After.Values[Index], Flags);
		WriteEach(Handles.SideTokens[Index], Before.SideTokens[Index], After.SideTokens[Index], Flags);
	}
	WriteEach(Handles.Token, Before.Token, After.Token, Flags);
}

#undef LOCTEXT_NAMESPACE
