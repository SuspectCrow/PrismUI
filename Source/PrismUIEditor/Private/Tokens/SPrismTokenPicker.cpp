#include "Tokens/SPrismTokenPicker.h"

#include "DetailLayoutBuilder.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Layout/PrismRowParts.h"
#include "PrismEditorStyle.h"
#include "ScopedTransaction.h"
#include "Styling/AppStyle.h"
#include "Themes/PrismThemeFamily.h"
#include "Themes/PrismThemeTokens.h"
#include "Themes/SPrismCreateToken.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/PrismTokenParts.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "PrismTokenPicker"

namespace PrismTokenPickerPrivate
{
	constexpr float Width = 340.f;
	constexpr float ListHeight = 380.f;
	constexpr float LineHeight = 24.f;
	constexpr float SwatchSize = 16.f;
	constexpr float BarLength = 80.f;
	constexpr float BarHeight = 6.f;
	/** The same for every number, so that the bars start in one line. */
	constexpr float NumberWidth = 40.f;
	/** The same for every note, so that they start in one line too. */
	constexpr float NoteWidth = 170.f;
	/** Numbers from here on mean "as large as it goes" (Radius.Full): they fill the bar and do not scale the others. */
	constexpr float LargestMeasure = 1000.f;
	const FMargin LinePadding(8.f, 0.f);

	void AddGroup(TArray<FPrismPickerItemPtr>& Items, const FText& Heading, const TArray<FName>& Tokens, const FPrismTokenKind& Kind, const UPrismTheme& Theme)
	{
		if (Tokens.IsEmpty())
		{
			return;
		}
		Items.Add_GetRef(MakeShared<FPrismPickerItem>())->Heading = Heading;
		const int32 First = Items.Num();
		float Largest = 0.f;
		for (const FName Token : Tokens)
		{
			FPrismPickerItem& Item = *Items.Add_GetRef(MakeShared<FPrismPickerItem>());
			Item.Token = Token;
			Item.Preview = PrismTokens::Describe(Kind, Theme, Token);
			const float Number = Item.Preview.Number.Get(0.f);
			Largest = Number < LargestMeasure ? FMath::Max(Largest, Number) : Largest;
		}
		for (int32 Index = First; Index < Items.Num(); ++Index)
		{
			Items[Index]->BarScale = Largest;
		}
	}
}

TArray<FPrismPickerItemPtr> PrismTokenPicker::MakeItems(const FPrismTokenKind& Kind, const UPrismTheme& Theme, const FString& Search)
{
	return MakeItems(Kind, Theme, Search, Kind.GetTokens());
}

TArray<FPrismPickerItemPtr> PrismTokenPicker::MakeItems(const FPrismTokenKind& Kind, const UPrismTheme& Theme, const FString& Search, const TArray<FName>& Tokens)
{
	using namespace PrismTokenPickerPrivate;
	TArray<FString> Words;
	Search.ParseIntoArrayWS(Words);

	// Groups come from every token, so that a search does not move one to another group.
	TArray<FName> Alone;
	TArray<PrismTokens::FGroup> Groups = PrismTokens::GroupByName(Tokens.FilterByPredicate([](FName Token) { return !Token.IsNone(); }), Alone);
	const auto DoesNotMatch = [&Words](FName Token) { return !PrismTokens::MatchesWords(Token, Words); };

	TArray<FPrismPickerItemPtr> Items;
	Alone.RemoveAll(DoesNotMatch);
	AddGroup(Items, LOCTEXT("General", "General"), Alone, Kind, Theme);
	for (PrismTokens::FGroup& Group : Groups)
	{
		Group.Tokens.RemoveAll(DoesNotMatch);
		AddGroup(Items, FText::FromString(Group.Name), Group.Tokens, Kind, Theme);
	}
	return Items;
}

FPrismPickerItemPtr PrismTokenPicker::FindNext(const TArray<FPrismPickerItemPtr>& Items, const FPrismPickerItemPtr& From, int32 Direction)
{
	int32 Index = From.IsValid() ? Items.IndexOfByKey(From) : (Direction > 0 ? INDEX_NONE : Items.Num());
	do
	{
		Index += Direction;
	}
	while (Items.IsValidIndex(Index) && Items[Index]->IsHeading());
	return Items.IsValidIndex(Index) ? Items[Index] : nullptr;
}

