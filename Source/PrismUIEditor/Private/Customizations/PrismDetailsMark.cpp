#include "Customizations/PrismDetailsMark.h"

#include "Components/Widget.h"
#include "Customizations/SPrismCategoryHeader.h"
#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "EditorCategoryUtils.h"
#include "Engine/DataAsset.h"
#include "Extensions/UIComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "ObjectEditorUtils.h"
#include "PrismEditorStyle.h"
#include "PrismEditorClasses.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "UObject/UObjectIterator.h"

#define LOCTEXT_NAMESPACE "PrismDetailsMark"

namespace PrismDetailsMarkPrivate
{
	/** Prism's main category. Under Prism's mark that name says nothing, so the header shows the widget's. */
	const FName MainCategory(TEXT("Prism"));
	/** Changed the most, so they come first of Prism's, in this order. */
	const FName FirstCategories[] = { TEXT("Size"), TEXT("Content") };
	/** Rarely changed, so it comes last of them. */
	const FName ThemeCategory(TEXT("Theme"));
	/** Where the designer puts the widget's slot. */
	const FName SlotCategory(TEXT("Layout"));
	const FName DividerCategory(TEXT("PrismUnrealDivider"));

	/** Each ECategoryPriority takes this many sort orders (FDetailLayoutBuilderImpl::EditCategoryAllowNone, UE 5.8). */
	constexpr int32 OrdersPerPriority = 1000;
	/** After the slot (TypeSpecific), before what no one ordered (Default). */
	constexpr int32 FirstPrismOrder = ECategoryPriority::TypeSpecific * OrdersPerPriority + 500;
	constexpr int32 FirstProjectOrder = FirstPrismOrder + 300;
	constexpr int32 DividerOrder = FirstPrismOrder + 499;

	/** The classes Register added. */
	TArray<FName> MarkedClasses;

	struct FRow
	{
		/** From the class to the property. */
		FName Path;
		const UClass* Owner = nullptr;
	};

	struct FCategory
	{
		/** The whole name, such as Prism|Loading, and its first part. */
		FName Name;
		FName Top;
		/** Every row but the engine's: Prism's, and those a game's own class or Blueprint adds. */
		TArray<FRow> Rows;
		bool bPrism = false;
		/** Declared by a class Prism builds on. */
		bool bEngine = false;
	};

	FCategory& FindOrAddCategory(TArray<FCategory>& Categories, const FProperty& Property)
	{
		const FString Name = FObjectEditorUtils::GetCategory(&Property);
		FCategory* Category = Categories.FindByPredicate([&Name](const FCategory& Known) { return Known.Name == FName(*Name); });
		if (!Category)
		{
			Category = &Categories.AddDefaulted_GetRef();
			Category->Name = FName(*Name);
			int32 Bar = INDEX_NONE;
			Category->Top = Name.FindChar(TEXT('|'), Bar) ? FName(*Name.Left(Bar).TrimEnd()) : Category->Name;
		}
		return *Category;
	}

	/** Lower comes first. Categories of the same rank keep the order of their properties. */
	int32 GetRank(FName Category)
	{
		constexpr int32 Others = UE_ARRAY_COUNT(FirstCategories);
		for (int32 Index = 0; Index < Others; ++Index)
		{
			if (Category == FirstCategories[Index])
			{
				return Index;
			}
		}
		return Category == ThemeCategory ? Others + 1 : Others;
	}

	/** Adds a property the engine does not declare. */
	void AddRow(TArray<FCategory>& Categories, const FProperty& Property, const FString& Path, const UClass& Owner)
	{
		static const FName ShowOnlyInner(TEXT("ShowOnlyInnerProperties"));
		static const FName InlineToggle(TEXT("InlineEditConditionToggle"));
		if (Property.HasMetaData(InlineToggle))
		{
			// Shown as the check box of another property's row.
			return;
		}
		const FStructProperty* Struct = CastField<FStructProperty>(&Property);
		if (!Struct || !Struct->HasMetaData(ShowOnlyInner))
		{
			FCategory& Category = FindOrAddCategory(Categories, Property);
			Category.Rows.Add({ FName(*Path), &Owner });
			Category.bPrism |= PrismEditorClasses::IsPrism(&Owner);
			return;
		}
		// The struct has no row: its members stand in the panel under their own categories.
		for (TFieldIterator<FProperty> Member(Struct->Struct); Member; ++Member)
		{
			if (Member->HasAnyPropertyFlags(CPF_Edit))
			{
				AddRow(Categories, **Member, Path + TEXT(".") + Member->GetName(), Owner);
			}
		}
	}

