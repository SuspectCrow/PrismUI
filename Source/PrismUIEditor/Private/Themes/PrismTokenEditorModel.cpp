#include "Themes/PrismTokenEditorModel.h"

#include "Core/PrismTheme.h"
#include "PrismPreviewTheme.h"
#include "ScopedTransaction.h"
#include "Themes/PrismThemeFamily.h"
#include "Tokens/PrismTokenKind.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismTokenEditorModelPrivate
{
	/** The group of the tokens that have none. No name can be this one: a token's name does not start with a dot. */
	const FString OtherGroup(TEXT("."));
}

FPrismTokenEditorModel::FPrismTokenEditorModel(UPrismTheme& InTheme)
	: Theme(&InTheme)
{
	for (UPrismTheme* Column : PrismThemeFamily::LoadColumns(InTheme))
	{
		Columns.Add(Column);
	}
	Parents = TArray<TWeakObjectPtr<UPrismTheme>>(PrismThemeFamily::GetParents(InTheme));
	SortColumns();
	FCoreUObjectDelegates::OnObjectPropertyChanged.AddRaw(this, &FPrismTokenEditorModel::OnPropertyChanged);
	Rebuild();
}

FPrismTokenEditorModel::~FPrismTokenEditorModel()
{
	FCoreUObjectDelegates::OnObjectPropertyChanged.RemoveAll(this);
	if (Preview.IsValid() && Preview == GetPreview())
	{
		SetPreview(nullptr);
	}
}

TArray<UPrismTheme*> FPrismTokenEditorModel::GetColumns() const
{
	TArray<UPrismTheme*> Themes;
	for (const TWeakObjectPtr<UPrismTheme>& Column : Columns)
	{
		// One can be deleted while the window is open.
		if (UPrismTheme* Shown = Column.Get())
		{
			Themes.Add(Shown);
		}
	}
	return Themes;
}

TArray<const UPrismTheme*> FPrismTokenEditorModel::GetConstColumns() const
{
	return TArray<const UPrismTheme*>(GetColumns());
}

bool FPrismTokenEditorModel::HasColumn(const UPrismTheme& Column) const
{
	return GetConstColumns().Contains(&Column);
}

EPrismColumnRole FPrismTokenEditorModel::GetRole(const UPrismTheme& Column) const
{
	const UPrismTheme* Current = Theme.Get();
	if (&Column == Current)
	{
		return EPrismColumnRole::Current;
	}
	if (Current && PrismThemeFamily::GetParents(*Current).Contains(&Column))
	{
		return EPrismColumnRole::Parent;
	}
	return Current && PrismThemeFamily::GetParents(Column).Contains(Current) ? EPrismColumnRole::Child : EPrismColumnRole::Other;
}

TArray<UPrismTheme*> FPrismTokenEditorModel::GetEditableColumns() const
{
	return GetColumns().FilterByPredicate([this](const UPrismTheme* Column) { return CanEdit(*Column); });
}

void FPrismTokenEditorModel::ShowColumn(UPrismTheme& Column, bool bShow)
{
	if (HasColumn(Column) == bShow || (!bShow && &Column == Theme.Get()))
	{
		return;
	}
	if (bShow)
	{
		Columns.Add(&Column);
		SortColumns();
	}
	else
	{
		Columns.Remove(&Column);
		if (CellTheme == &Column)
		{
			SelectCell(nullptr, NAME_None);
		}
	}
	if (Theme.IsValid())
	{
		PrismThemeFamily::SaveColumns(*Theme, GetConstColumns());
	}
	OnColumnsChanged.Broadcast();
	Rebuild();
}

void FPrismTokenEditorModel::SetTable(int32 Index)
{
	if (Index != Table && PrismThemeTokens::GetTables().IsValidIndex(Index))
	{
		Table = Index;
		Group.Reset();
		SelectCell(nullptr, NAME_None);
		Rebuild();
	}
}

int32 FPrismTokenEditorModel::CountTokens(int32 Index) const
{
	int32 Count = 0;
	for (const FName Token : PrismThemeTokens::GetTokens(PrismThemeTokens::GetTables()[Index], GetConstColumns()))
	{
		Count += PrismTokens::MatchesWords(Token, Words) ? 1 : 0;
	}
	return Count;
}

