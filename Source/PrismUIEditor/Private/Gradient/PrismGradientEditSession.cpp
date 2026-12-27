#include "Gradient/PrismGradientEditSession.h"

#include "Components/Widget.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Editor.h"
#include "Gradient/PrismGradientModel.h"
#include "Gradient/PrismGradientWindow.h"
#include "Gradient/SPrismGradientPanel.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"
#include "Styles/PrismGradientPreset.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Colors/SColorPicker.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientEditSessionPrivate
{
	TArray<FPrismGradientStop> MakeDefaultStops()
	{
		return { FPrismGradientStop(0.f, FPrismColor(FLinearColor::Black)), FPrismGradientStop(1.f, FPrismColor(FLinearColor::White)) };
	}

	bool IsSame(const TArray<FPrismGradientStop>& A, const TArray<FPrismGradientStop>& B)
	{
		return FPrismGradientModel::SameStops(A, B);
	}

	template <typename ValueType>
	bool IsSame(const ValueType& A, const ValueType& B)
	{
		return A == B;
	}

	/** The property's value in each edited object. */
	template <typename ValueType>
	TArray<ValueType*> GetValues(IPropertyHandle& Handle)
	{
		TArray<void*> RawData;
		Handle.AccessRawData(RawData);
		TArray<ValueType*> Values;
		for (void* Data : RawData)
		{
			if (Data)
			{
				Values.Add(static_cast<ValueType*>(Data));
			}
		}
		return Values;
	}

	/** Unset while the edited objects differ. */
	template <typename ValueType>
	TOptional<ValueType> ReadCommon(const TSharedPtr<IPropertyHandle>& Handle)
	{
		if (!Handle.IsValid() || !Handle->IsValidHandle())
		{
			return {};
		}
		const TArray<ValueType*> Values = GetValues<ValueType>(*Handle);
		const bool bSame = !Values.IsEmpty() && !Values.ContainsByPredicate([&Values](const ValueType* Value) { return !IsSame(*Value, *Values[0]); });
		return bSame ? *Values[0] : TOptional<ValueType>();
	}

	// A fill's type counts plain colours before the gradients, in the same order.
	constexpr uint8 FirstFillGradient = static_cast<uint8>(EPrismFillType::LinearGradient);
	static_assert(static_cast<uint8>(EPrismFillType::RadialGradient) == FirstFillGradient + static_cast<uint8>(EPrismGradientType::Radial));
	static_assert(static_cast<uint8>(EPrismFillType::AngularGradient) == FirstFillGradient + static_cast<uint8>(EPrismGradientType::Angular));

	bool ArePositionsSame(const TArray<FPrismGradientStop>& A, const TArray<FPrismGradientStop>& B)
	{
		if (A.Num() != B.Num())
		{
			return false;
		}
		for (int32 Index = 0; Index < A.Num(); ++Index)
		{
			if (A[Index].Position != B[Index].Position)
			{
				return false;
			}
		}
		return true;
	}
}

FPrismGradientEditSession::FPrismGradientEditSession(const TSharedRef<IPropertyHandle>& InStops, const TSharedPtr<IPropertyHandle>& InBlendInSrgb,
	const TSharedPtr<IPropertyHandle>& InPreset, const TSharedPtr<IPropertyHandle>& InGradientToken)
	: StopsHandle(InStops)
	, BlendHandle(InBlendInSrgb)
	, PresetHandle(InPreset)
	, TokenHandle(InGradientToken)
	, Model(MakeShared<FPrismGradientModel>())
	, View(MakeShared<FPrismGradientView>())
{
	const FString Path = StopsHandle->GeneratePathToProperty();
	TArray<UObject*> Objects;
	StopsHandle->GetOuterObjects(Objects);
	Key = Path;
	for (const UObject* Object : Objects)
	{
		if (Object)
		{
			Key += FString::Printf(TEXT("|%s %s"), *Object->GetClass()->GetName(), *Object->GetName());
		}
	}

	// A fill and a text gradient name these alike; a preset asset has the stops alone.
	const TSharedPtr<IPropertyHandle> Parent = StopsHandle->GetParentHandle();
	const FStructProperty* Struct = Parent.IsValid() && Parent->IsValidHandle() ? CastField<FStructProperty>(Parent->GetProperty()) : nullptr;
	bFill = Struct && Struct->Struct == FPrismFill::StaticStruct();
	const FText Target = Objects.Num() == 1 && Objects[0] ? FText::FromString(Objects[0]->GetName()) : LOCTEXT("SeveralObjects", "Several objects");
	Title = bFill ? FText::Format(LOCTEXT("FillTitle", "Fill: {0}, {1}"), Target, FText::FromString(Parent->GeneratePathToProperty()))
		: FText::Format(LOCTEXT("WindowTitle", "Gradient: {0}, {1}"), Target, FText::FromString(Path));
	if (bFill || (Struct && Struct->Struct == FPrismGradient::StaticStruct()))
	{
		TypeHandle = Parent->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Type));
		AngleHandle = Parent->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Angle));
		CenterHandle = Parent->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Center));
		RadiusHandle = Parent->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Radius));
	}
}

