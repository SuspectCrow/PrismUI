// PrismTokenCheck's search for token names in the properties of styles and widgets.
#include "Validation/PrismTokenCheck.h"

#include "Blueprint/UserWidget.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismUISettings.h"
#include "EditConditionEvaluator.h"
#include "Extensions/UIComponent.h"
#include "Styles/PrismStyleAsset.h"
#include "Tokens/PrismTokenKind.h"
#include "UIComponentWidgetBlueprintExtension.h"
#include "UObject/UnrealType.h"
#include "WidgetBlueprint.h"

#define LOCTEXT_NAMESPACE "PrismTokenCheck"

namespace PrismTokenCheckPrivate
{
	/** Deeper than any real widget tree; stops a malformed parent chain from looping forever. */
	constexpr int32 MaxAncestorDepth = 128;

	class FTokenSearch
	{
	public:
		/** Decides for a name that none of the themes has whether another theme explains it. */
		using FIsKnownElsewhere = TFunction<bool(const FPrismTokenKind& Kind, FName Token)>;

		FTokenSearch(TConstArrayView<const UPrismTheme*> InThemes, const FText& InWhere, TArray<PrismTokenCheck::FIssue>& InIssues, FIsKnownElsewhere InIsKnownElsewhere = nullptr)
			: Themes(InThemes)
			, Where(InWhere)
			, Issues(InIssues)
			, IsKnownElsewhere(MoveTemp(InIsKnownElsewhere))
		{
		}

		void SearchObject(const UObject& Object)
		{
			const UObject* Defaults = Object.GetArchetype();
			for (TFieldIterator<FProperty> It(Object.GetClass()); It; ++It)
			{
				const FProperty& Property = **It;
				if (Property.HasAnyPropertyFlags(CPF_Transient) || !Property.HasAnyPropertyFlags(CPF_Edit))
				{
					continue;
				}
				// What comes from the class is the class's: the plugin's own tokens, or a Blueprint that is checked itself.
				if (Defaults && Defaults->IsA(Property.GetOwnerClass()) && Property.Identical_InContainer(&Object, Defaults))
				{
					continue;
				}
				SearchMember(Property, &Object, nullptr);
			}
		}

	private:
		/** A property on the way to a value, and the object or struct that holds it. Struct is null for an object. */
		struct FStep
		{
			const FProperty* Property = nullptr;
			const void* Container = nullptr;
			const UScriptStruct* Struct = nullptr;
			/** The element's number or key in an array or a map. */
			FString Element;
		};

		void SearchMember(const FProperty& Property, const void* Container, const UScriptStruct* Struct)
		{
			Path.Add({ &Property, Container, Struct, FString() });
			for (int32 Index = 0; Index < Property.ArrayDim; ++Index)
			{
				SearchValue(Property, Property, Property.ContainerPtrToValuePtr<void>(Container, Index));
			}
			Path.Pop(EAllowShrinking::No);
		}

		/** Member is the property the metadata is on: the array itself for the elements of an array. */
		void SearchValue(const FProperty& Member, const FProperty& Value, const void* Data)
		{
			if (const FNameProperty* Name = CastField<FNameProperty>(&Value))
			{
				const FName Token = Name->GetPropertyValue(Data);
				const FPrismTokenKind* Kind = Token.IsNone() ? nullptr : PrismTokens::FindKind(Member);
				if (Kind)
				{
					Check(*Kind, Token);
				}
			}
			else if (const FStructProperty* StructValue = CastField<FStructProperty>(&Value))
			{
				for (TFieldIterator<FProperty> It(StructValue->Struct); It; ++It)
				{
					SearchMember(**It, Data, StructValue->Struct);
				}
			}
			else if (const FArrayProperty* Array = CastField<FArrayProperty>(&Value))
			{
				FScriptArrayHelper Helper(Array, Data);
				for (int32 Index = 0; Index < Helper.Num(); ++Index)
				{
					Path.Last().Element = FString::FromInt(Index);
					SearchValue(Member, *Array->Inner, Helper.GetRawPtr(Index));
				}
			}
			else if (const FMapProperty* Map = CastField<FMapProperty>(&Value))
			{
				FScriptMapHelper Helper(Map, Data);
				for (FScriptMapHelper::FIterator It(Helper); It; ++It)
				{
					Path.Last().Element.Reset();
					Map->KeyProp->ExportTextItem_Direct(Path.Last().Element, Helper.GetKeyPtr(It), nullptr, nullptr, PPF_None);
					SearchValue(Member, *Map->ValueProp, Helper.GetValuePtr(It));
				}
			}
		}

