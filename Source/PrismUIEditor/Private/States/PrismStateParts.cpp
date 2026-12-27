#include "States/PrismStateParts.h"

#include "Layout/PrismStructEdit.h"

#define LOCTEXT_NAMESPACE "PrismStateParts"

namespace PrismStatePartsPrivate
{
	struct FPart
	{
		bool FPrismLookOverride::* Switch;
		/** Nobody set it yet. */
		bool (*IsUnset)(const FPrismLookOverride&);
		void (*TakeNormal)(FPrismLookOverride&, const FPrismLook&);
	};

	const FPart& Get(EPrismLookPart Part)
	{
		using FState = FPrismLookOverride;
		// In the order of EPrismLookPart.
		static const FPart Parts[] =
		{
			{ &FState::bOverrideFills, [](const FState& S) { return S.Fills.IsEmpty(); }, [](FState& S, const FPrismLook& N) { S.Fills = N.Shape.Fills; } },
			{ &FState::bOverrideCornerRadius, [](const FState& S) { return S.CornerRadius.Token.IsNone() && S.CornerRadius.CornerTokens.IsEmpty() && S.CornerRadius.Radii == FVector4(0.0, 0.0, 0.0, 0.0); },
				[](FState& S, const FPrismLook& N) { S.CornerRadius = N.Shape.CornerRadius; } },
			{ &FState::bOverrideStrokes, [](const FState& S) { return S.Strokes.IsEmpty(); }, [](FState& S, const FPrismLook& N) { S.Strokes = N.Shape.Strokes; } },
			{ &FState::bOverrideShadows, [](const FState& S) { return S.Shadows.IsEmpty() && S.ShadowPreset.IsNone(); },
				[](FState& S, const FPrismLook& N) { S.Shadows = N.Shape.Shadows; S.ShadowPreset = N.Shape.ShadowPreset; } },
			{ &FState::bOverrideContentColor, [](const FState& S) { return S.ContentColor.Token.IsNone() && S.ContentColor.Value == FLinearColor::White && S.ContentColor.Opacity == 1.f; },
				[](FState& S, const FPrismLook& N) { S.ContentColor = N.ContentColor; } },
			{ &FState::bOverrideOpacity, [](const FState& S) { return S.Opacity == 1.f; }, [](FState& S, const FPrismLook& N) { S.Opacity = N.Shape.Opacity; } },
			{ &FState::bOverrideScale, [](const FState& S) { return S.Scale == 1.f; }, [](FState& S, const FPrismLook& N) { S.Scale = N.Scale; } },
			{ &FState::bOverrideTranslation, [](const FState& S) { return S.Translation.IsZero(); }, [](FState& S, const FPrismLook& N) { S.Translation = N.Translation; } },
			{ &FState::bOverrideRotation, [](const FState& S) { return S.Rotation == 0.f; }, [](FState& S, const FPrismLook& N) { S.Rotation = N.Rotation; } },
		};
		static_assert(UE_ARRAY_COUNT(Parts) == static_cast<int32>(EPrismLookPart::Rotation) + 1);
		return Parts[static_cast<int32>(Part)];
	}
	constexpr int32 NumParts = static_cast<int32>(EPrismLookPart::Rotation) + 1;
}

bool PrismStateParts::IsOn(const IPropertyHandle& State, EPrismLookPart Part)
{
	const auto Switch = PrismStatePartsPrivate::Get(Part).Switch;
	return PrismStructEdit::Any<FPrismLookOverride>(State, [Switch](const FPrismLookOverride& Value) { return Value.*Switch; });
}

void PrismStateParts::TurnOn(const TSharedRef<IPropertyHandle>& State, EPrismLookPart Part)
{
	const PrismStatePartsPrivate::FPart& What = PrismStatePartsPrivate::Get(Part);
	const TSharedPtr<IPropertyHandle> Look = State->GetParentHandle();
	const TSharedPtr<IPropertyHandle> NormalHandle = Look.IsValid() ? Look->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismInteractiveLook, Normal)) : nullptr;
	const TArray<const FPrismLook*> Normal = NormalHandle.IsValid() ? PrismStructEdit::Read<FPrismLook>(*NormalHandle) : TArray<const FPrismLook*>();
	PrismStructEdit::Edit<FPrismLookOverride>(State, LOCTEXT("TurnOn", "Change in This State"), [&What, &Normal](FPrismLookOverride& Value, int32 Index)
	{
		if (!(Value.*What.Switch) && What.IsUnset(Value) && Normal.IsValidIndex(Index))
		{
			What.TakeNormal(Value, *Normal[Index]);
		}
		Value.*What.Switch = true;
	});
}

void PrismStateParts::TurnOff(const TSharedRef<IPropertyHandle>& State, EPrismLookPart Part)
{
	const auto Switch = PrismStatePartsPrivate::Get(Part).Switch;
	PrismStructEdit::Edit<FPrismLookOverride>(State, LOCTEXT("TurnOff", "Do Not Change in This State"), [Switch](FPrismLookOverride& Value, int32) { Value.*Switch = false; });
}

bool PrismStateParts::ChangesAnything(const FPrismLookOverride& State)
{
	for (int32 Part = 0; Part < PrismStatePartsPrivate::NumParts; ++Part)
	{
		if (State.*PrismStatePartsPrivate::Get(static_cast<EPrismLookPart>(Part)).Switch)
		{
			return true;
		}
	}
	const FPrismColorAdjust None;
	return !State.AddedStrokes.IsEmpty() || !FPrismColorAdjust::StaticStruct()->CompareScriptStruct(&State.ColorAdjust, &None, PPF_None);
}

#undef LOCTEXT_NAMESPACE
