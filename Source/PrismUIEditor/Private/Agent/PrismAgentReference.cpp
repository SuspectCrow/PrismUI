#include "Agent/PrismAgentReference.h"

#include "Blueprint/UserWidget.h"
#include "Core/PrismTheme.h"
#include "Engine/DataAsset.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/StructOnScope.h"
#include "UObject/TextProperty.h"
#include "UObject/UObjectIterator.h"

namespace PrismAgentReferencePrivate
{
	const TCHAR* const ReferenceFolder = TEXT("Reference");
	const TCHAR* const IndexFile = TEXT("INDEX.md");
	const TCHAR* const TokensFile = TEXT("TOKENS.md");
	const TCHAR* const Written = TEXT("Written from the code by the PrismAgentReference commandlet: do not edit.\n");

	FString OnOneLine(const FString& Text)
	{
		TArray<FString> Words;
		Text.ParseIntoArrayWS(Words);
		return FString::Join(Words, TEXT(" "));
	}

	template <typename FieldType>
	FString GetComment(const FieldType& Field)
	{
		return OnOneLine(Field.GetMetaData(TEXT("ToolTip")));
	}

	FString FirstSentence(const FString& Line)
	{
		const int32 End = Line.Find(TEXT(". "));
		return End == INDEX_NONE ? Line : Line.Left(End + 1);
	}

	/** Part of what a project sees, not a test's or a private helper. */
	bool IsPublic(const UStruct& Type)
	{
		return Type.GetOutermost()->GetName() == TEXT("/Script/PrismUI") && Type.GetMetaData(TEXT("ModuleRelativePath")).StartsWith(TEXT("Public/"));
	}

	FString ToShortNumber(double Number)
	{
		return FString::SanitizeFloat(FMath::RoundToDouble(Number * 1000.0) / 1000.0, 0);
	}

	const UEnum* FindEnum(const FProperty& Property)
	{
		if (const FEnumProperty* Enum = CastField<FEnumProperty>(&Property))
		{
			return Enum->GetEnum();
		}
		const FByteProperty* Byte = CastField<FByteProperty>(&Property);
		return Byte ? Byte->Enum.Get() : nullptr;
	}

	/** The type as the reference names it: a Prism type is the name of its page. */
	FString GetTypeName(const FProperty& Property)
	{
		if (const UEnum* Enum = FindEnum(Property))
		{
			TArray<FString> Values;
			for (int32 Index = 0; Index < Enum->NumEnums() - (Enum->ContainsExistingMax() ? 1 : 0); ++Index)
			{
				if (!Enum->HasMetaData(TEXT("Hidden"), Index))
				{
					Values.Add(Enum->GetNameStringByIndex(Index));
				}
			}
			return Enum->GetName() + TEXT("(") + FString::Join(Values, TEXT("|")) + TEXT(")");
		}
		if (const FArrayProperty* Array = CastField<FArrayProperty>(&Property))
		{
			return TEXT("Array<") + GetTypeName(*Array->Inner) + TEXT(">");
		}
		if (const FMapProperty* Map = CastField<FMapProperty>(&Property))
		{
			return TEXT("Map<") + GetTypeName(*Map->KeyProp) + TEXT(", ") + GetTypeName(*Map->ValueProp) + TEXT(">");
		}
		if (const FStructProperty* Struct = CastField<FStructProperty>(&Property))
		{
			return Struct->Struct->GetName();
		}
		if (const FClassProperty* Class = CastField<FClassProperty>(&Property))
		{
			return TEXT("Class<") + Class->MetaClass->GetName() + TEXT(">");
		}
		if (const FSoftClassProperty* SoftClass = CastField<FSoftClassProperty>(&Property))
		{
			return TEXT("SoftClass<") + SoftClass->MetaClass->GetName() + TEXT(">");
		}
		if (const FSoftObjectProperty* Soft = CastField<FSoftObjectProperty>(&Property))
		{
			return TEXT("Soft<") + Soft->PropertyClass->GetName() + TEXT(">");
		}
		if (const FObjectPropertyBase* Object = CastField<FObjectPropertyBase>(&Property))
		{
			return Object->PropertyClass->GetName();
		}
		if (Property.IsA<FBoolProperty>())
		{
			return TEXT("bool");
		}
		FString Type = Property.GetCPPType();
		Type.RemoveFromStart(TEXT("F"), ESearchCase::CaseSensitive);
		return Type;
	}

