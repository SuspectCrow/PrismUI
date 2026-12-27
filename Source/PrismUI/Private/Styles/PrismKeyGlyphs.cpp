#include "Styles/PrismKeyGlyphs.h"

#include "Algo/AnyOf.h"
#include "Core/PrismTheme.h"
#include "Core/PrismUISettings.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismKeyGlyphs::UPrismKeyGlyphs()
{
	// Library defaults, as the text rule allows for a plugin: a game replaces them with an asset of its own.
	const auto Add = [](TMap<FKey, FPrismKeyGlyph>& List, const FKey& Key, const FText& Label) { List.Add(Key, FPrismKeyGlyph(Label)); };

	Add(KeyboardAndMouse, EKeys::Escape, LOCTEXT("KeyEsc", "Esc"));
	Add(KeyboardAndMouse, EKeys::Enter, LOCTEXT("KeyEnter", "Enter"));
	Add(KeyboardAndMouse, EKeys::SpaceBar, LOCTEXT("KeySpace", "Space"));
	Add(KeyboardAndMouse, EKeys::BackSpace, LOCTEXT("KeyBackspace", "Backspace"));
	Add(KeyboardAndMouse, EKeys::Tab, LOCTEXT("KeyTab", "Tab"));
	Add(KeyboardAndMouse, EKeys::Delete, LOCTEXT("KeyDelete", "Del"));
	Add(KeyboardAndMouse, EKeys::LeftShift, LOCTEXT("KeyShift", "Shift"));
	Add(KeyboardAndMouse, EKeys::RightShift, LOCTEXT("KeyShift", "Shift"));
	Add(KeyboardAndMouse, EKeys::LeftControl, LOCTEXT("KeyCtrl", "Ctrl"));
	Add(KeyboardAndMouse, EKeys::RightControl, LOCTEXT("KeyCtrl", "Ctrl"));
	Add(KeyboardAndMouse, EKeys::LeftAlt, LOCTEXT("KeyAlt", "Alt"));
	Add(KeyboardAndMouse, EKeys::RightAlt, LOCTEXT("KeyAlt", "Alt"));
	Add(KeyboardAndMouse, EKeys::PageUp, LOCTEXT("KeyPageUp", "PgUp"));
	Add(KeyboardAndMouse, EKeys::PageDown, LOCTEXT("KeyPageDown", "PgDn"));
	Add(KeyboardAndMouse, EKeys::LeftMouseButton, LOCTEXT("KeyLeftMouse", "LMB"));
	Add(KeyboardAndMouse, EKeys::RightMouseButton, LOCTEXT("KeyRightMouse", "RMB"));
	Add(KeyboardAndMouse, EKeys::MiddleMouseButton, LOCTEXT("KeyMiddleMouse", "MMB"));
	Add(KeyboardAndMouse, EKeys::ThumbMouseButton, LOCTEXT("KeyThumbMouse", "M4"));
	Add(KeyboardAndMouse, EKeys::ThumbMouseButton2, LOCTEXT("KeyThumbMouse2", "M5"));
	Add(KeyboardAndMouse, EKeys::MouseScrollUp, LOCTEXT("KeyWheelUp", "Wheel Up"));
	Add(KeyboardAndMouse, EKeys::MouseScrollDown, LOCTEXT("KeyWheelDown", "Wheel Down"));

	Add(Gamepad, EKeys::Gamepad_FaceButton_Bottom, LOCTEXT("PadA", "A"));
	Add(Gamepad, EKeys::Gamepad_FaceButton_Right, LOCTEXT("PadB", "B"));
	Add(Gamepad, EKeys::Gamepad_FaceButton_Left, LOCTEXT("PadX", "X"));
	Add(Gamepad, EKeys::Gamepad_FaceButton_Top, LOCTEXT("PadY", "Y"));
	Add(Gamepad, EKeys::Gamepad_LeftShoulder, LOCTEXT("PadLB", "LB"));
	Add(Gamepad, EKeys::Gamepad_RightShoulder, LOCTEXT("PadRB", "RB"));
	Add(Gamepad, EKeys::Gamepad_LeftTrigger, LOCTEXT("PadLT", "LT"));
	Add(Gamepad, EKeys::Gamepad_RightTrigger, LOCTEXT("PadRT", "RT"));
	Add(Gamepad, EKeys::Gamepad_LeftThumbstick, LOCTEXT("PadLS", "LS"));
	Add(Gamepad, EKeys::Gamepad_RightThumbstick, LOCTEXT("PadRS", "RS"));
	Add(Gamepad, EKeys::Gamepad_Special_Left, LOCTEXT("PadView", "View"));
	Add(Gamepad, EKeys::Gamepad_Special_Right, LOCTEXT("PadMenu", "Menu"));
	Add(Gamepad, EKeys::Gamepad_DPad_Up, LOCTEXT("PadDPadUp", "D-pad Up"));
	Add(Gamepad, EKeys::Gamepad_DPad_Down, LOCTEXT("PadDPadDown", "D-pad Down"));
	Add(Gamepad, EKeys::Gamepad_DPad_Left, LOCTEXT("PadDPadLeft", "D-pad Left"));
	Add(Gamepad, EKeys::Gamepad_DPad_Right, LOCTEXT("PadDPadRight", "D-pad Right"));

	// PlayStation names the face buttons by shape. The names are those CommonUI's PlayStation controller data use
	// most often; a game whose controller data use others adds them here.
	FPrismGamepadGlyphs& PlayStation = GamepadFamilies.AddDefaulted_GetRef();
	PlayStation.GamepadNames = { TEXT("PS4"), TEXT("PS5"), TEXT("DualShock4"), TEXT("DualSense") };
	Add(PlayStation.Keys, EKeys::Gamepad_FaceButton_Bottom, LOCTEXT("PadCross", "\u2715"));
	Add(PlayStation.Keys, EKeys::Gamepad_FaceButton_Right, LOCTEXT("PadCircle", "\u25CB"));
	Add(PlayStation.Keys, EKeys::Gamepad_FaceButton_Left, LOCTEXT("PadSquare", "\u25A1"));
	Add(PlayStation.Keys, EKeys::Gamepad_FaceButton_Top, LOCTEXT("PadTriangle", "\u25B3"));
	Add(PlayStation.Keys, EKeys::Gamepad_LeftShoulder, LOCTEXT("PadL1", "L1"));
	Add(PlayStation.Keys, EKeys::Gamepad_RightShoulder, LOCTEXT("PadR1", "R1"));
	Add(PlayStation.Keys, EKeys::Gamepad_LeftTrigger, LOCTEXT("PadL2", "L2"));
	Add(PlayStation.Keys, EKeys::Gamepad_RightTrigger, LOCTEXT("PadR2", "R2"));
	Add(PlayStation.Keys, EKeys::Gamepad_LeftThumbstick, LOCTEXT("PadL3", "L3"));
	Add(PlayStation.Keys, EKeys::Gamepad_RightThumbstick, LOCTEXT("PadR3", "R3"));
	Add(PlayStation.Keys, EKeys::Gamepad_Special_Left, LOCTEXT("PadCreate", "Create"));
	Add(PlayStation.Keys, EKeys::Gamepad_Special_Right, LOCTEXT("PadOptions", "Options"));
}

