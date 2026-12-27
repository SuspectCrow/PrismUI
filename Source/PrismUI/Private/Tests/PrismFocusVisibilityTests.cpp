#include "Core/PrismFocusVisibility.h"
#include "Misc/AutomationTest.h"
#include "Tests/PrismTestCommon.h"
#include "Widgets/SNullWidget.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFocusVisibilityTest, "PrismUI.Focus.Visibility", PrismTests::Flags)
bool FPrismFocusVisibilityTest::RunTest(const FString& Parameters)
{
	using namespace PrismFocusVisibility;

	TestTrue(TEXT("Navigation shows the ring with mouse and keyboard"), ShouldShow(EFocusCause::Navigation, ECommonInputType::MouseAndKeyboard));
	TestTrue(TEXT("Navigation shows the ring with a gamepad"), ShouldShow(EFocusCause::Navigation, ECommonInputType::Gamepad));
	TestFalse(TEXT("A click never shows it"), ShouldShow(EFocusCause::Mouse, ECommonInputType::MouseAndKeyboard));
	TestFalse(TEXT("A click never shows it, even with a gamepad as the last input"), ShouldShow(EFocusCause::Mouse, ECommonInputType::Gamepad));
	TestFalse(TEXT("Focus set by code (a screen opening) is hidden from a mouse user"), ShouldShow(EFocusCause::SetDirectly, ECommonInputType::MouseAndKeyboard));
	TestTrue(TEXT("Focus set by code shows for a gamepad user"), ShouldShow(EFocusCause::SetDirectly, ECommonInputType::Gamepad));
	TestFalse(TEXT("Focus set by code is hidden on touch"), ShouldShow(EFocusCause::SetDirectly, ECommonInputType::Touch));
	TestTrue(TEXT("Focus back on window activation shows for a gamepad user"), ShouldShow(EFocusCause::WindowActivate, ECommonInputType::Gamepad));
	TestFalse(TEXT("Cleared focus is never shown"), ShouldShow(EFocusCause::Cleared, ECommonInputType::Gamepad));

	TestTrue(TEXT("No player counts as mouse and keyboard"), GetInputType(nullptr) == ECommonInputType::MouseAndKeyboard);
	TestFalse(TEXT("No widget has no cause"), FindCause(nullptr).IsSet());
	TestFalse(TEXT("A widget nobody focused has no cause"), FindCause(SNullWidget::NullWidget).IsSet());
	return true;
}

#endif
