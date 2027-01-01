#include "Themes/PrismThemeTokens.h"

#include "AssetRegistry/AssetData.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "ScopedTransaction.h"
#include "Sound/SoundBase.h"
#include "Styles/PrismGradientPreset.h"
#include "Styles/PrismStyleAsset.h"
#include "Themes/PrismThemeFamily.h"
#include "Tokens/PrismTokenKind.h"
#include "UObject/PropertyIterator.h"

#define LOCTEXT_NAMESPACE "PrismThemeTokens"

namespace PrismThemeTokensPrivate
{
	/** Parents and aliases that lead further than this are a loop or a mistake. */
	constexpr int32 MaxDepth = 32;

	const FMapProperty* FindMap(FName Name)
	{
		const FMapProperty* Map = FindFProperty<FMapProperty>(UPrismTheme::StaticClass(), Name);
		check(Map);
		return Map;
	}

	/** Every style, whatever its widget. The Details panel only offers those of one widget. */
	const FPrismTokenKind& GetStyleKind()
	{
		static const FPrismTokenKind Kind = PrismTokens::MakeStyleKind();
		return Kind;
	}

	/** On the theme and then its parents, until Visit returns true. */
	bool VisitChain(const UPrismTheme& Theme, TFunctionRef<bool(const UPrismTheme&)> Visit)
	{
		const UPrismTheme* Current = &Theme;
		for (int32 Depth = 0; Current && Depth < MaxDepth; ++Depth, Current = Current->Parent)
		{
			if (Visit(*Current))
			{
				return true;
			}
		}
		return false;
	}

	/** A map's value in this very theme. */
	const void* FindOwn(const FMapProperty* Map, const UPrismTheme& Theme, FName Token)
	{
		if (!Map)
		{
			return nullptr;
		}
		FScriptMapHelper Helper(Map, Map->ContainerPtrToValuePtr<void>(&Theme));
		return Helper.FindValueFromHash(&Token);
	}

	/** Why no token can have this name, whatever the themes have. */
	FText FindSpellingProblem(const FString& Trimmed)
	{
		if (Trimmed.IsEmpty() || FName(*Trimmed).IsNone())
		{
			return LOCTEXT("NoName", "Type a name, such as Primary.Hover.");
		}
		FText Reason;
		if (!FName::IsValidXName(Trimmed, TEXT(" ,\"'<>|\t\r\n"), &Reason) || Trimmed.StartsWith(TEXT(".")) || Trimmed.EndsWith(TEXT(".")))
		{
			return LOCTEXT("BadName", "Letters, digits and dots between them: Primary.Hover.");
		}
		return FText::GetEmpty();
	}

	bool HasOwn(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token)
	{
		return FindOwn(Table.Values, Theme, Token) || FindOwn(Table.Aliases, Theme, Token);
	}

	/** The nearest theme decides, and in it a value before an alias, as the theme itself looks a token up. */
	FName FindAlias(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token)
	{
		FName Alias;
		VisitChain(Theme, [&](const UPrismTheme& Current)
		{
			if (FindOwn(Table.Values, Current, Token))
			{
				return true;
			}
			const void* Found = FindOwn(Table.Aliases, Current, Token);
			Alias = Found ? *static_cast<const FName*>(Found) : NAME_None;
			return Found != nullptr;
		});
		return Alias;
	}

	void AddNames(const FMapProperty* Map, const UPrismTheme& Theme, TSet<FName>& Names)
	{
		if (Map)
		{
			FScriptMapHelper Helper(Map, Map->ContainerPtrToValuePtr<void>(&Theme));
			for (FScriptMapHelper::FIterator It = Helper.CreateIterator(); It; ++It)
			{
				Names.Add(*reinterpret_cast<const FName*>(Helper.GetKeyPtr(It)));
			}
		}
	}

	/** One write, seen by the undo buffer, open Details panels and every widget of the theme. */
	void Write(UPrismTheme& Theme, const FMapProperty* Map, EPropertyChangeType::Type Change, TFunctionRef<void()> Do)
	{
		FProperty* Property = const_cast<FMapProperty*>(Map);
		Theme.SetFlags(RF_Transactional);
		Theme.PreEditChange(Property);
		Do();
		const TArray<const UObject*> Objects = { &Theme };
		FPropertyChangedEvent Event(Property, Change, Objects);
		Theme.PostEditChangeProperty(Event);
	}

