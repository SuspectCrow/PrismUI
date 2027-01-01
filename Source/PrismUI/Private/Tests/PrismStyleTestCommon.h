#pragma once

#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismUISettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Styles/PrismStyleAsset.h"
#include "UObject/Package.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismStateShape.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Themes with styles, and widgets to show them on. Shared by the tests of named and default styles. */
namespace PrismStyleTests
{
	inline UWorld* FindAnyWorld()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World())
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	struct FScopedDefaultTheme
	{
		explicit FScopedDefaultTheme(UPrismTheme* Theme)
			: Before(GetDefault<UPrismUISettings>()->DefaultTheme)
		{
			Set(Theme);
		}
		~FScopedDefaultTheme()
		{
			GetMutableDefault<UPrismUISettings>()->DefaultTheme = Before;
			FPrismThemeRegistry::BroadcastThemeChanged();
		}
		void Set(UPrismTheme* Theme)
		{
			GetMutableDefault<UPrismUISettings>()->DefaultTheme = Theme;
			FPrismThemeRegistry::BroadcastThemeChanged();
		}
		TSoftObjectPtr<UPrismTheme> Before;
	};

	inline UPrismTheme* MakeTheme(UPrismTheme* Parent)
	{
		UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
		Theme->Parent = Parent;
		return Theme;
	}

	/** A button style told apart by its corner radius. */
	inline UPrismButtonStyle* MakeButtonStyle(float Radius)
	{
		UPrismButtonStyle* Style = NewObject<UPrismButtonStyle>(GetTransientPackage());
		Style->Look.Normal.Shape.CornerRadius = FPrismCornerRadius(Radius);
		Style->MinHeight = FPrismScalar(70.f);
		Style->LabelTypography = TEXT("Heading.Small");
		return Style;
	}

	inline float GetRadius(const UPrismButton& Button)
	{
		return Button.GetBackground()->GetEffectiveLook().Normal.Shape.CornerRadius.Resolve(FPrismThemeRegistry::ResolveTheme(&Button)).X;
	}

	inline float GetMinHeight(const UPrismButton& Button)
	{
		return Button.GetBackground()->GetSizeConstraints().MinHeight;
	}
}

#endif