const UPrismKeyGlyphs& UPrismKeyGlyphs::Get(const UPrismTheme* Theme)
{
	const TSoftObjectPtr<UPrismKeyGlyphs> Sources[] = { Theme ? Theme->FindKeyGlyphs() : TSoftObjectPtr<UPrismKeyGlyphs>(), GetDefault<UPrismUISettings>()->KeyGlyphs };
	for (const TSoftObjectPtr<UPrismKeyGlyphs>& Source : Sources)
	{
		if (const UPrismKeyGlyphs* Loaded = Source.LoadSynchronous())
		{
			return *Loaded;
		}
	}
	return *GetDefault<UPrismKeyGlyphs>();
}

const FPrismKeyGlyph* UPrismKeyGlyphs::FindGlyph(const FKey& Key, FName GamepadName) const
{
	if (Key.IsGamepadKey())
	{
		if (const FPrismGamepadGlyphs* Family = GamepadFamilies.FindByPredicate([GamepadName](const FPrismGamepadGlyphs& Entry) { return Entry.GamepadNames.Contains(GamepadName); }))
		{
			if (const FPrismKeyGlyph* Glyph = Family->Keys.Find(Key))
			{
				return Glyph;
			}
		}
		return Gamepad.Find(Key);
	}
	return KeyboardAndMouse.Find(Key);
}

FText UPrismKeyGlyphs::GetKeyText(FKey Key, FName GamepadName) const
{
	if (!Key.IsValid())
	{
		return FText::GetEmpty();
	}
	const FPrismKeyGlyph* Glyph = FindGlyph(Key, GamepadName);
	return Glyph && !Glyph->Label.IsEmpty() ? Glyph->Label : Key.GetDisplayName(/*bLongDisplayName*/ false);
}

TSoftObjectPtr<UObject> UPrismKeyGlyphs::GetKeyIcon(FKey Key, FName GamepadName) const
{
	const FPrismKeyGlyph* Glyph = Key.IsValid() ? FindGlyph(Key, GamepadName) : nullptr;
	return Glyph ? Glyph->Icon : TSoftObjectPtr<UObject>();
}

bool UPrismKeyGlyphs::HasIcons() const
{
	const auto HasIcon = [](const TMap<FKey, FPrismKeyGlyph>& Keys)
	{
		return Algo::AnyOf(Keys, [](const TPair<FKey, FPrismKeyGlyph>& Pair) { return !Pair.Value.Icon.IsNull(); });
	};
	return HasIcon(KeyboardAndMouse) || HasIcon(Gamepad)
		|| Algo::AnyOf(GamepadFamilies, [&HasIcon](const FPrismGamepadGlyphs& Family) { return HasIcon(Family.Keys); });
}

#undef LOCTEXT_NAMESPACE