	void RemoveOwn(const FMapProperty* Map, UPrismTheme& Theme, FName Token)
	{
		if (Map)
		{
			FScriptMapHelper(Map, Map->ContainerPtrToValuePtr<void>(&Theme)).RemovePair(&Token);
		}
	}

	/** Whether a text can be one of a struct: "(Name=...)" with a member of it. The import itself passes over names it does not know. */
	bool NamesMemberOf(const UScriptStruct& Struct, const FString& Text)
	{
		int32 End = INDEX_NONE;
		return Text.StartsWith(TEXT("(")) && Text.FindChar(TEXT('='), End) && End - 1 < NAME_SIZE
			&& Struct.FindPropertyByName(FName(*Text.Mid(1, End - 1).TrimStartAndEnd()));
	}
}

bool FPrismTokenTable::IsColor() const
{
	const FStructProperty* Struct = CastField<FStructProperty>(Values->ValueProp);
	return Struct && Struct->Struct == TBaseStructure<FLinearColor>::Get();
}

bool FPrismTokenTable::IsNumber() const
{
	return Values->ValueProp->IsA<FFloatProperty>();
}

bool FPrismTokenTable::IsStruct() const
{
	return Values->ValueProp->IsA<FStructProperty>() && !IsColor();
}

bool FPrismTokenTable::IsIcon() const
{
	return AssetClass == UObject::StaticClass();
}

bool FPrismTokenTable::CanHold(const FAssetData& Asset) const
{
	return AssetClass && (IsIcon() ? Asset.IsInstanceOf(UTexture::StaticClass()) || Asset.IsInstanceOf(UMaterialInterface::StaticClass()) : Asset.IsInstanceOf(AssetClass));
}

const TArray<FPrismTokenTable>& PrismThemeTokens::GetTables()
{
	using namespace PrismThemeTokensPrivate;
	const auto Make = [](const FText& Title, const FText& Single, const TCHAR* Options, FName Values, FName Aliases = NAME_None, const UClass* AssetClass = nullptr)
	{
		const FPrismTokenKind* Kind = Options ? PrismTokens::FindKind(Options) : &GetStyleKind();
		check(Kind);
		return FPrismTokenTable{ Title, Single, Kind, FindMap(Values), Aliases.IsNone() ? nullptr : FindMap(Aliases), AssetClass };
	};
	static const TArray<FPrismTokenTable> Tables = {
		Make(LOCTEXT("Colors", "Colors"), LOCTEXT("OneColors", "Color"), TEXT("GetColorTokenOptions"), GET_MEMBER_NAME_CHECKED(UPrismTheme, Colors), GET_MEMBER_NAME_CHECKED(UPrismTheme, ColorAliases)),
		Make(LOCTEXT("Numbers", "Numbers"), LOCTEXT("OneNumbers", "Number"), TEXT("GetNumberTokenOptions"), GET_MEMBER_NAME_CHECKED(UPrismTheme, Numbers), GET_MEMBER_NAME_CHECKED(UPrismTheme, NumberAliases)),
		Make(LOCTEXT("Typography", "Typography"), LOCTEXT("OneTypography", "Text Style"), TEXT("GetTypographyTokenOptions"), GET_MEMBER_NAME_CHECKED(UPrismTheme, Typography)),
		Make(LOCTEXT("Fonts", "Fonts"), LOCTEXT("OneFonts", "Font"), TEXT("GetFontTokenOptions"), GET_MEMBER_NAME_CHECKED(UPrismTheme, Fonts)),
		Make(LOCTEXT("Shadows", "Shadows"), LOCTEXT("OneShadows", "Shadow"), TEXT("GetShadowTokenOptions"), GET_MEMBER_NAME_CHECKED(UPrismTheme, Shadows)),
		Make(LOCTEXT("Gradients", "Gradients"), LOCTEXT("OneGradients", "Gradient"), TEXT("GetGradientTokenOptions"), GET_MEMBER_NAME_CHECKED(UPrismTheme, Gradients), NAME_None, UPrismGradientPreset::StaticClass()),
		Make(LOCTEXT("Easings", "Easings"), LOCTEXT("OneEasings", "Easing"), TEXT("GetEasingTokenOptions"), GET_MEMBER_NAME_CHECKED(UPrismTheme, Easings)),
		Make(LOCTEXT("Icons", "Icons"), LOCTEXT("OneIcons", "Icon"), TEXT("GetIconTokenOptions"), GET_MEMBER_NAME_CHECKED(UPrismTheme, Icons), NAME_None, UObject::StaticClass()),
		Make(LOCTEXT("Sounds", "Sounds"), LOCTEXT("OneSounds", "Sound"), TEXT("GetSoundTokenOptions"), GET_MEMBER_NAME_CHECKED(UPrismTheme, Sounds), NAME_None, USoundBase::StaticClass()),
		Make(LOCTEXT("Styles", "Styles"), LOCTEXT("OneStyles", "Style"), nullptr, GET_MEMBER_NAME_CHECKED(UPrismTheme, Styles), NAME_None, UPrismStyleAsset::StaticClass()),
	};
	return Tables;
}