	/** The categories of a class in the order of its properties, the nearest class first. */
	TArray<FCategory> GatherCategories(const UClass& Class, const UClass& PrismClass)
	{
		TArray<FCategory> Categories;
		for (TFieldIterator<FProperty> It(&Class); It; ++It)
		{
			if (!It->HasAnyPropertyFlags(CPF_Edit))
			{
				continue;
			}
			const UClass* Owner = It->GetOwnerClass();
			if (!PrismEditorClasses::IsPrism(Owner) && PrismClass.IsChildOf(Owner))
			{
				FindOrAddCategory(Categories, **It).bEngine = true;
			}
			else
			{
				AddRow(Categories, **It, It->GetName(), *Owner);
			}
		}
		return Categories;
	}

	/** Loading for Prism|Loading; the widget's name for Prism itself. */
	FText GetTitle(const FCategory& Category, const UClass& PrismClass)
	{
		FString Name = Category.Name.ToString();
		if (Category.Name == MainCategory)
		{
			Name = PrismClass.GetDisplayNameText().ToString();
			Name.RemoveFromStart(TEXT("Prism "));
		}
		int32 Bar = INDEX_NONE;
		if (Name.FindLastChar(TEXT('|'), Bar))
		{
			Name.RightChopInline(Bar + 1);
		}
		return FText::FromString(Name.TrimStartAndEnd());
	}

	/** Those of a class in the panel's order, without the ones it hides. */
	TArray<FCategory> GatherShown(const UClass& Class, const UClass& PrismClass)
	{
		TArray<FCategory> Categories = GatherCategories(Class, PrismClass);
		Categories.RemoveAll([&Class](const FCategory& Category) { return FEditorCategoryUtils::IsCategoryHiddenFromClass(&Class, Category.Name.ToString()); });
		Categories.StableSort([](const FCategory& A, const FCategory& B) { return GetRank(A.Name) < GetRank(B.Name); });
		return Categories;
	}

	/** With bMove its rows go to a category of their own, away from the engine's or out of the one it is nested in. */
	void MarkCategory(IDetailLayoutBuilder& Builder, const FCategory& Category, const UClass& PrismClass, bool bMove, int32 Order)
	{
		const FText Title = GetTitle(Category, PrismClass);
		// The name is what the panel's search reads: "prism" finds every one of them. The header shows the title alone.
		const FText Name = FText::Format(LOCTEXT("CategoryName", "Prism {0}"), Title);
		IDetailCategoryBuilder& Marked = Builder.EditCategory(bMove ? FName(*Name.ToString()) : Category.Name, Name);
		// The colour doubles as the sign that it is done: the panel can run a class's customization more than once.
		if (Marked.GetColor().IsSet())
		{
			return;
		}
		Marked.SetColor(PrismEditorStyle::PurpleLine);
		Marked.HeaderContent(SNew(SPrismCategoryHeader).Title(Title), /*bWholeRowContent*/ true);
		Marked.SetSortOrder(Order);
		for (const FRow& Row : bMove ? Category.Rows : TArray<FRow>())
		{
			const TSharedRef<IPropertyHandle> Handle = Builder.GetProperty(Row.Path, Row.Owner);
			if (Handle->IsValidHandle() && !Handle->IsCustomized())
			{
				Marked.AddProperty(Handle);
			}
		}
	}

	/**
	 * The panel saves whether a category is open as soon as it is seen, so on a machine that knew Prism before the mark the
	 * engine's are all saved as open. Closes them once for each class; from then on what the person opens stays open.
	 */
	void CloseOnce(const UClass& Class, const TArray<FName>& Categories)
	{
		// The engine's section and keys (FDetailCategoryImpl::ShouldBeExpanded, UE 5.8).
		const TCHAR* EngineSection = TEXT("DetailCategories");
		const TCHAR* ClosedSection = TEXT("PrismUI.DetailsClosedOnce");
		const FString ClassName = Class.GetName();
		bool bDone = false;
		if (!GConfig || (GConfig->GetBool(ClosedSection, *ClassName, bDone, GEditorPerProjectIni) && bDone))
		{
			return;
		}
		for (const FName Category : Categories)
		{
			GConfig->SetBool(EngineSection, *(ClassName + TEXT(".") + Category.ToString().Replace(TEXT("|"), TEXT("."))), false, GEditorPerProjectIni);
		}
		GConfig->SetBool(ClosedSection, *ClassName, true, GEditorPerProjectIni);
	}

	void AddDivider(IDetailLayoutBuilder& Builder)
	{
		IDetailCategoryBuilder& Divider = Builder.EditCategory(DividerCategory, LOCTEXT("Unreal", "Unreal"));
		if (Divider.IsEmpty())
		{
			return;
		}
		// The engine's way to show a header alone: a category without a row is not shown, and an empty one draws no rows.
		Divider.SetIsEmpty(true);
		Divider.AddCustomRow(FText::GetEmpty());
		Divider.RestoreExpansionState(false);
		Divider.HeaderContent(SNew(SPrismCategoryDivider).Title(LOCTEXT("Unreal", "Unreal")), /*bWholeRowContent*/ true);
		Divider.SetSortOrder(DividerOrder);
	}
}