	/** A plain value that is not simply off, zero or empty: those say nothing. */
	FString GetDefault(const FProperty& Property, const void* Container)
	{
		const void* Value = Property.ContainerPtrToValuePtr<void>(Container);
		if (const FBoolProperty* Bool = CastField<FBoolProperty>(&Property))
		{
			return Bool->GetPropertyValue(Value) ? TEXT(" = true") : FString();
		}
		if (const FTextProperty* Text = CastField<FTextProperty>(&Property))
		{
			const FString String = Text->GetPropertyValue(Value).ToString();
			return String.IsEmpty() ? FString() : FString::Printf(TEXT(" = \"%s\""), *String);
		}
		if (FindEnum(Property) || Property.IsA<FNameProperty>())
		{
			FString String;
			Property.ExportTextItem_Direct(String, Value, nullptr, nullptr, PPF_None);
			return String.IsEmpty() || String == TEXT("None") ? FString() : TEXT(" = ") + String;
		}
		if (const FNumericProperty* Number = CastField<FNumericProperty>(&Property))
		{
			const double Double = Number->IsFloatingPoint() ? Number->GetFloatingPointPropertyValue(Value) : static_cast<double>(Number->GetSignedIntPropertyValue(Value));
			return Double == 0.0 ? FString() : TEXT(" = ") + ToShortNumber(Double);
		}
		return FString();
	}

	FString GetParameters(const UFunction& Function)
	{
		TArray<FString> Parameters;
		FString Returned;
		for (const FProperty* Property : TFieldRange<FProperty>(&Function))
		{
			if (Property->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				Returned = TEXT(" -> ") + GetTypeName(*Property);
			}
			else if (Property->HasAnyPropertyFlags(CPF_Parm))
			{
				const bool bOut = Property->HasAnyPropertyFlags(CPF_OutParm) && !Property->HasAnyPropertyFlags(CPF_ConstParm);
				Parameters.Add((bOut ? TEXT("out ") : TEXT("")) + Property->GetName() + TEXT(": ") + GetTypeName(*Property));
			}
		}
		return TEXT("(") + FString::Join(Parameters, TEXT(", ")) + TEXT(")") + Returned;
	}

	FString GetLimits(const FProperty& Property)
	{
		FString Limits;
		const FString Min = Property.GetMetaData(TEXT("ClampMin"));
		const FString Max = Property.GetMetaData(TEXT("ClampMax"));
		if (!Min.IsEmpty() || !Max.IsEmpty())
		{
			Limits += FString::Printf(TEXT(" [%s..%s]"), *Min, *Max);
		}
		const FString Condition = Property.GetMetaData(TEXT("EditCondition"));
		if (!Condition.IsEmpty())
		{
			Limits += TEXT(" {if ") + Condition + TEXT("}");
		}
		return Limits;
	}

	FString MakeLine(const FString& Head, const FString& Comment)
	{
		return TEXT("- `") + Head + TEXT("`") + (Comment.IsEmpty() ? FString() : TEXT(": ") + Comment);
	}

	void AddSection(FString& Page, const TCHAR* Heading, const TArray<FString>& Lines)
	{
		if (Lines.Num() > 0)
		{
			Page += FString::Printf(TEXT("\n## %s\n\n"), Heading) + FString::Join(Lines, TEXT("\n")) + TEXT("\n");
		}
	}

