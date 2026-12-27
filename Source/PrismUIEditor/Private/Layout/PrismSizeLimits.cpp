#include "Layout/PrismSizeLimits.h"

#include "Components/Widget.h"
#include "Editor.h"
#include "Layout/PrismStructEdit.h"

#define LOCTEXT_NAMESPACE "PrismSizeLimits"

namespace PrismSizeLimitsPrivate
{
	/** For a widget that is not on screen and never had a number. */
	constexpr float DefaultLength = 100.f;

	struct FMembers
	{
		bool FPrismSizeConstraints::* Toggle;
		float FPrismSizeConstraints::* Number;
	};

	const FMembers& Get(EPrismSizeLimit Limit)
	{
		using FSize = FPrismSizeConstraints;
		// In the order of EPrismSizeLimit.
		static const FMembers Members[] =
		{
			{ &FSize::bOverrideWidth, &FSize::Width },
			{ &FSize::bOverrideHeight, &FSize::Height },
			{ &FSize::bOverrideMinWidth, &FSize::MinWidth },
			{ &FSize::bOverrideMinHeight, &FSize::MinHeight },
			{ &FSize::bOverrideMaxWidth, &FSize::MaxWidth },
			{ &FSize::bOverrideMaxHeight, &FSize::MaxHeight },
			{ &FSize::bOverrideAspectRatio, &FSize::AspectRatio },
		};
		static_assert(UE_ARRAY_COUNT(Members) == static_cast<int32>(EPrismSizeLimit::Ratio) + 1);
		return Members[static_cast<int32>(Limit)];
	}

	/** The size on screen in the widget's own units, or zero when it is not drawn. */
	FVector2D GetShownSize(const UObject* Object)
	{
		const UWidget* Widget = Cast<UWidget>(Object);
		return Widget ? FVector2D(Widget->GetCachedGeometry().GetLocalSize()) : FVector2D::ZeroVector;
	}

	bool IsWidth(EPrismSizeLimit Limit)
	{
		return Limit == EPrismSizeLimit::Width || Limit == EPrismSizeLimit::MinWidth || Limit == EPrismSizeLimit::MaxWidth;
	}

	void TurnOn(FPrismSizeConstraints& Size, EPrismSizeLimit Limit, float Number)
	{
		Size.*Get(Limit).Toggle = true;
		Size.*Get(Limit).Number = Number;
		if (Size.bOverrideAspectRatio)
		{
			Size.bOverrideHeight &= Limit != EPrismSizeLimit::Width;
			Size.bOverrideWidth &= Limit != EPrismSizeLimit::Height;
		}
	}
}

TSharedPtr<FPrismSizeLimits> FPrismSizeLimits::Make(const TSharedRef<IPropertyHandle>& Struct)
{
	const FStructProperty* Property = CastField<FStructProperty>(Struct->GetProperty());
	return Property && Property->Struct == FPrismSizeConstraints::StaticStruct() ? MakeShared<FPrismSizeLimits>(Struct) : TSharedPtr<FPrismSizeLimits>();
}

FPrismSizeLimits::FPrismSizeLimits(TSharedRef<IPropertyHandle> InStruct)
	: Struct(MoveTemp(InStruct))
{
}

FPrismSizeLimits::~FPrismSizeLimits()
{
	EndDrag();
}

TOptional<bool> FPrismSizeLimits::IsOn(EPrismSizeLimit Limit) const
{
	TOptional<bool> Result;
	for (const FPrismSizeConstraints* Size : Read())
	{
		const bool bOn = Size->*PrismSizeLimitsPrivate::Get(Limit).Toggle;
		if (Result.IsSet() && *Result != bOn)
		{
			return {};
		}
		Result = bOn;
	}
	return Result;
}

bool FPrismSizeLimits::IsOnAnywhere(EPrismSizeLimit Limit) const
{
	return Read().ContainsByPredicate([Limit](const FPrismSizeConstraints* Size) { return Size->*PrismSizeLimitsPrivate::Get(Limit).Toggle; });
}