const FPrismTokenTable* PrismThemeTokens::FindTable(const FPrismTokenKind& Kind)
{
	return GetTables().FindByPredicate([&Kind](const FPrismTokenTable& Table) { return Table.Kind == &Kind; });
}

TArray<FName> PrismThemeTokens::GetTokens(const FPrismTokenTable& Table, TConstArrayView<const UPrismTheme*> Themes)
{
	using namespace PrismThemeTokensPrivate;
	TSet<FName> Names;
	TSet<const UPrismTheme*> Seen;
	for (const UPrismTheme* Theme : Themes)
	{
		VisitChain(*Theme, [&](const UPrismTheme& Current)
		{
			// The rest of the chain was read with another theme.
			bool bSeen = false;
			Seen.Add(&Current, &bSeen);
			if (!bSeen)
			{
				AddNames(Table.Values, Current, Names);
				AddNames(Table.Aliases, Current, Names);
			}
			return bSeen;
		});
	}
	Names.Remove(NAME_None);
	TArray<FName> Sorted = Names.Array();
	Sorted.Sort(FNameLexicalLess());
	return Sorted;
}

EPrismTokenSource PrismThemeTokens::GetSource(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token)
{
	if (PrismThemeTokensPrivate::HasOwn(Table, Theme, Token))
	{
		return EPrismTokenSource::Own;
	}
	return HasParentValue(Table, Theme, Token) ? EPrismTokenSource::Parent : EPrismTokenSource::Missing;
}

bool PrismThemeTokens::HasParentValue(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token)
{
	return FindParentWith(Table, Theme, Token) != nullptr;
}

const UPrismTheme* PrismThemeTokens::FindParentWith(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token)
{
	using namespace PrismThemeTokensPrivate;
	const UPrismTheme* Found = nullptr;
	if (Theme.Parent)
	{
		VisitChain(*Theme.Parent, [&](const UPrismTheme& Current)
		{
			Found = HasOwn(Table, Current, Token) ? &Current : nullptr;
			return Found != nullptr;
		});
	}
	return Found;
}

const void* PrismThemeTokens::FindValue(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token)
{
	using namespace PrismThemeTokensPrivate;
	const void* Value = nullptr;
	VisitChain(Theme, [&](const UPrismTheme& Current)
	{
		Value = FindOwn(Table.Values, Current, Token);
		return Value || FindOwn(Table.Aliases, Current, Token);
	});
	return Value;
}

bool PrismThemeTokens::LeadsTo(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token, FName Target)
{
	for (int32 Depth = 0; Depth < PrismThemeTokensPrivate::MaxDepth && !Token.IsNone(); ++Depth)
	{
		if (Token == Target)
		{
			return true;
		}
		Token = PrismThemeTokensPrivate::FindAlias(Table, Theme, Token);
	}
	return false;
}

FText PrismThemeTokens::FindNameProblem(const FPrismTokenTable& Table, TConstArrayView<const UPrismTheme*> Themes, const FString& Name)
{
	const FString Trimmed = Name.TrimStartAndEnd();
	const FText Problem = PrismThemeTokensPrivate::FindSpellingProblem(Trimmed);
	return Problem.IsEmpty() && GetTokens(Table, Themes).Contains(FName(*Trimmed)) ? FText::Format(LOCTEXT("Taken", "{0} already has {1}."), Table.Title, FText::FromString(Trimmed)) : Problem;
}