void FPrismTokenEditorModel::SetGroup(const FString& Name)
{
	if (Group != Name)
	{
		Group = Name;
		Rebuild();
	}
}

FText FPrismTokenEditorModel::GetGroupTitle(const FString& Name)
{
	return Name.IsEmpty() ? LOCTEXT("AllGroups", "All") : Name == PrismTokenEditorModelPrivate::OtherGroup ? LOCTEXT("OtherGroup", "Other") : FText::FromString(Name);
}

void FPrismTokenEditorModel::SetSearch(const FString& Text)
{
	Text.ParseIntoArrayWS(Words);
	Rebuild();
}

void FPrismTokenEditorModel::ToggleGroup(const FString& Name)
{
	if (Closed.Remove(Name) == 0)
	{
		Closed.Add(Name);
	}
	Rebuild();
}

void FPrismTokenEditorModel::SortByValue(TArray<FName>& Tokens) const
{
	const TArray<UPrismTheme*> Themes = GetColumns();
	const auto GetValue = [&Themes](FName Token)
	{
		float Value = 0.f;
		for (const UPrismTheme* Column : Themes)
		{
			if (Column->FindNumber(Token, Value))
			{
				break;
			}
		}
		return Value;
	};
	Tokens.StableSort([&GetValue](FName A, FName B) { return GetValue(A) < GetValue(B); });
}

void FPrismTokenEditorModel::Rebuild()
{
	using namespace PrismTokenEditorModelPrivate;
	const FPrismTokenTable& Shown = GetTable();
	Known = PrismThemeTokens::GetTokens(Shown, GetConstColumns());
	TArray<FName> Alone;
	TArray<PrismTokens::FGroup> All = PrismTokens::GroupByName(Known, Alone);
	const bool bGrouped = !All.IsEmpty();
	if (!Alone.IsEmpty())
	{
		All.Add({ OtherGroup, MoveTemp(Alone) });
	}

	Groups.Reset();
	Rows.Reset();
	const bool bGroupExists = All.ContainsByPredicate([this](const PrismTokens::FGroup& Each) { return Each.Name == Group; });
	if (!bGroupExists)
	{
		Group.Reset();
	}
	int32 Total = 0;
	for (PrismTokens::FGroup& Each : All)
	{
		Each.Tokens.RemoveAll([this](FName Token) { return !PrismTokens::MatchesWords(Token, Words); });
		Total += Each.Tokens.Num();
		if (Each.Tokens.IsEmpty())
		{
			continue;
		}
		if (bGrouped)
		{
			Groups.Add({ Each.Name, Each.Tokens.Num() });
		}
		if (!Group.IsEmpty() && Group != Each.Name)
		{
			continue;
		}
		if (bGrouped)
		{
			Rows.Add(MakeShared<FPrismTokenRow>(FPrismTokenRow{ NAME_None, Each.Name, Each.Tokens.Num() }));
		}
		// What a search or a click on the group asks for is shown, closed or not.
		if (bGrouped && Words.IsEmpty() && Group.IsEmpty() && Closed.Contains(Each.Name))
		{
			continue;
		}
		if (Shown.IsNumber())
		{
			SortByValue(Each.Tokens);
		}
		for (const FName Token : Each.Tokens)
		{
			Rows.Add(MakeShared<FPrismTokenRow>(FPrismTokenRow{ Token, Each.Name, 0 }));
		}
	}
	Groups.Insert({ FString(), Total }, 0);
	OnRowsChanged.Broadcast();
}

void FPrismTokenEditorModel::OnPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
	UPrismTheme* Changed = Cast<UPrismTheme>(Object);
	if (!Changed)
	{
		return;
	}
	if (HasColumn(*Changed))
	{
		Edited.Add(Changed);
	}
	// A parent that has no column counts too.
	HandleValuesChanged();
}