	void AddProperties(FString& Page, const UStruct& Type)
	{
		const UClass* Class = Cast<UClass>(&Type);
		const TUniquePtr<FStructOnScope> Instance = Class ? nullptr : MakeUnique<FStructOnScope>(&Type);
		const void* Defaults = Class ? static_cast<const void*>(Class->GetDefaultObject()) : Instance->GetStructMemory();
		TArray<FString> Settings;
		TArray<FString> Parts;
		TArray<FString> Events;
		for (const FProperty* Property : TFieldRange<FProperty>(&Type, EFieldIteratorFlags::ExcludeSuper))
		{
			const FString Comment = GetComment(*Property);
			if (Property->HasAnyPropertyFlags(CPF_Deprecated))
			{
				continue;
			}
			if (const FMulticastDelegateProperty* Delegate = CastField<FMulticastDelegateProperty>(Property))
			{
				if (Property->HasAnyPropertyFlags(CPF_BlueprintAssignable))
				{
					Events.Add(MakeLine(Property->GetName() + GetParameters(*Delegate->SignatureFunction), Comment));
				}
			}
			else if (Property->HasMetaData(TEXT("BindWidget")) || Property->HasMetaData(TEXT("BindWidgetOptional")))
			{
				Parts.Add(MakeLine(Property->GetName() + TEXT(": ") + GetTypeName(*Property), Comment));
			}
			else if (Property->HasAnyPropertyFlags(CPF_Edit | CPF_BlueprintVisible))
			{
				Settings.Add(MakeLine(Property->GetName() + TEXT(": ") + GetTypeName(*Property) + GetDefault(*Property, Defaults) + GetLimits(*Property), Comment));
			}
		}
		AddSection(Page, TEXT("Settings"), Settings);
		AddSection(Page, TEXT("Widgets a Blueprint of it can have, by name"), Parts);
		AddSection(Page, TEXT("Events"), Events);
	}

	void AddFunctions(FString& Page, const UStruct& Type)
	{
		TArray<FString> Functions;
		TArray<FString> Plain;
		for (const UFunction* Function : TFieldRange<UFunction>(&Type, EFieldIteratorFlags::ExcludeSuper))
		{
			if (!Function->HasAnyFunctionFlags(FUNC_BlueprintCallable | FUNC_BlueprintEvent) || Function->HasAnyFunctionFlags(FUNC_Private))
			{
				continue;
			}
			const FString NodeName = Function->GetMetaData(TEXT("DisplayName"));
			const FString Signature = Function->GetName() + GetParameters(*Function) + (NodeName.IsEmpty() ? FString() : TEXT(" node \"") + NodeName + TEXT("\""));
			const FString Comment = GetComment(*Function);
			if (Comment.IsEmpty())
			{
				Plain.Add(TEXT("`") + Signature + TEXT("`"));
			}
			else
			{
				Functions.Add(MakeLine(Signature, Comment));
			}
		}
		Functions.Sort();
		Plain.Sort();
		if (Plain.Num() > 0)
		{
			Functions.Add(TEXT("- ") + FString::Join(Plain, TEXT(", ")));
		}
		AddSection(Page, TEXT("Functions"), Functions);
	}

	FString MakePage(const UStruct& Type)
	{
		FString Page = FString::Printf(TEXT("# %s\n\n"), *Type.GetName());
		if (const UStruct* Parent = Type.GetSuperStruct())
		{
			Page += FString::Printf(TEXT("Parent: %s (%s)\n\n"), *Parent->GetName(), IsPublic(*Parent) ? TEXT("its page has the inherited settings") : TEXT("engine"));
		}
		Page += GetComment(Type) + TEXT("\n");
		AddProperties(Page, Type);
		AddFunctions(Page, Type);
		return Page;
	}

	template <typename DescribeType>
	void AddTokens(FString& Page, const TCHAR* Heading, const UPrismTheme& Theme, void (UPrismTheme::*Getter)(TArray<FName>&) const, DescribeType Describe)
	{
		TArray<FName> Names;
		(Theme.*Getter)(Names);
		TArray<FString> Entries;
		for (const FName& Name : Names)
		{
			Entries.Add(Name.ToString() + Describe(Name));
		}
		if (Entries.Num() > 0)
		{
			Page += FString::Printf(TEXT("\n**%s:** "), Heading) + FString::Join(Entries, TEXT(", ")) + TEXT("\n");
		}
	}