FText PrismThemeTokens::FindOwnNameProblem(const FPrismTokenTable& Table, const UPrismTheme& Theme, const FString& Name)
{
	const FString Trimmed = Name.TrimStartAndEnd();
	const FText Problem = PrismThemeTokensPrivate::FindSpellingProblem(Trimmed);
	return Problem.IsEmpty() && GetSource(Table, Theme, FName(*Trimmed)) == EPrismTokenSource::Own
		? FText::Format(LOCTEXT("TakenHere", "{0} already has its own {1}."), PrismThemeFamily::GetTitle(Theme), FText::FromString(Trimmed)) : Problem;
}

void PrismThemeTokens::SetValue(const FPrismTokenTable& Table, UPrismTheme& Theme, FName Token, const void* Value, EPropertyChangeType::Type Change)
{
	using namespace PrismThemeTokensPrivate;
	if (Token.IsNone())
	{
		return;
	}
	// A copy: the value can lie in the very map that grows.
	const FProperty* Property = Table.Values->ValueProp;
	void* Copy = FMemory::Malloc(Property->GetElementSize(), Property->GetMinAlignment());
	Property->InitializeValue(Copy);
	if (Value)
	{
		Property->CopyCompleteValue(Copy, Value);
	}
	else if (Table.IsColor())
	{
		*static_cast<FLinearColor*>(Copy) = FLinearColor::White;
	}
	Write(Theme, Table.Values, Change, [&]()
	{
		RemoveOwn(Table.Aliases, Theme, Token);
		FScriptMapHelper(Table.Values, Table.Values->ContainerPtrToValuePtr<void>(&Theme)).AddPair(&Token, Copy);
	});
	Property->DestroyValue(Copy);
	FMemory::Free(Copy);
}

bool PrismThemeTokens::IsTokenMap(const FProperty& Property)
{
	return GetTables().ContainsByPredicate([&Property](const FPrismTokenTable& Table) { return Table.Values == &Property || Table.Aliases == &Property; });
}

void PrismThemeTokens::Create(const FPrismNewToken& New, const void* Value)
{
	const FPrismTokenTable& Table = GetTables()[New.Table];
	if (!New.Theme)
	{
		return;
	}
	FScopedTransaction Transaction(FText::Format(LOCTEXT("Create", "Create Token {0}"), FText::FromName(New.Name)));
	if (!New.AliasOf.IsNone())
	{
		if (!SetAlias(Table, *New.Theme, New.Name, New.AliasOf))
		{
			Transaction.Cancel();
		}
		return;
	}
	const FSoftObjectPtr Asset(New.Asset);
	SetValue(Table, *New.Theme, New.Name, Table.AssetClass ? &Asset : Value);
}

void PrismThemeTokens::CreateOverParent(const FPrismNewToken& New)
{
	const FPrismTokenTable& Table = GetTables()[New.Table];
	if (!New.Theme)
	{
		return;
	}
	const FPrismTokenPreview Now = PrismTokens::Describe(*Table.Kind, *New.Theme, New.Name);
	Create(New, Now.Color.IsSet() ? static_cast<const void*>(&Now.Color.GetValue())
		: Now.Number.IsSet() ? static_cast<const void*>(&Now.Number.GetValue())
		: FindValue(Table, *New.Theme, New.Name));
}

bool PrismThemeTokens::SetAlias(const FPrismTokenTable& Table, UPrismTheme& Theme, FName Token, FName Target)
{
	using namespace PrismThemeTokensPrivate;
	if (!Table.Aliases || Token.IsNone() || Target.IsNone() || LeadsTo(Table, Theme, Target, Token))
	{
		return false;
	}
	const FScopedTransaction Transaction(FText::Format(LOCTEXT("SetAlias", "Make {0} an Alias"), FText::FromName(Token)));
	Write(Theme, Table.Aliases, EPropertyChangeType::ValueSet, [&]()
	{
		RemoveOwn(Table.Values, Theme, Token);
		FScriptMapHelper(Table.Aliases, Table.Aliases->ContainerPtrToValuePtr<void>(&Theme)).AddPair(&Token, &Target);
	});
	return true;
}

FString PrismThemeTokens::ExportToken(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token)
{
	const FName Alias = PrismThemeTokensPrivate::FindAlias(Table, Theme, Token);
	if (!Alias.IsNone())
	{
		return Alias.ToString();
	}
	FString Text;
	if (const void* Value = FindValue(Table, Theme, Token))
	{
		// Its own default: every member is written, those that are zero too.
		Table.Values->ValueProp->ExportTextItem_Direct(Text, Value, Value, nullptr, PPF_Copy);
	}
	return Text;
}