void FPrismTokenEditorModel::SortColumns()
{
	const auto GetPlace = [this](const TWeakObjectPtr<UPrismTheme>& Column)
	{
		const EPrismColumnRole Role = Column.IsValid() ? GetRole(*Column) : EPrismColumnRole::Other;
		// The parents are kept from the top down.
		return TPair<int32, int32>(static_cast<int32>(Role), Role == EPrismColumnRole::Parent ? -Parents.Find(Column) : 0);
	};
	Columns.StableSort([&GetPlace](const TWeakObjectPtr<UPrismTheme>& A, const TWeakObjectPtr<UPrismTheme>& B) { return GetPlace(A) < GetPlace(B); });
}

void FPrismTokenEditorModel::UpdateParents()
{
	UPrismTheme* Current = Theme.Get();
	if (!Current)
	{
		return;
	}
	const TArray<TWeakObjectPtr<UPrismTheme>> Now(PrismThemeFamily::GetParents(*Current));
	if (Now == Parents)
	{
		return;
	}
	Parents = Now;
	Columns = TArray<TWeakObjectPtr<UPrismTheme>>(PrismThemeFamily::GetFamily(*Current));
	SortColumns();
	SelectCell(nullptr, NAME_None);
	PrismThemeFamily::SaveColumns(*Current, GetConstColumns());
	OnColumnsChanged.Broadcast();
	Rebuild();
}

void FPrismTokenEditorModel::HandleValuesChanged()
{
	UpdateParents();
	if (PrismThemeTokens::GetTokens(GetTable(), GetConstColumns()) != Known)
	{
		Rebuild();
	}
	OnValuesChanged.Broadcast();
}

void FPrismTokenEditorModel::CreateToken(const FPrismNewToken& New)
{
	PrismThemeTokens::CreateOverParent(New);
	NewToken = New.Name;
	Words.Reset();
	Group.Reset();
	FString Prefix = New.Name.ToString();
	Prefix.Split(TEXT("."), &Prefix, nullptr);
	Closed.Remove(Prefix);
	Closed.Remove(PrismTokenEditorModelPrivate::OtherGroup);
	Table = New.Table;
	SelectCell(GetTable().IsStruct() ? New.Theme : nullptr, New.Name);
	Rebuild();
}

FName FPrismTokenEditorModel::TakeNewToken()
{
	const FName Token = NewToken;
	NewToken = NAME_None;
	return Token;
}

bool FPrismTokenEditorModel::CanDelete(FName Token) const
{
	return GetEditableColumns().ContainsByPredicate([this, Token](const UPrismTheme* Column)
	{
		return PrismThemeTokens::GetSource(GetTable(), *Column, Token) == EPrismTokenSource::Own;
	});
}

void FPrismTokenEditorModel::DeleteToken(FName Token)
{
	const FScopedTransaction Transaction(FText::Format(LOCTEXT("Delete", "Delete Token {0}"), FText::FromName(Token)));
	if (CellToken == Token)
	{
		SelectCell(nullptr, NAME_None);
	}
	for (UPrismTheme* Column : GetEditableColumns())
	{
		PrismThemeTokens::Remove(GetTable(), *Column, Token);
	}
}

void FPrismTokenEditorModel::SelectCell(UPrismTheme* InTheme, FName Token)
{
	CellTheme = InTheme;
	CellToken = InTheme ? Token : NAME_None;
	OnCellSelected.Broadcast();
}

void FPrismTokenEditorModel::SetPreview(const UPrismTheme* Shown)
{
	Preview = Shown;
	if (GetPreview() != Shown)
	{
		PrismPreviewTheme::SetForAll(Shown);
	}
}

const UPrismTheme* FPrismTokenEditorModel::GetPreview() const
{
	return PrismPreviewTheme::GetForAll();
}

void FPrismTokenEditorModel::GetSaveable(TArray<UObject*>& Objects) const
{
	if (UPrismTheme* Own = Theme.Get())
	{
		Objects.AddUnique(Own);
	}
	for (const TWeakObjectPtr<UPrismTheme>& Changed : Edited)
	{
		if (Changed.IsValid() && Changed->GetPackage()->IsDirty() && PrismThemeFamily::IsAsset(*Changed))
		{
			Objects.AddUnique(Changed.Get());
		}
	}
}

#undef LOCTEXT_NAMESPACE