FPrismGradientEditSession::~FPrismGradientEditSession()
{
	FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(ObjectChangedHandle);
	if (bDragOpen && GEditor)
	{
		GEditor->EndTransaction();
	}
	if (FPrismGradientWindow& Open = FPrismGradientWindow::Get(); Open.Session == this)
	{
		Open.Orphan();
	}
}

const TArray<FPrismGradientStop>& FPrismGradientEditSession::GetStops() const
{
	return Model->GetStops();
}

const UPrismTheme* FPrismGradientEditSession::FindTheme() const
{
	TArray<UObject*> Objects;
	StopsHandle->GetOuterObjects(Objects);
	for (const UObject* Object : Objects)
	{
		if (const UWidget* Widget = Cast<UWidget>(Object))
		{
			return FPrismThemeRegistry::ResolveTheme(Widget);
		}
	}
	return FPrismThemeRegistry::GetDefaultTheme();
}

TOptional<FPrismGradientShape> FPrismGradientEditSession::ReadShape() const
{
	using namespace PrismGradientEditSessionPrivate;
	const TOptional<uint8> Type = ReadCommon<uint8>(TypeHandle);
	const TOptional<float> Angle = ReadCommon<float>(AngleHandle);
	const TOptional<FVector2D> Center = ReadCommon<FVector2D>(CenterHandle);
	const TOptional<FVector2D> Radius = ReadCommon<FVector2D>(RadiusHandle);
	if (!Type.IsSet() || !Angle.IsSet() || !Center.IsSet() || !Radius.IsSet())
	{
		return {};
	}
	const uint8 First = bFill ? FirstFillGradient : 0;
	if (*Type < First || *Type > First + static_cast<uint8>(EPrismGradientType::Angular))
	{
		return {};
	}
	FPrismGradientShape Result;
	Result.Type = static_cast<EPrismGradientType>(*Type - First);
	Result.Angle = *Angle;
	Result.Center = *Center;
	Result.Radius = *Radius;
	return Result;
}

void FPrismGradientEditSession::Refresh()
{
	using namespace PrismGradientEditSessionPrivate;
	if (!StopsHandle->IsValidHandle())
	{
		return;
	}
	const TArray<TArray<FPrismGradientStop>*> Own = GetValues<TArray<FPrismGradientStop>>(*StopsHandle);
	bMultipleValues = Own.ContainsByPredicate([&Own](const TArray<FPrismGradientStop>* Stops) { return !IsSame(*Stops, *Own[0]); });

	bool bBlendInSrgb = true;
	if (BlendHandle.IsValid() && BlendHandle->IsValidHandle())
	{
		BlendHandle->GetValue(bBlendInSrgb);
	}

	// A preset replaces the stops: what the objects have of their own is not drawn, so it does not count.
	Preset.Reset();
	ThemeGradient = NAME_None;
	FName Token;
	if (TokenHandle.IsValid() && TokenHandle->IsValidHandle() && TokenHandle->GetValue(Token) == FPropertyAccess::MultipleValues)
	{
		bMultipleValues = true;
	}
	else if (const TSoftObjectPtr<UPrismGradientPreset>* Entry = Token.IsNone() ? nullptr : FindTheme()->FindGradient(Token))
	{
		Preset = Entry->LoadSynchronous();
		ThemeGradient = Preset.IsValid() ? Token : NAME_None;
	}
	if (!Preset.IsValid() && PresetHandle.IsValid() && PresetHandle->IsValidHandle())
	{
		UObject* Value = nullptr;
		if (PresetHandle->GetValue(Value) == FPropertyAccess::MultipleValues)
		{
			bMultipleValues = true;
		}
		else
		{
			Preset = Cast<UPrismGradientPreset>(Value);
		}
	}
	if (Preset.IsValid())
	{
		bMultipleValues = false;
		Model->SetGradient(Preset->Stops, Preset->bBlendLikeFigma, FindTheme());
	}
	else
	{
		Model->SetGradient(Own.IsEmpty() ? TArray<FPrismGradientStop>() : *Own[0], bBlendInSrgb, FindTheme());
	}
	Shape = ReadShape();

	// An undo or an edit made elsewhere added or removed stops: which one is which is not known any more.
	const int32 StopCount = GetStops().Num();
	if (StopCount != View->StopCount && !bWriting)
	{
		View->Selection.Clear();
		View->Picked = INDEX_NONE;
	}
	View->StopCount = StopCount;
	if (const TSharedPtr<SPrismGradientPanel> PinnedPanel = Panel.Pin())
	{
		PinnedPanel->OnStopsChanged();
	}
}

