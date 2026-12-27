// Gradients a theme names, and the Gradient Token of a fill and of a text gradient.

#include "Core/PrismTheme.h"
#include "Core/PrismTypes.h"
#include "Rendering/PrismShapeDesc.h"
#include "Styles/PrismGradientPreset.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismGradientTokenTestsPrivate
{
	UPrismGradientPreset* MakePreset(const FPrismColor& From, const FPrismColor& To)
	{
		UPrismGradientPreset* Preset = NewObject<UPrismGradientPreset>(GetTransientPackage());
		Preset->Stops = { FPrismGradientStop(0.f, From), FPrismGradientStop(1.f, To) };
		Preset->bBlendLikeFigma = false;
		return Preset;
	}

	/** The colour a fill or a text gradient starts with; checks that it kept its own direction. */
	template <typename GradientType>
	FLinearColor StartOf(FAutomationTestBase& Test, const GradientType& Gradient, const UPrismTheme* Theme)
	{
		FPrismPaint Paint;
		if (!Test.TestTrue(TEXT("The gradient resolves"), Gradient.Resolve(Theme, Paint) && Paint.Stops.Num() == 2))
		{
			return FLinearColor::Transparent;
		}
		Test.TestEqual(TEXT("The angle stays the gradient's own"), Paint.AngleDegrees, Gradient.Angle);
		return Paint.Stops[0].Color;
	}

	template <typename GradientType>
	void Check(FAutomationTestBase& Test, GradientType Gradient)
	{
		const FName Token(TEXT("Gradient.Test"));
		TStrongObjectPtr<UPrismGradientPreset> Red(MakePreset(FLinearColor::Red, FLinearColor::White));
		TStrongObjectPtr<UPrismGradientPreset> Primary(MakePreset(FPrismColor(FName(TEXT("Primary"))), FLinearColor::White));
		TStrongObjectPtr<UPrismGradientPreset> Picked(MakePreset(FLinearColor::Green, FLinearColor::White));
		TStrongObjectPtr<UPrismTheme> Parent(NewObject<UPrismTheme>(GetTransientPackage()));
		TStrongObjectPtr<UPrismTheme> Child(NewObject<UPrismTheme>(GetTransientPackage()));
		Child->Parent = Parent.Get();
		Child->Colors.Add(TEXT("Primary"), FLinearColor::Yellow);
		Parent->Gradients.Add(Token, Red.Get());

		Gradient.Angle = 33.f;
		Gradient.Stops = { FPrismGradientStop(0.f, FPrismColor(FLinearColor::Blue)), FPrismGradientStop(1.f, FPrismColor(FLinearColor::White)) };
		Gradient.GradientToken = Token;
		Test.TestEqual(TEXT("The theme's gradient is drawn, not the stops"), StartOf(Test, Gradient, Parent.Get()), FLinearColor::Red);
		Test.TestEqual(TEXT("A child theme takes it from its parent"), StartOf(Test, Gradient, Child.Get()), FLinearColor::Red);

		FPrismPaint Paint;
		Gradient.Resolve(Parent.Get(), Paint);
		Test.TestFalse(TEXT("The blend is the preset's"), Paint.bInterpolateInSRGB);

		Child->Gradients.Add(Token, Primary.Get());
		Test.TestEqual(TEXT("A child theme can give the name other colours, with its own tokens"), StartOf(Test, Gradient, Child.Get()), FLinearColor::Yellow);

		Gradient.Preset = Picked.Get();
		Test.TestEqual(TEXT("The token comes before a preset picked on the gradient"), StartOf(Test, Gradient, Parent.Get()), FLinearColor::Red);
		Gradient.GradientToken = TEXT("Gradient.Missing");
		Test.TestEqual(TEXT("A token the theme does not have: the picked preset"), StartOf(Test, Gradient, Parent.Get()), FLinearColor::Green);
		Gradient.Preset = nullptr;
		Test.TestEqual(TEXT("...and without one the stops"), StartOf(Test, Gradient, Parent.Get()), FLinearColor::Blue);
		Parent->Gradients.Add(TEXT("Gradient.Missing"), nullptr);
		Test.TestEqual(TEXT("An entry without an asset counts as missing"), StartOf(Test, Gradient, Parent.Get()), FLinearColor::Blue);
		Test.TestEqual(TEXT("No theme at all: the stops"), StartOf(Test, Gradient, nullptr), FLinearColor::Blue);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientTokenTest, "PrismUI.Theme.GradientTokens", PrismTests::Flags)
bool FPrismGradientTokenTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientTokenTestsPrivate;
	FPrismFill Fill;
	Fill.Type = EPrismFillType::LinearGradient;
	Check(*this, Fill);
	Check(*this, FPrismGradient());

	// The theme loads them with its fonts and icons, and offers their names.
	TStrongObjectPtr<UPrismTheme> Theme(NewObject<UPrismTheme>(GetTransientPackage()));
	const FSoftObjectPath Path(TEXT("/Game/PrismUITests/UI_NoSuchGradient.UI_NoSuchGradient"));
	Theme->Gradients.Add(TEXT("Gradient.Hero"), TSoftObjectPtr<UPrismGradientPreset>(Path));
	TArray<FSoftObjectPath> Paths;
	Theme->GatherSoftAssets(Paths, true);
	TestTrue(TEXT("A gradient not in memory is among the assets to load"), Paths.Contains(Path));
	TArray<FName> Tokens;
	Theme->GetGradientTokens(Tokens);
	TestTrue(TEXT("The theme lists its gradient names"), Tokens.Num() == 1 && Tokens[0] == FName(TEXT("Gradient.Hero")));
	return true;
}

#endif