void SPrismTokenPicker::Construct(const FArguments& InArgs)
{
	using namespace PrismTokenPickerPrivate;
	Field = InArgs._Field;
	OnDone = InArgs._OnDone;
	bInWindow = InArgs._bInWindow;
	check(Field.IsValid());
	Current = Field->GetToken().Get(NAME_None);
	LastCursor = FSlateApplication::Get().GetCursorPos();

	const TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(8.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			[
				SAssignNew(SearchBox, SSearchBox)
				.HintText(LOCTEXT("Search", "Search tokens"))
				.OnTextChanged_Lambda([this](const FText& Text) { Refresh(Text.ToString()); })
				.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type Type)
				{
					if (Type == ETextCommit::OnEnter)
					{
						const TArray<FPrismPickerItemPtr> Chosen = List->GetSelectedItems();
						Choose(Chosen.IsEmpty() ? nullptr : Chosen[0]);
					}
				})
				.OnKeyDownHandler(this, &SPrismTokenPicker::OnSearchKeyDown)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(4.f, 0.f, 0.f, 0.f)
			[
				MakeCreateButton()
			]
		]
		+ SVerticalBox::Slot()
		.SizeParam(bInWindow ? FSizeParam(FStretch(1.f)) : FSizeParam(FAuto()))
		[
			SAssignNew(Pages, SWidgetSwitcher)
			+ SWidgetSwitcher::Slot()
			[
				SNew(SBox)
				.MaxDesiredHeight(bInWindow ? FOptionalSize() : FOptionalSize(ListHeight))
				[
					SAssignNew(List, SListView<FPrismPickerItemPtr>)
					.ListItemsSource(&Items)
					.SelectionMode(ESelectionMode::Single)
					.OnGenerateRow(this, &SPrismTokenPicker::MakeRow)
					.OnIsSelectableOrNavigable_Lambda([](FPrismPickerItemPtr Item) { return Item.IsValid() && !Item->IsHeading(); })
					.OnMouseButtonClick(this, &SPrismTokenPicker::Choose)
				]
			]
			+ SWidgetSwitcher::Slot()
			.VAlign(VAlign_Top)
			[
				SAssignNew(Form, SBox)
			]
		];
	// In a window the token comes and goes; there the hex on the first page detaches it too.
	if (Field->HasToken() && !bInWindow)
	{
		Box->AddSlot().AutoHeight()[SNew(SSeparator).Thickness(1.f)];
		Box->AddSlot().AutoHeight()[MakeDetachLine()];
	}
	ChildSlot[SNew(SBox).WidthOverride(bInWindow ? FOptionalSize() : FOptionalSize(Width))[Box]];
	Refresh(FString());
}

TSharedRef<SWidget> SPrismTokenPicker::GetSearchBox() const
{
	return SearchBox.ToSharedRef();
}

TSharedRef<SWidget> SPrismTokenPicker::MakeCreateButton()
{
	// A style name stands for the style of one widget: the Token Editor makes those.
	const FPrismTokenTable* Table = PrismThemeTokens::FindTable(Field->GetKind());
	if (!Table)
	{
		return SNullWidget::NullWidget;
	}
	const bool bHasTheme = PrismThemeFamily::FindTarget(Field->GetTheme()) != nullptr;
	const TSharedRef<SWidget> Button = PrismRowParts::MakeIconButton(FAppStyle::GetBrush("Icons.PlusCircle"),
		bHasTheme ? FText::Format(LOCTEXT("CreateTip", "Add a {0} token to the theme and use it here. It starts with the value the field has now."), Field->GetKind().Name)
			: LOCTEXT("CreateNoThemeTip", "The project has no theme asset to add a token to. Choose one in Project Settings > Prism UI > Default Theme."),
		[this]() { ShowCreate(Pages->GetActiveWidgetIndex() == 0); },
		[this]() { return Pages->GetActiveWidgetIndex() == 1; });
	Button->SetEnabled(bHasTheme);
	return Button;
}

void SPrismTokenPicker::ShowCreate(bool bShow)
{
	const FPrismTokenTable* Table = PrismThemeTokens::FindTable(Field->GetKind());
	UPrismTheme* Target = PrismThemeFamily::FindTarget(Field->GetTheme());
	if (!bShow || !Table || !Target)
	{
		Pages->SetActiveWidgetIndex(0);
		FSlateApplication::Get().SetKeyboardFocus(SearchBox);
		return;
	}
	Field->EndTry();
	const TSharedRef<SPrismCreateToken> Page = SNew(SPrismCreateToken)
		.Table(UE_PTRDIFF_TO_INT32(Table - PrismThemeTokens::GetTables().GetData()))
		.bFixedTable(true)
		.Name(SearchBox->GetText().ToString())
		.Targets(PrismThemeFamily::GetTargets(Field->GetTheme()))
		.Target(Target)
		.OnCreate(this, &SPrismTokenPicker::Create)
		.OnCancel(this, &SPrismTokenPicker::ShowCreate, false);
	Form->SetContent(Page);
	Pages->SetActiveWidgetIndex(1);
	FSlateApplication::Get().SetKeyboardFocus(Page->GetNameBox());
}

