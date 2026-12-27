#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Framework/Commands/InputChord.h"
#include "InputCoreTypes.h"

/** What a Prism Key Capture says about one key event. */
enum class EPrismKeyCaptureResult : uint8
{
	/** Nothing changed: a repeat, a key the rules refuse, or a key that was down before the capture began. */
	Ignored,
	/** A modifier went down or up and the capture still waits for a key: the "Ctrl + ..." preview changed. */
	ModifiersChanged,
	/** A key was chosen: GetChord holds it. */
	Selected,
	/** A cancel key was pressed. */
	Cancelled
};

/** What a Prism Key Capture accepts. */
struct PRISMUI_API FPrismKeyCaptureRules
{
	EPrismAcceptedKeys AcceptedKeys = EPrismAcceptedKeys::Any;

	/**
	 * Ctrl, Shift and Alt held while a keyboard or mouse key goes down combine with it ("Ctrl + H"). A modifier pressed
	 * and released on its own is chosen by itself. Off: a modifier is chosen the moment it goes down, like any key.
	 */
	bool bAllowCombos = true;

	/** Keys that can never be chosen. As modifiers of a combo they still count. */
	TArray<FKey> BlockedKeys;

	/** Keys that end the capture without a choice. They are never chosen. */
	TArray<FKey> CancelKeys;

	/** Whether the key is of a device the rules accept: no axis, touch or gesture, whatever the block list says. */
	bool IsOfAcceptedDevice(const FKey& Key) const;

	/** Whether the key can be chosen. */
	bool CanChoose(const FKey& Key) const;
};

/**
 * The rules of choosing a key by pressing it, without any widget: feed it key events, read what they mean. Prism Key
 * Selector drives one from a Slate input pre-processor.
 *
 * A key is chosen when it goes down, so the key that started the capture (still held, or released after) is never
 * taken for the choice. Repeats are ignored. Mouse buttons and the mouse wheel (EKeys::MouseScrollUp/Down) come in as
 * key downs.
 */
class PRISMUI_API FPrismKeyCapture
{
public:
	/** Starts a capture: no modifiers held, no key chosen. */
	void Begin(const FPrismKeyCaptureRules& InRules);

	EPrismKeyCaptureResult KeyDown(const FKey& Key, bool bIsRepeat);

	EPrismKeyCaptureResult KeyUp(const FKey& Key);

	/** Whether the key went down during this capture and is still held, so its release belongs to the capture. */
	bool IsHeld(const FKey& Key) const { return HeldModifiers.Contains(Key); }

	/** Whether Ctrl, Shift or Alt is held for a combo. */
	bool HasHeldModifiers() const { return HeldModifiers.Num() > 0; }

	/** The modifiers held now, as a chord with no key: for the "Ctrl + Shift + ..." preview. */
	FInputChord GetHeldModifiers() const;

	/** The key chosen by the last Selected result. */
	const FInputChord& GetChord() const { return Chord; }

	const FPrismKeyCaptureRules& GetRules() const { return Rules; }

	/** Whether the key is Ctrl, Shift or Alt, left or right. */
	static bool IsModifierKey(const FKey& Key);

private:
	/** The held modifiers on a chord, except those of the same kind as Except (a modifier is not its own modifier). */
	void AddHeldModifiers(FInputChord& InOutChord, const FKey& Except) const;

	FPrismKeyCaptureRules Rules;
	TArray<FKey> HeldModifiers;
	FInputChord Chord;
};
