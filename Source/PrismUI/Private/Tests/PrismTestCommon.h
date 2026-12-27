#pragma once

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Shared by the Prism UI automation tests. They are named PrismUI.<Area>.<Feature> and run with
 * Tools/Scripts/Test.ps1 -Filter "^PrismUI."
 */
namespace PrismTests
{
	inline constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	inline bool NearlyEqual(const FLinearColor& A, const FLinearColor& B, float Tolerance = 0.005f)
	{
		return FMath::IsNearlyEqual(A.R, B.R, Tolerance) && FMath::IsNearlyEqual(A.G, B.G, Tolerance)
			&& FMath::IsNearlyEqual(A.B, B.B, Tolerance) && FMath::IsNearlyEqual(A.A, B.A, Tolerance);
	}

	inline bool SameRGB(const FLinearColor& A, const FLinearColor& B, float Tolerance = 0.005f)
	{
		return FMath::IsNearlyEqual(A.R, B.R, Tolerance) && FMath::IsNearlyEqual(A.G, B.G, Tolerance) && FMath::IsNearlyEqual(A.B, B.B, Tolerance);
	}
}

#endif