void SPrismTokenPicker::Create(const FPrismNewToken& New)
{
	Field->EndTry();
	const FPrismTokenPreview Shown = Field->GetShownValue();
	const FPrismTokenTable& Table = PrismThemeTokens::GetTables()[New.Table];
	const void* Value = Shown.Color.IsSet() ? static_cast<const void*>(&Shown.Color.GetValue())
		: Shown.Number.IsSet() ? static_cast<const void*>(&Shown.Number.GetValue())
		: PrismThemeTokens::FindValue(Table, Field->GetTheme(), Field->GetToken().Get(NAME_None));
	{
		const FScopedTransaction Transaction(FText::Format(LOCTEXT("CreateToken", "Create Token {0}"), FText::FromName(New.Name)));
		PrismThemeTokens::Create(New, Value);
		Field->SetToken(New.Name);
	}
	Current = New.Name;
	Pages->SetActiveWidgetIndex(0);
	Refresh(FString());
	OnDone.ExecuteIfBound();
}

void SPrismTokenPicker::Refresh(const FString& Search)
{
	// What a search picks out is not tried: typing should not change the design.
	Field->EndTry();
	Items = PrismTokenPicker::MakeItems(Field->GetKind(), Field->GetTheme(), Search);
	List->RequestListRefresh();

	// The current token while it is listed; else, in a search, the first one: Enter takes it.
	const FPrismPickerItemPtr* Chosen = Items.FindByPredicate([this](const FPrismPickerItemPtr& Item) { return !Item->IsHeading() && Item->Token == Current; });
	if (!Chosen && !Search.IsEmpty())
	{
		Chosen = Items.FindByPredicate([](const FPrismPickerItemPtr& Item) { return !Item->IsHeading(); });
	}
	Show(Chosen);
}

void SPrismTokenPicker::Show(const FPrismPickerItemPtr* Item)
{
	List->ClearSelection();
	if (Item)
	{
		List->SetSelection(*Item);
		List->RequestScrollIntoView(*Item);
	}
}

void SPrismTokenPicker::OnMouseLeave(const FPointerEvent& Event)
{
	SCompoundWidget::OnMouseLeave(Event);
	if (bInWindow)
	{
		Field->EndTry();
		Current = Field->GetToken().Get(NAME_None);
		List->ClearSelection();
		if (const FPrismPickerItemPtr* Chosen = Items.FindByPredicate([this](const FPrismPickerItemPtr& Item) { return !Item->IsHeading() && Item->Token == Current; }))
		{
			// Not scrolled to: the list stays where the person left it.
			List->SetSelection(*Chosen);
		}
	}
}

void SPrismTokenPicker::Choose(FPrismPickerItemPtr Item)
{
	if (Item.IsValid() && !Item->IsHeading())
	{
		Field->SetToken(Item->Token);
		OnDone.ExecuteIfBound();
	}
}

void SPrismTokenPicker::MoveChoice(int32 Direction)
{
	const TArray<FPrismPickerItemPtr> Chosen = List->GetSelectedItems();
	if (const FPrismPickerItemPtr Next = PrismTokenPicker::FindNext(Items, Chosen.IsEmpty() ? nullptr : Chosen[0], Direction))
	{
		Try(Next);
		List->RequestScrollIntoView(Next);
	}
}

void SPrismTokenPicker::Try(const FPrismPickerItemPtr& Item)
{
	List->SetSelection(Item);
	Field->Try(Item->Token);
}

void SPrismTokenPicker::OnRowMouseMove(const FPrismPickerItemPtr& Item, const FVector2D& Cursor)
{
	if (Cursor.Equals(LastCursor))
	{
		return;
	}
	LastCursor = Cursor;
	if (!Item->IsHeading() && (Field->GetToken() != Item->Token || !List->IsItemSelected(Item)))
	{
		Try(Item);
	}
}