		void Check(const FPrismTokenKind& Kind, FName Token)
		{
			if (Kind.bThemeReportsBuiltIn && Kind.Has(*UPrismTheme::GetBuiltInTheme(), Token))
			{
				return;
			}
			TArray<FText> Lacking;
			for (const UPrismTheme* Theme : Themes)
			{
				if (!Kind.Has(*Theme, Token))
				{
					Lacking.Add(FText::FromString(Theme->GetName()));
				}
			}
			// Asked last: working out the conditions costs more than looking the names up, and few are missing.
			if (Lacking.IsEmpty() || !IsUsed())
			{
				return;
			}
			if (IsKnownElsewhere && Lacking.Num() == Themes.Num() && IsKnownElsewhere(Kind, Token))
			{
				return;
			}
			const FText Place = Where.IsEmpty() ? DescribePath() : FText::Format(LOCTEXT("WhereAndPath", "{0}, {1}"), Where, DescribePath());
			Issues.AddUnique({ FText::Format(LOCTEXT("Unknown", "{0}: there is no {1} named {2} in {3}. Its fallback is used instead"),
				Place, Kind.Name, FText::FromName(Token), FText::Join(LOCTEXT("Comma", ", "), Lacking)), false });
		}

		/** Whether no setting on the way switches the value off, as Details greys it out: a Look under a Style, stops of a solid fill. */
		bool IsUsed() const
		{
			for (const FStep& Step : Path)
			{
				if (Step.Struct)
				{
PRAGMA_DISABLE_EXPERIMENTAL_WARNINGS
					const bool bUsed = EditConditionEvaluator::IsPropertyEditable(Step.Property, Step.Struct, Step.Container);
PRAGMA_ENABLE_EXPERIMENTAL_WARNINGS
					if (!bUsed)
					{
						return false;
					}
				}
				else if (!IsObjectConditionMet(*Step.Property, *static_cast<const UObject*>(Step.Container)))
				{
					return false;
				}
			}
			return true;
		}

		/** The engine evaluates conditions of structs only. A widget's own are "bSetting" and "Style == nullptr", some with && between. */
		static bool IsObjectConditionMet(const FProperty& Property, const UObject& Object)
		{
			const FString& Condition = Property.GetMetaData(TEXT("EditCondition"));
			if (Condition.Contains(TEXT("||")))
			{
				return true;
			}
			TArray<FString> Terms;
			Condition.ParseIntoArray(Terms, TEXT("&&"));
			for (FString& Term : Terms)
			{
				Term.TrimStartAndEndInline();
				FString Name;
				if (Term.EndsWith(TEXT("nullptr")) && Term.Split(TEXT("=="), &Name, nullptr))
				{
					const FObjectPropertyBase* Pointer = FindFProperty<FObjectPropertyBase>(Object.GetClass(), *Name.TrimEnd());
					if (Pointer && Pointer->GetObjectPropertyValue_InContainer(&Object))
					{
						return false;
					}
					continue;
				}
				const bool bNegated = Term.RemoveFromStart(TEXT("!"));
				const FBoolProperty* Bool = FindFProperty<FBoolProperty>(Object.GetClass(), *Term);
				if (Bool && Bool->GetPropertyValue_InContainer(&Object) == bNegated)
				{
					return false;
				}
			}
			return true;
		}

		/** The value's place as Details shows it: Look > Normal > Shape > Fills [0] > Color. */
		FText DescribePath() const
		{
			static const FName TokenName(TEXT("Token"));
			FString Result;
			for (const FStep& Step : Path)
			{
				if (Step.Property->GetFName() == TokenName)
				{
					continue;
				}
				Result += (Result.IsEmpty() ? TEXT("") : TEXT(" > ")) + Step.Property->GetDisplayNameText().ToString();
				if (!Step.Element.IsEmpty())
				{
					Result += FString::Printf(TEXT(" [%s]"), *Step.Element);
				}
			}
			return FText::FromString(Result);
		}

		TConstArrayView<const UPrismTheme*> Themes;
		const FText& Where;
		TArray<PrismTokenCheck::FIssue>& Issues;
		FIsKnownElsewhere IsKnownElsewhere;
		TArray<FStep> Path;
	};