bool PrismThemeTokens::ImportToken(const FPrismTokenTable& Table, UPrismTheme& Theme, FName Token, const FString& Text)
{
	const FString Trimmed = Text.TrimStartAndEnd();
	if (Trimmed.IsEmpty() || Token.IsNone())
	{
		return false;
	}
	if (Table.Aliases && Trimmed.Len() < NAME_SIZE)
	{
		const FName Target(*Trimmed, FNAME_Find);
		if (!Target.IsNone() && GetTokens(Table, { &Theme }).Contains(Target))
		{
			return SetAlias(Table, Theme, Token, Target);
		}
	}
	const FProperty* Property = Table.Values->ValueProp;
	const FStructProperty* Struct = CastField<FStructProperty>(Property);
	if (Struct && !PrismThemeTokensPrivate::NamesMemberOf(*Struct->Struct, Trimmed))
	{
		return false;
	}
	FDefaultConstructedPropertyElement Value(Property);
	const TCHAR* End = Property->ImportText_Direct(*Trimmed, Value.GetObjAddress(), &Theme, PPF_Copy);
	if (!End || End == *Trimmed || *End)
	{
		return false;
	}
	if (Table.AssetClass)
	{
		const FSoftObjectPath Path = static_cast<const FSoftObjectPtr*>(Value.GetObjAddress())->ToSoftObjectPath();
		const UObject* Asset = FPackageName::IsValidLongPackageName(Path.GetLongPackageName(), /*bIncludeReadOnlyRoots*/ true) ? Path.TryLoad() : nullptr;
		if (!Asset || !Table.CanHold(FAssetData(Asset)))
		{
			return false;
		}
	}
	FPrismThemeTokenEdit(Table, Theme, Token).Set(Value.GetObjAddress());
	return true;
}

void PrismThemeTokens::Remove(const FPrismTokenTable& Table, UPrismTheme& Theme, FName Token)
{
	using namespace PrismThemeTokensPrivate;
	if (!HasOwn(Table, Theme, Token))
	{
		return;
	}
	const FScopedTransaction Transaction(FText::Format(LOCTEXT("Remove", "Remove {0} from Theme"), FText::FromName(Token)));
	Write(Theme, FindOwn(Table.Values, Theme, Token) ? Table.Values : Table.Aliases, EPropertyChangeType::ValueSet, [&]()
	{
		RemoveOwn(Table.Values, Theme, Token);
		RemoveOwn(Table.Aliases, Theme, Token);
	});
}

FPrismThemeTokenEdit::FPrismThemeTokenEdit(const FPrismTokenTable& InTable, UPrismTheme& InTheme, FName InToken)
	: Table(InTable)
	, Theme(&InTheme)
	, Token(InToken)
{
}

FPrismThemeTokenEdit::~FPrismThemeTokenEdit()
{
	End();
}

FText FPrismThemeTokenEdit::GetTitle() const
{
	return FText::Format(LOCTEXT("Edit", "Edit {0}"), FText::FromName(Token));
}

void FPrismThemeTokenEdit::Begin()
{
	if (!Transaction)
	{
		Transaction = MakeUnique<FScopedTransaction>(GetTitle());
		bChanged = false;
	}
}

void FPrismThemeTokenEdit::Set(const void* Value)
{
	UPrismTheme* Edited = Theme.Get();
	if (!Edited)
	{
		return;
	}
	if (Transaction)
	{
		bChanged = true;
		PrismThemeTokens::SetValue(Table, *Edited, Token, Value, EPropertyChangeType::Interactive);
		return;
	}
	const FScopedTransaction Single(GetTitle());
	PrismThemeTokens::SetValue(Table, *Edited, Token, Value);
}

void FPrismThemeTokenEdit::End()
{
	if (!Transaction)
	{
		return;
	}
	UPrismTheme* Edited = Theme.Get();
	const void* Last = Edited && bChanged ? PrismThemeTokens::FindValue(Table, *Edited, Token) : nullptr;
	if (Last)
	{
		// Tells whoever waits for the end of a drag.
		PrismThemeTokens::SetValue(Table, *Edited, Token, Last);
	}
	else
	{
		Transaction->Cancel();
	}
	Transaction.Reset();
}

#undef LOCTEXT_NAMESPACE
