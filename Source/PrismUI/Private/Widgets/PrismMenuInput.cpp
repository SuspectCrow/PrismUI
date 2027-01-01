#include "Widgets/PrismMenuInput.h"

#include "Components/Widget.h"
#include "Core/PrismUISettings.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "InputAction.h"
#include "Layout/WidgetPath.h"
#include "Types/ISlateMetaData.h"
#include "Widgets/PrismMenuComponent.h"

namespace PrismMenuInputPrivate
{
	/** The keyboard's Menu key. The engine has no FKey for it, so it arrives with its Windows key code only. */
	constexpr uint32 MenuKeyCode = 0x5D;

	class FMenuMark : public ISlateMetaData
	{
	public:
		SLATE_METADATA_TYPE(FMenuMark, ISlateMetaData)

		explicit FMenuMark(UPrismMenuComponent& InComponent)
			: Component(&InComponent)
		{
		}

		TWeakObjectPtr<UPrismMenuComponent> Component;
	};

	UPrismMenuComponent* FindComponent(const SWidget& Widget)
	{
		const TSharedPtr<FMenuMark> Mark = Widget.GetMetaData<FMenuMark>();
		return Mark ? Mark->Component.Get() : nullptr;
	}

	class FListener : public IInputProcessor
	{
	public:
		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
		virtual const TCHAR* GetDebugName() const override { return TEXT("PrismMenuInput"); }

		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
		{
			if (InKeyEvent.IsRepeat())
			{
				return false;
			}
			for (TSharedPtr<SWidget> Widget = SlateApp.GetUserFocusedWidget(InKeyEvent.GetUserIndex()); Widget; Widget = Widget->GetParentWidget())
			{
				if (UPrismMenuComponent* Component = FindComponent(*Widget))
				{
					if (!OpensMenu(InKeyEvent, *Component))
					{
						return false;
					}
					Component->OpenMenu();
					return true;
				}
			}
			return false;
		}

		virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
		{
			if (MouseEvent.GetEffectingButton() != EKeys::RightMouseButton)
			{
				return false;
			}
			Pressed = nullptr;
			const FWidgetPath Path = FindPath(SlateApp, MouseEvent);
			int32 MarkIndex = INDEX_NONE;
			Pressed = FindInPath(Path, MarkIndex);
			if (!Pressed.IsValid())
			{
				return false;
			}
			// The click is the menu's now, so what Slate does with any other click is done here: the focus goes to what was
			// clicked, and comes back to it when the menu closes. Not past the menu's widget, to the screen around it.
			for (int32 Index = Path.Widgets.Num() - 1; Index >= MarkIndex; --Index)
			{
				const TSharedRef<SWidget>& Widget = Path.Widgets[Index].Widget;
				if (Widget->SupportsKeyboardFocus())
				{
					SlateApp.SetUserFocus(MouseEvent.GetUserIndex(), Path.GetPathDownTo(Widget), EFocusCause::Mouse);
					break;
				}
			}
			return true;
		}

		virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
		{
			// The second of two quick clicks arrives as this alone.
			return HandleMouseButtonDownEvent(SlateApp, MouseEvent);
		}

		virtual bool HandleMouseButtonUpEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
		{
			if (MouseEvent.GetEffectingButton() != EKeys::RightMouseButton || !Pressed.IsValid())
			{
				return false;
			}
			UPrismMenuComponent* Component = Pressed.Get();
			Pressed = nullptr;
			int32 MarkIndex = INDEX_NONE;
			if (FindInPath(FindPath(SlateApp, MouseEvent), MarkIndex) == Component)
			{
				Component->OpenMenuAtPointer();
			}
			return true;
		}

	private:
		static FWidgetPath FindPath(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
		{
			return SlateApp.LocateWindowUnderMouse(MouseEvent.GetScreenSpacePosition(), SlateApp.GetInteractiveTopLevelWindows(), /*bIgnoreEnabledStatus*/ false, MouseEvent.GetUserIndex());
		}

		static UPrismMenuComponent* FindInPath(const FWidgetPath& Path, int32& OutIndex)
		{
			for (OutIndex = Path.Widgets.Num() - 1; OutIndex >= 0; --OutIndex)
			{
				if (UPrismMenuComponent* Component = FindComponent(*Path.Widgets[OutIndex].Widget))
				{
					return Component;
				}
			}
			return nullptr;
		}

		static bool OpensMenu(const FKeyEvent& KeyEvent, const UPrismMenuComponent& Component)
		{
			if (KeyEvent.GetKeyCode() == MenuKeyCode || (KeyEvent.GetKey() == EKeys::F10 && KeyEvent.IsShiftDown()))
			{
				return true;
			}
			const UInputAction* Action = GetDefault<UPrismUISettings>()->MenuAction.LoadSynchronous();
			if (!Action)
			{
				return KeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Top;
			}
			const UWidget* Host = Component.GetOwner().Get();
			const ULocalPlayer* Player = Host ? Host->GetOwningLocalPlayer() : nullptr;
			const UEnhancedInputLocalPlayerSubsystem* EnhancedInput = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
			return EnhancedInput && EnhancedInput->QueryKeysMappedToAction(Action).Contains(KeyEvent.GetKey());
		}

		TWeakObjectPtr<UPrismMenuComponent> Pressed;
	};

	/** Game thread only. */
	TSharedPtr<FListener> Listener;
	int32 ListenerCount = 0;
}

void PrismMenuInput::Mark(SWidget& Widget, UPrismMenuComponent& Component)
{
	Widget.AddMetadata(MakeShared<PrismMenuInputPrivate::FMenuMark>(Component));
}

void PrismMenuInput::AddListener()
{
	using namespace PrismMenuInputPrivate;
	if (ListenerCount++ == 0 && FSlateApplication::IsInitialized())
	{
		Listener = MakeShared<FListener>();
		FSlateApplication::Get().RegisterInputPreProcessor(Listener);
	}
}

void PrismMenuInput::RemoveListener()
{
	using namespace PrismMenuInputPrivate;
	if (--ListenerCount == 0 && Listener)
	{
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().UnregisterInputPreProcessor(Listener);
		}
		Listener.Reset();
	}
}