	FString MakeTokensPage()
	{
		const UPrismTheme& Theme = *UPrismTheme::GetBuiltInTheme();
		const auto NameOnly = [](FName) { return FString(); };
		FString Page = FString(TEXT("# Tokens of the built-in dark theme\n\n")) + Written
			+ TEXT("\nA project's own theme can add names and change values: read its Colors, Numbers, Typography... maps. Text sizes are Figma pixels.\n");
		AddTokens(Page, TEXT("Colors"), Theme, &UPrismTheme::GetColorTokens, [&Theme](FName Name) { return TEXT(" #") + Theme.GetColor(Name).ToFColorSRGB().ToHex(); });
		AddTokens(Page, TEXT("Numbers"), Theme, &UPrismTheme::GetNumberTokens, [&Theme](FName Name) { return TEXT(" ") + ToShortNumber(Theme.GetNumber(Name)); });
		AddTokens(Page, TEXT("Typography"), Theme, &UPrismTheme::GetTypographyTokens, [&Theme](FName Name)
		{
			const FPrismTypography* Text = Theme.FindTypography(Name);
			return TEXT(" ") + Text->Typeface.ToString() + TEXT(" ") + ToShortNumber(Text->Size);
		});
		AddTokens(Page, TEXT("Fonts"), Theme, &UPrismTheme::GetFontTokens, NameOnly);
		AddTokens(Page, TEXT("Shadows"), Theme, &UPrismTheme::GetShadowTokens, NameOnly);
		AddTokens(Page, TEXT("Gradients"), Theme, &UPrismTheme::GetGradientTokens, NameOnly);
		AddTokens(Page, TEXT("Easings"), Theme, &UPrismTheme::GetEasingTokens, NameOnly);
		AddTokens(Page, TEXT("Icons"), Theme, &UPrismTheme::GetIconTokens, NameOnly);
		AddTokens(Page, TEXT("Sounds"), Theme, &UPrismTheme::GetSoundTokens, NameOnly);
		AddTokens(Page, TEXT("Styles"), Theme, &UPrismTheme::GetStyleTokens, NameOnly);
		return Page;
	}
}

FString PrismAgentReference::GetFolder()
{
	return IPluginManager::Get().FindPlugin(TEXT("PrismUI"))->GetBaseDir() / TEXT("AI");
}

TMap<FString, FString> PrismAgentReference::Build()
{
	using namespace PrismAgentReferencePrivate;
	TArray<const UStruct*> Types;
	for (const UStruct* Type : TObjectRange<UStruct>())
	{
		const UClass* Class = Cast<UClass>(Type);
		if ((Type->IsA<UScriptStruct>() || (Class && !Class->HasAnyClassFlags(CLASS_Interface))) && IsPublic(*Type))
		{
			Types.Add(Type);
		}
	}
	Types.Sort([](const UStruct& A, const UStruct& B) { return A.GetName() < B.GetName(); });

	TMap<FString, FString> Pages;
	TArray<FString> Widgets;
	TArray<FString> Assets;
	TArray<FString> Nodes;
	TArray<FString> Structs;
	for (const UStruct* Type : Types)
	{
		Pages.Add(FString(ReferenceFolder) / Type->GetName() + TEXT(".md"), MakePage(*Type));
		const FString Sentence = FirstSentence(GetComment(*Type));
		TArray<FString>& Lines = Type->IsChildOf<UWidget>() ? Widgets : Type->IsChildOf<UDataAsset>() ? Assets : Type->IsA<UClass>() ? Nodes : Structs;
		Lines.Add(TEXT("- ") + Type->GetName() + (Sentence.IsEmpty() ? FString() : TEXT(": ") + Sentence));
	}

	FString Index = FString(TEXT("# Index of the reference\n\n")) + Written + TEXT("\nEach name is a page: `Reference/<name>.md`.\n");
	AddSection(Index, TEXT("Widgets"), Widgets);
	AddSection(Index, TEXT("Assets"), Assets);
	AddSection(Index, TEXT("Nodes, subsystems, components and settings"), Nodes);
	AddSection(Index, TEXT("Types inside them"), Structs);
	Pages.Add(IndexFile, Index);
	Pages.Add(TokensFile, MakeTokensPage());
	return Pages;
}

TArray<FString> PrismAgentReference::FindStale(const TMap<FString, FString>& Pages)
{
	using namespace PrismAgentReferencePrivate;
	const FString Folder = GetFolder();
	TArray<FString> Stale;
	for (const TPair<FString, FString>& Page : Pages)
	{
		FString Text;
		FFileHelper::LoadFileToString(Text, *(Folder / Page.Key));
		// Git can give a text file Windows line ends.
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		if (!Text.Equals(Page.Value, ESearchCase::CaseSensitive))
		{
			Stale.Add(Page.Key);
		}
	}
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Folder / ReferenceFolder / TEXT("*.md")), /*Files*/ true, /*Directories*/ false);
	for (const FString& File : Files)
	{
		const FString Path = FString(ReferenceFolder) / File;
		if (!Pages.Contains(Path))
		{
			Stale.Add(Path);
		}
	}
	return Stale;
}