	const UPrismTheme* GetOwnOverride(const UObject* Widget)
	{
		const IPrismThemedWidget* Themed = Cast<IPrismThemedWidget>(const_cast<UObject*>(Widget));
		return Themed ? Themed->GetThemeOverride() : nullptr;
	}

	/** The theme override on a widget or on one around it in the Blueprint, or null. */
	const UPrismTheme* FindOverride(const UWidget& Widget)
	{
		const UWidget* Current = &Widget;
		for (int32 Depth = 0; Current && Depth < MaxAncestorDepth; ++Depth)
		{
			if (const UPrismTheme* Override = GetOwnOverride(Current))
			{
				return Override;
			}
			Current = FPrismThemeRegistry::GetThemeParent(Current);
		}
		return nullptr;
	}
}

TArray<const UPrismTheme*> PrismTokenCheck::GetProjectThemes()
{
	TArray<const UPrismTheme*> Themes;
	Themes.Add(FPrismThemeRegistry::GetDefaultTheme());
	for (const TSoftObjectPtr<UPrismTheme>& Offered : GetDefault<UPrismUISettings>()->AvailableThemes)
	{
		if (const UPrismTheme* Theme = Offered.LoadSynchronous())
		{
			Themes.AddUnique(Theme);
		}
	}
	return Themes;
}

void PrismTokenCheck::CheckTokens(const UObject& Object, TConstArrayView<const UPrismTheme*> Themes, const FText& Where, TArray<FIssue>& OutIssues)
{
	PrismTokenCheckPrivate::FTokenSearch(Themes, Where, OutIssues).SearchObject(Object);
}

void PrismTokenCheck::CheckStyle(const UPrismStyleAsset& Style, TConstArrayView<const UPrismTheme*> Themes, TFunctionRef<TArray<const UPrismTheme*>()> FindOthers, TArray<FIssue>& OutIssues)
{
	using namespace PrismTokenCheckPrivate;
	TOptional<TArray<const UPrismTheme*>> Others;
	FTokenSearch(Themes, FText::GetEmpty(), OutIssues, [&Others, &FindOthers](const FPrismTokenKind& Kind, FName Token)
	{
		if (!Others.IsSet())
		{
			Others = FindOthers();
		}
		return Others->ContainsByPredicate([&Kind, Token](const UPrismTheme* Theme) { return Theme && Kind.Has(*Theme, Token); });
	}).SearchObject(Style);
}

void PrismTokenCheck::CheckWidgetBlueprint(const UWidgetBlueprint& Blueprint, TArray<FIssue>& OutIssues)
{
	using namespace PrismTokenCheckPrivate;
	const TArray<const UPrismTheme*> ProjectThemes = GetProjectThemes();
	const auto Check = [&ProjectThemes, &OutIssues](const UObject& Object, const UPrismTheme* Override, const FText& Where)
	{
		CheckTokens(Object, Override ? TArray<const UPrismTheme*>{ Override } : ProjectThemes, Where, OutIssues);
	};

	const UObject* Defaults = Blueprint.GeneratedClass ? Blueprint.GeneratedClass->GetDefaultObject(false) : nullptr;
	const UPrismTheme* RootOverride = GetOwnOverride(Defaults);
	if (Defaults)
	{
		Check(*Defaults, RootOverride, LOCTEXT("ClassDefaults", "Class Defaults"));
	}

	const UUIComponentWidgetBlueprintExtension* Components = UWidgetBlueprintExtension::GetExtension<UUIComponentWidgetBlueprintExtension>(&Blueprint);
	// Listed first: no object may be made while the engine walks its table of objects, and the check can make the built-in
	// theme or load one.
	TArray<UWidget*> Widgets;
	Blueprint.ForEachSourceWidget([&Widgets](UWidget* Widget) { Widgets.Add(Widget); });
	for (const UWidget* Widget : Widgets)
	{
		const UPrismTheme* Override = FindOverride(*Widget);
		Override = Override ? Override : RootOverride;
		const FText Name = FText::FromString(Widget->GetDisplayLabel().IsEmpty() ? Widget->GetName() : Widget->GetDisplayLabel());
		Check(*Widget, Override, Name);
		if (Components)
		{
			for (const UUIComponent* Component : Components->GetComponentsFor(Widget))
			{
				Check(*Component, Override, FText::Format(LOCTEXT("ComponentOf", "{0} ({1})"), Name, Component->GetClass()->GetDisplayNameText()));
			}
		}
	}
}

#undef LOCTEXT_NAMESPACE