TArray<FPrismDetailsCategory> PrismDetailsMark::GetCategories(const UClass& Class)
{
	using namespace PrismDetailsMarkPrivate;
	TArray<FPrismDetailsCategory> Result;
	if (const UClass* PrismClass = PrismEditorClasses::FindPrismClass(&Class))
	{
		for (const FCategory& Category : GatherShown(Class, *PrismClass))
		{
			if (Category.bPrism)
			{
				Result.Add({ Category.Name, GetTitle(Category, *PrismClass) });
			}
		}
	}
	return Result;
}

void PrismDetailsMark::Apply(IDetailLayoutBuilder& Builder)
{
	using namespace PrismDetailsMarkPrivate;
	const UClass* Class = Builder.GetBaseClass();
	const UClass* PrismClass = PrismEditorClasses::FindPrismClass(Class);
	if (!PrismClass)
	{
		return;
	}

	const TArray<FCategory> Categories = GatherShown(*Class, *PrismClass);
	const auto HasTop = [&Categories](FName Top, TFunctionRef<bool(const FCategory&)> Test)
	{
		return Categories.ContainsByPredicate([Top, &Test](const FCategory& Category) { return Category.Top == Top && Test(Category); });
	};
	TArray<FName> Engine;
	TArray<FName> Project;
	int32 Order = FirstPrismOrder;
	for (const FCategory& Category : Categories)
	{
		const bool bPrism = HasTop(Category.Top, [](const FCategory& Other) { return Other.bPrism; });
		const bool bEngine = HasTop(Category.Top, [](const FCategory& Other) { return Other.bEngine; });
		const bool bNested = HasTop(Category.Top, [](const FCategory& Other) { return Other.Name != Other.Top; });
		if (bPrism && !Category.Rows.IsEmpty())
		{
			MarkCategory(Builder, Category, *PrismClass, bEngine || bNested, Order++);
		}
		if (bPrism && bNested && !bEngine)
		{
			// All its rows moved out; what is left are the empty headers of the nested ones.
			Builder.HideCategory(Category.Top);
		}
		if (bEngine)
		{
			Engine.AddUnique(Category.Top);
		}
		else if (!bPrism)
		{
			Project.AddUnique(Category.Top);
		}
	}
	if (Engine.IsEmpty())
	{
		return;
	}
	Engine.Remove(SlotCategory);
	CloseOnce(*Class, Engine);
	AddDivider(Builder);
	Builder.SortCategories([Engine, Project](const TMap<FName, IDetailCategoryBuilder*>& All)
	{
		for (const FName Name : Engine)
		{
			if (IDetailCategoryBuilder* const* Category = All.Find(Name))
			{
				// Only until the person opens it: the panel remembers that.
				(*Category)->InitiallyCollapsed(true);
			}
		}
		// The game's own categories, from a class or Blueprint made from Prism's, stay above the divider.
		for (int32 Index = 0; Index < Project.Num(); ++Index)
		{
			if (IDetailCategoryBuilder* const* Category = All.Find(Project[Index]))
			{
				(*Category)->SetSortOrder(FMath::Min(FirstProjectOrder + Index, DividerOrder - 1));
			}
		}
	});
}

void PrismDetailsMark::Register(FPropertyEditorModule& PropertyEditor)
{
	using namespace PrismDetailsMarkPrivate;
	for (const UClass* Class : TObjectRange<UClass>())
	{
		// The first Prism class of each line is enough: the panel asks the customizations of every parent class too.
		const bool bFirst = PrismEditorClasses::IsPrism(Class) && !PrismEditorClasses::IsPrism(Class->GetSuperClass());
		const bool bShown = Class->IsChildOf<UWidget>() || Class->IsChildOf<UDataAsset>() || Class->IsChildOf<UUIComponent>();
		if (bFirst && bShown && !PropertyEditor.GetClassNameToDetailLayoutNameMap().Contains(Class->GetFName()))
		{
			PropertyEditor.RegisterCustomClassLayout(Class->GetFName(), FOnGetDetailCustomizationInstance::CreateLambda([]() { return MakeShared<FPrismMarkDetails>(); }));
			MarkedClasses.Add(Class->GetFName());
		}
	}
}

void PrismDetailsMark::Unregister(FPropertyEditorModule& PropertyEditor)
{
	using namespace PrismDetailsMarkPrivate;
	for (const FName Class : MarkedClasses)
	{
		PropertyEditor.UnregisterCustomClassLayout(Class);
	}
	MarkedClasses.Reset();
}

#undef LOCTEXT_NAMESPACE
