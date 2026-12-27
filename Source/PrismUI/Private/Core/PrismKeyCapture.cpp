#include "Core/PrismKeyCapture.h"

namespace PrismKeyCapturePrivate
{
	enum class EModifier : uint8 { None, Ctrl, Shift, Alt };

	EModifier GetModifier(const FKey& Key)
	{
		if (Key == EKeys::LeftControl || Key == EKeys::RightControl)
		{
			return EModifier::Ctrl;
		}
		if (Key == EKeys::LeftShift || Key == EKeys::RightShift)
		{
			return EModifier::Shift;
		}
		if (Key == EKeys::LeftAlt || Key == EKeys::RightAlt)
		{
			return EModifier::Alt;
		}
		return EModifier::None;
	}
}

bool FPrismKeyCaptureRules::IsOfAcceptedDevice(const FKey& Key) const
{
	if (!Key.IsValid() || Key.IsAxis1D() || Key.IsAxis2D() || Key.IsAxis3D() || Key.IsTouch() || Key.IsGesture())
	{
		return false;
	}
	switch (AcceptedKeys)
	{
		case EPrismAcceptedKeys::KeyboardAndMouse:
			return !Key.IsGamepadKey();
		case EPrismAcceptedKeys::Gamepad:
			return Key.IsGamepadKey();
		default:
			return true;
	}
}

bool FPrismKeyCaptureRules::CanChoose(const FKey& Key) const
{
	return IsOfAcceptedDevice(Key) && !BlockedKeys.Contains(Key) && !CancelKeys.Contains(Key);
}

void FPrismKeyCapture::Begin(const FPrismKeyCaptureRules& InRules)
{
	Rules = InRules;
	HeldModifiers.Reset();
	Chord = FInputChord();
}

bool FPrismKeyCapture::IsModifierKey(const FKey& Key)
{
	return PrismKeyCapturePrivate::GetModifier(Key) != PrismKeyCapturePrivate::EModifier::None;
}

EPrismKeyCaptureResult FPrismKeyCapture::KeyDown(const FKey& Key, bool bIsRepeat)
{
	if (bIsRepeat)
	{
		return EPrismKeyCaptureResult::Ignored;
	}
	if (Rules.CancelKeys.Contains(Key))
	{
		return EPrismKeyCaptureResult::Cancelled;
	}
	// A modifier waits for the key it goes with; the device rule still applies, so a gamepad-only capture skips it.
	if (Rules.bAllowCombos && IsModifierKey(Key) && Rules.IsOfAcceptedDevice(Key))
	{
		HeldModifiers.AddUnique(Key);
		return EPrismKeyCaptureResult::ModifiersChanged;
	}
	if (!Rules.CanChoose(Key))
	{
		return EPrismKeyCaptureResult::Ignored;
	}
	Chord = FInputChord(Key);
	// A gamepad button has no Ctrl: a keyboard modifier held with it would make a combo nobody can press on the pad.
	if (Rules.bAllowCombos && !Key.IsGamepadKey())
	{
		AddHeldModifiers(Chord, FKey());
	}
	return EPrismKeyCaptureResult::Selected;
}

EPrismKeyCaptureResult FPrismKeyCapture::KeyUp(const FKey& Key)
{
	// Only a modifier that went down in this capture: the release of the key that started it means nothing.
	if (HeldModifiers.Remove(Key) == 0)
	{
		return EPrismKeyCaptureResult::Ignored;
	}
	// Pressed and released with no key in between: the modifier itself is the choice, with any still held.
	if (Rules.CanChoose(Key))
	{
		Chord = FInputChord(Key);
		AddHeldModifiers(Chord, Key);
		return EPrismKeyCaptureResult::Selected;
	}
	return EPrismKeyCaptureResult::ModifiersChanged;
}

FInputChord FPrismKeyCapture::GetHeldModifiers() const
{
	FInputChord Modifiers;
	AddHeldModifiers(Modifiers, FKey());
	return Modifiers;
}

void FPrismKeyCapture::AddHeldModifiers(FInputChord& InOutChord, const FKey& Except) const
{
	using namespace PrismKeyCapturePrivate;
	const EModifier Skip = GetModifier(Except);
	for (const FKey& Held : HeldModifiers)
	{
		const EModifier Modifier = GetModifier(Held);
		if (Modifier == Skip)
		{
			continue;
		}
		InOutChord.bCtrl |= Modifier == EModifier::Ctrl;
		InOutChord.bShift |= Modifier == EModifier::Shift;
		InOutChord.bAlt |= Modifier == EModifier::Alt;
	}
}