TOptional<float> FPrismSizeLimits::GetNumber(EPrismSizeLimit Limit) const
{
	TOptional<float> Result;
	for (const FPrismSizeConstraints* Size : Read())
	{
		const float Number = Size->*PrismSizeLimitsPrivate::Get(Limit).Number;
		if (!(Size->*PrismSizeLimitsPrivate::Get(Limit).Toggle) || (Result.IsSet() && *Result != Number))
		{
			return {};
		}
		Result = Number;
	}
	return Result;
}

void FPrismSizeLimits::Set(EPrismSizeLimit Limit, float Number)
{
	Edit(LOCTEXT("Set", "Edit Size"), [Limit, Number](FPrismSizeConstraints& Size, const UObject*)
	{
		PrismSizeLimitsPrivate::TurnOn(Size, Limit, Number);
	});
}

void FPrismSizeLimits::SetToShown(EPrismSizeLimit Limit)
{
	using namespace PrismSizeLimitsPrivate;
	Edit(LOCTEXT("SetToShown", "Fix Size"), [Limit](FPrismSizeConstraints& Size, const UObject* Object)
	{
		const FVector2D Shown = GetShownSize(Object);
		const float Length = FMath::RoundToFloat(static_cast<float>(IsWidth(Limit) ? Shown.X : Shown.Y));
		const float Last = Size.*Get(Limit).Number;
		TurnOn(Size, Limit, Length > 0.f ? Length : Last > 0.f ? Last : DefaultLength);
	});
}

void FPrismSizeLimits::Clear(TConstArrayView<EPrismSizeLimit> Limits)
{
	Edit(LOCTEXT("Clear", "Clear Size"), [Limits](FPrismSizeConstraints& Size, const UObject*)
	{
		for (const EPrismSizeLimit Limit : Limits)
		{
			Size.*PrismSizeLimitsPrivate::Get(Limit).Toggle = false;
		}
	});
}

void FPrismSizeLimits::ToggleRatio()
{
	if (IsOnAnywhere(EPrismSizeLimit::Ratio))
	{
		Clear({ EPrismSizeLimit::Ratio });
		return;
	}
	Edit(LOCTEXT("Lock", "Lock Aspect Ratio"), [](FPrismSizeConstraints& Size, const UObject* Object)
	{
		const bool bBoth = Size.bOverrideWidth && Size.bOverrideHeight;
		const FVector2D Now = bBoth ? FVector2D(Size.Width, Size.Height) : PrismSizeLimitsPrivate::GetShownSize(Object);
		if (Now.X > 0.0 && Now.Y > 0.0)
		{
			Size.AspectRatio = static_cast<float>(Now.X / Now.Y);
		}
		Size.bOverrideAspectRatio = true;
		// Two fixed sides leave a ratio nothing to do: the height follows the width from now on.
		Size.bOverrideHeight &= !bBoth;
	});
}

bool FPrismSizeLimits::CanEdit() const
{
	return Struct->IsEditable();
}

void FPrismSizeLimits::BeginDrag()
{
	if (!bDragging && GEditor)
	{
		bDragging = true;
		GEditor->BeginTransaction(LOCTEXT("Set", "Edit Size"));
	}
}

void FPrismSizeLimits::EndDrag()
{
	if (!bDragging)
	{
		return;
	}
	bDragging = false;
	// The finished change: the designer copies it from the preview to the Blueprint only now.
	TArray<FString> Values;
	if (Struct->GetPerObjectValues(Values) == FPropertyAccess::Success)
	{
		Struct->SetPerObjectValues(Values);
	}
	if (GEditor)
	{
		GEditor->EndTransaction();
	}
}

TArray<const FPrismSizeConstraints*> FPrismSizeLimits::Read() const
{
	return PrismStructEdit::Read<FPrismSizeConstraints>(*Struct);
}

void FPrismSizeLimits::Edit(const FText& Title, TFunctionRef<void(FPrismSizeConstraints&, const UObject*)> Change)
{
	TArray<UObject*> Objects;
	Struct->GetOuterObjects(Objects);
	PrismStructEdit::Edit<FPrismSizeConstraints>(Struct, Title, [&Change, &Objects](FPrismSizeConstraints& Size, int32 Index)
	{
		Change(Size, Objects.IsValidIndex(Index) ? Objects[Index] : nullptr);
	}, bDragging ? EPropertyValueSetFlags::InteractiveChange : EPropertyValueSetFlags::DefaultFlags);
}

#undef LOCTEXT_NAMESPACE