FPrismGradientEdit FPrismGradientEditSession::Read() const
{
	FPrismGradientEdit Now;
	Now.Stops = GetStops();
	Now.Shape = Shape.Get(FPrismGradientShape());
	Now.Selected = View->Selection.Indices;
	return Now;
}

void FPrismGradientEditSession::Settle(FPrismGradientEdit& Gradient)
{
	const TArray<int32> NewIndices = PrismGradientStopEdits::Sort(Gradient.Stops);
	const auto Follow = [&NewIndices](int32 Index) { return NewIndices.IsValidIndex(Index) ? NewIndices[Index] : INDEX_NONE; };
	for (int32& Index : Gradient.Selected)
	{
		Index = Follow(Index);
	}
	Gradient.Selected.Remove(INDEX_NONE);
	Gradient.Selected.Sort();
	View->Selection.Anchor = Follow(View->Selection.Anchor);
	View->Picked = Follow(View->Picked);
}

template <typename ValueType>
void FPrismGradientEditSession::WriteProperty(const TSharedPtr<IPropertyHandle>& Handle, const ValueType& Value, EWrite Mode)
{
	using namespace PrismGradientEditSessionPrivate;
	if (!Handle.IsValid() || !Handle->IsValidHandle())
	{
		return;
	}
	const bool bChanged = GetValues<ValueType>(*Handle).ContainsByPredicate([&Value](const ValueType* Now) { return !IsSame(*Now, Value); });
	if (!bChanged && !(Mode == EWrite::Final && OpenWrites.Contains(Handle.Get())))
	{
		return;
	}
	Handle->NotifyPreChange();
	for (ValueType* Data : GetValues<ValueType>(*Handle))
	{
		*Data = Value;
	}
	Handle->NotifyPostChange(Mode == EWrite::Final ? EPropertyChangeType::ValueSet : EPropertyChangeType::Interactive);
	if (Mode == EWrite::Drag)
	{
		OpenWrites.Add(Handle.Get());
	}
	else if (Mode == EWrite::Final)
	{
		OpenWrites.Remove(Handle.Get());
		Handle->NotifyFinishedChangingProperties();
	}
}

void FPrismGradientEditSession::Write(const FPrismGradientEdit& Gradient, EWrite Mode)
{
	const TGuardValue<bool> Writing(bWriting, true);
	View->Selection.Indices = Gradient.Selected;
	if (CanEdit())
	{
		WriteProperty(StopsHandle.ToSharedPtr(), Gradient.Stops, Mode);
	}
	if (Shape.IsSet())
	{
		const uint8 First = bFill ? PrismGradientEditSessionPrivate::FirstFillGradient : 0;
		WriteProperty(TypeHandle, static_cast<uint8>(First + static_cast<uint8>(Gradient.Shape.Type)), Mode);
		WriteProperty(AngleHandle, Gradient.Shape.Angle, Mode);
		WriteProperty(CenterHandle, Gradient.Shape.Center, Mode);
		WriteProperty(RadiusHandle, Gradient.Shape.Radius, Mode);
	}
	Refresh();
}