FReply SPrismTokenPicker::OnSearchKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Down || Event.GetKey() == EKeys::Up)
	{
		MoveChoice(Event.GetKey() == EKeys::Down ? 1 : -1);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

TSharedRef<ITableRow> SPrismTokenPicker::MakeRow(FPrismPickerItemPtr Item, const TSharedRef<STableViewBase>& Table)
{
	using namespace PrismTokenPickerPrivate;
	const TSharedRef<SBox> Content = SNew(SBox)
		.HeightOverride(LineHeight)
		.Padding(LinePadding)
		.VAlign(VAlign_Center)
		[
			PrismTokenPicker::MakeLine(*Item)
		];
	Content->SetOnMouseMove(FPointerEventHandler::CreateLambda([this, Item](const FGeometry&, const FPointerEvent& Event)
	{
		OnRowMouseMove(Item, Event.GetScreenSpacePosition());
		return FReply::Unhandled();
	}));
	return SNew(STableRow<FPrismPickerItemPtr>, Table)
		.Style(&PrismEditorStyle::GetPickerRowStyle())
		.ShowSelection(!Item->IsHeading())
		[
			Content
		];
}

TSharedRef<SWidget> PrismTokenPicker::MakeLine(const FPrismPickerItem& Item)
{
	using namespace PrismTokenPickerPrivate;
	if (Item.IsHeading())
	{
		return SNew(STextBlock)
			.Text(Item.Heading)
			.Font(IDetailLayoutBuilder::GetDetailFontBold())
			.ColorAndOpacity(FSlateColor::UseSubduedForeground());
	}
	const FPrismTokenPreview& Preview = Item.Preview;
	const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
	if (Preview.Color.IsSet())
	{
		Line->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.f, 0.f, 8.f, 0.f)
		[
			PrismTokenParts::MakeSwatch(*Preview.Color, SwatchSize)
		];
	}
	Line->AddSlot()
	.FillWidth(1.f)
	.VAlign(VAlign_Center)
	[
		SNew(STextBlock)
		.Text(FText::FromName(Item.Token))
		.Font(IDetailLayoutBuilder::GetDetailFont())
		.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
	];
	if (Preview.Number.IsSet() && Item.BarScale > 0.f)
	{
		const float Share = FMath::Clamp(*Preview.Number / Item.BarScale, 0.f, 1.f);
		Line->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(8.f, 0.f)
		[
			SNew(SBox)
			.WidthOverride(BarLength)
			.HAlign(HAlign_Left)
			[
				SNew(SBox)
				.WidthOverride(BarLength * Share)
				.HeightOverride(BarHeight)
				[
					SNew(SImage)
					.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::Solid))
					.ColorAndOpacity(PrismEditorStyle::Purple)
				]
			]
		];
	}
	const FText Value = !Preview.bFound ? (Item.Note.IsEmpty() ? PrismTokenParts::GetMissingText() : FText::GetEmpty())
		: Preview.AliasOf.IsNone() ? Preview.Text
		: FText::Format(LOCTEXT("AliasValue", "\u2192 {0}  {1}"), FText::FromName(Preview.AliasOf), Preview.Text);
	Line->AddSlot()
	.AutoWidth()
	.VAlign(VAlign_Center)
	.Padding(8.f, 0.f, 0.f, 0.f)
	[
		SNew(STextBlock)
		.Text(Value)
		.MinDesiredWidth(Preview.Number.IsSet() ? NumberWidth : 0.f)
		.Justification(ETextJustify::Right)
		.Font(IDetailLayoutBuilder::GetDetailFont())
		.ColorAndOpacity(Preview.bFound ? FSlateColor::UseSubduedForeground() : FSlateColor(PrismEditorStyle::AmberText))
	];
	if (!Item.Note.IsEmpty())
	{
		Line->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(8.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox)
			.WidthOverride(NoteWidth)
			[
				SNew(STextBlock)
				.Text(Item.Note)
				.ToolTipText(Item.Note)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
			]
		];
	}
	if (!Preview.Sound.IsNull())
	{
		Line->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(4.f, 0.f, 0.f, 0.f)
		[
			PrismTokenParts::MakePlayButton([Sound = Preview.Sound]() { return Sound; })
		];
	}
	return Line;
}

TSharedRef<SWidget> SPrismTokenPicker::MakeDetachLine()
{
	const FPrismTokenPreview& Preview = Field->GetPreview();
	const FText Label = !Field->HasValue() ? LOCTEXT("NoToken", "No token")
		: Preview.Number.IsSet() ? FText::Format(LOCTEXT("DetachNumber", "Detach from token, keep {0}"), Preview.Text)
		: LOCTEXT("DetachValue", "Detach from token, keep the value");
	return SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.ContentPadding(FMargin(8.f, 6.f))
		.ToolTipText(Field->HasValue()
			? LOCTEXT("DetachTip", "Writes what the token gives now into this setting and clears the token: a theme change no longer changes it.")
			: LOCTEXT("NoTokenTip", "Clears the token."))
		.OnClicked_Lambda([this]()
		{
			Field->Detach();
			OnDone.ExecuteIfBound();
			return FReply::Handled();
		})
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SImage)
				.Image(FAppStyle::GetBrush("Icons.Unlink"))
				.ColorAndOpacity(FSlateColor::UseForeground())
			]
			+ SHorizontalBox::Slot()
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Label).Font(IDetailLayoutBuilder::GetDetailFont())
			]
		];
}

#undef LOCTEXT_NAMESPACE