bool FPrismGradientEditSession::Edit(const FText& Description, TFunctionRef<void(FPrismGradientEdit&)> Change)
{
	using namespace PrismGradientEditSessionPrivate;
	if (!StopsHandle->IsValidHandle() || bDragOpen || (!CanEdit() && !Shape.IsSet()))
	{
		return false;
	}
	const FPrismGradientEdit Before = Read();
	FPrismGradientEdit After = Before;
	Change(After);
	if (!CanEdit())
	{
		After.Stops = Before.Stops;
	}
	if (!Shape.IsSet())
	{
		After.Shape = Before.Shape;
	}
	if (IsSame(After.Stops, Before.Stops) && After.Shape == Before.Shape)
	{
		return false;
	}
	if (After.Stops.Num() != Before.Stops.Num())
	{
		View->Picked = INDEX_NONE;
		View->Selection.Anchor = After.Selected.IsEmpty() ? INDEX_NONE : After.Selected.Last();
	}
	if (!ArePositionsSame(After.Stops, Before.Stops))
	{
		Settle(After);
	}
	const FScopedTransaction Transaction(Description);
	Write(After, EWrite::Final);
	return true;
}

bool FPrismGradientEditSession::EditStops(const FText& Description, TFunctionRef<void(TArray<FPrismGradientStop>&)> Change)
{
	return Edit(Description, [&Change](FPrismGradientEdit& Gradient)
	{
		const int32 CountBefore = Gradient.Stops.Num();
		Change(Gradient.Stops);
		if (Gradient.Stops.Num() != CountBefore)
		{
			Gradient.Selected.Reset();
		}
	});
}

void FPrismGradientEditSession::AddDefaultStopsIfEmpty()
{
	if (GetStops().IsEmpty())
	{
		EditStops(LOCTEXT("DefaultStops", "Add Default Gradient"), [](TArray<FPrismGradientStop>& Stops)
		{
			Stops = PrismGradientEditSessionPrivate::MakeDefaultStops();
		});
	}
}

void FPrismGradientEditSession::AddStopTo(FPrismGradientEdit& Gradient, float Position) const
{
	Gradient.Selected = { Gradient.Stops.Emplace(Position, FPrismGradientModel::MakeStopColor(Model->Evaluate(Position))) };
}

void FPrismGradientEditSession::AddStop()
{
	Edit(LOCTEXT("AddStop", "Add Gradient Stop"), [this](FPrismGradientEdit& Gradient)
	{
		if (Gradient.Stops.IsEmpty())
		{
			Gradient.Stops = PrismGradientEditSessionPrivate::MakeDefaultStops();
			return;
		}
		TArray<float> Positions;
		for (const FPrismGradientStop& Stop : Gradient.Stops)
		{
			Positions.Add(Stop.Position);
		}
		Positions.Sort();
		// The widest gap, counting the ends of the gradient.
		float GapStart = FMath::Min(0.f, Positions[0]);
		float GapLength = Positions[0] - GapStart;
		for (int32 Index = 0; Index < Positions.Num(); ++Index)
		{
			const float Next = Index + 1 < Positions.Num() ? Positions[Index + 1] : FMath::Max(1.f, Positions[Index]);
			if (Next - Positions[Index] > GapLength)
			{
				GapStart = Positions[Index];
				GapLength = Next - Positions[Index];
			}
		}
		AddStopTo(Gradient, GapStart + GapLength * 0.5f);
	});
}

void FPrismGradientEditSession::RemoveStops(const TArray<int32>& Indices)
{
	if (!Indices.IsEmpty() && Indices.Num() < GetStops().Num())
	{
		EditStops(Indices.Num() == 1 ? LOCTEXT("RemoveStop", "Remove Gradient Stop") : LOCTEXT("RemoveStops", "Remove Gradient Stops"),
			[&Indices](TArray<FPrismGradientStop>& Stops) { PrismGradientStopEdits::RemoveEach(Stops, Indices); });
	}
}

void FPrismGradientEditSession::BeginDrag(FText Description)
{
	if (bDragOpen || !GEditor || (!CanEdit() && !Shape.IsSet()))
	{
		return;
	}
	GEditor->BeginTransaction(Description);
	bDragOpen = true;
	bDragMoved = false;
}

void FPrismGradientEditSession::Drag(TFunctionRef<void(FPrismGradientEdit&)> Change)
{
	if (!bDragOpen)
	{
		return;
	}
	FPrismGradientEdit Gradient = Read();
	Change(Gradient);
	bDragMoved |= CanEdit() && !PrismGradientEditSessionPrivate::ArePositionsSame(Gradient.Stops, GetStops());
	if (Gradient.Stops.Num() != GetStops().Num())
	{
		View->Picked = INDEX_NONE;
	}
	Write(Gradient, EWrite::Drag);
}

void FPrismGradientEditSession::DragStop(int32 Index, TFunctionRef<void(FPrismGradientStop&)> Change)
{
	Drag([Index, &Change](FPrismGradientEdit& Gradient)
	{
		if (Gradient.Stops.IsValidIndex(Index))
		{
			Change(Gradient.Stops[Index]);
		}
	});
}

void FPrismGradientEditSession::SetStop(const FText& Description, int32 Index, TFunctionRef<void(FPrismGradientStop&)> Change)
{
	if (bDragOpen)
	{
		DragStop(Index, Change);
		return;
	}
	EditStops(Description, [Index, &Change](TArray<FPrismGradientStop>& Stops)
	{
		if (Stops.IsValidIndex(Index))
		{
			Change(Stops[Index]);
		}
	});
}

void FPrismGradientEditSession::SetShape(const FText& Description, TFunctionRef<void(FPrismGradientShape&)> Change)
{
	const auto Apply = [&Change](FPrismGradientEdit& Gradient) { Change(Gradient.Shape); };
	if (bDragOpen)
	{
		Drag(Apply);
	}
	else
	{
		Edit(Description, Apply);
	}
}

void FPrismGradientEditSession::EndDrag()
{
	if (!bDragOpen)
	{
		return;
	}
	bDragOpen = false;
	if (!OpenWrites.IsEmpty())
	{
		FPrismGradientEdit Gradient = Read();
		if (bDragMoved)
		{
			Settle(Gradient);
		}
		Write(Gradient, EWrite::Final);
	}
	if (GEditor)
	{
		GEditor->EndTransaction();
	}
}

void FPrismGradientEditSession::ShowStops(const TArray<FPrismGradientStop>& Stops)
{
	if (CanEdit() && !bDragOpen)
	{
		FPrismGradientEdit Gradient = Read();
		Gradient.Stops = Stops;
		Write(Gradient, EWrite::Try);
	}
}

void FPrismGradientEditSession::PickColor(int32 Index, const TSharedRef<SWidget>& Parent)
{
	if (!CanEdit() || !GetStops().IsValidIndex(Index))
	{
		return;
	}
	const FText Description = LOCTEXT("PickColour", "Change Gradient Stop Colour");
	const FPrismColor Before = GetStops()[Index].Color;

	// By way of the view: the picker stays open while the Details panel makes a new session, and while stops change places.
	FColorPickerArgs Args;
	Args.bIsModal = false;
	Args.bUseAlpha = false;
	Args.InitialColor = Model->ResolveBase(Before);
	Args.ParentWidget = Parent;
	Args.OnInteractivePickBegin = FSimpleDelegate::CreateLambda([View = View, Description]()
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->BeginDrag(Description);
		}
	});
	Args.OnInteractivePickEnd = FSimpleDelegate::CreateLambda([View = View]()
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->EndDrag();
		}
	});
	Args.OnColorCommitted = FOnLinearColorValueChanged::CreateLambda([View = View](FLinearColor Picked)
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->ApplyPickedColor(Picked);
		}
	});
	Args.OnColorPickerCancelled = FOnColorPickerCancelled::CreateLambda([View = View](FLinearColor)
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->EndDrag();
			Session->EditStops(LOCTEXT("CancelColour", "Cancel Gradient Stop Colour"), [&View](TArray<FPrismGradientStop>& Stops)
			{
				if (Stops.IsValidIndex(View->Picked))
				{
					Stops[View->Picked].Color = View->ColorBeforePicker;
				}
			});
		}
	});
	OpenColorPicker(Args);
	// Only now: opening one closes the picker of another stop, which may still have something to say about its own.
	View->Picked = Index;
	View->ColorBeforePicker = Before;
}

void FPrismGradientEditSession::ApplyPickedColor(const FLinearColor& Color)
{
	// The picker has no alpha: the stop keeps its transparency.
	const auto Apply = [this, &Color](FPrismGradientEdit& Gradient)
	{
		if (Gradient.Stops.IsValidIndex(View->Picked))
		{
			FPrismColor& Stop = Gradient.Stops[View->Picked].Color;
			Stop = FPrismGradientModel::MakeStopColor(FLinearColor(Color.R, Color.G, Color.B, Model->ResolveBase(Stop).A), Stop.Opacity);
		}
	};
	if (bDragOpen)
	{
		Drag(Apply);
	}
	else
	{
		Edit(LOCTEXT("PickColour", "Change Gradient Stop Colour"), Apply);
	}
}

#undef LOCTEXT_NAMESPACE
