#include "Styles/PrismTextStyle.h"

#include "Materials/MaterialInterface.h"

void FPrismTextEffects::ResolveShadows(const UPrismTheme* Theme, TArray<FPrismResolvedTextShadow>& OutShadows) const
{
	OutShadows.Reset();
	for (const FPrismTextShadow& Shadow : Shadows)
	{
		if (!Shadow.bVisible)
		{
			continue;
		}
		const FLinearColor Color = Shadow.Color.Resolve(Theme);
		if (Color.A <= 0.f)
		{
			continue;
		}
		FPrismResolvedTextShadow& Resolved = OutShadows.AddDefaulted_GetRef();
		Resolved.Type = Shadow.Type;
		Resolved.Blur = FMath::Max(Shadow.Blur, 0.f);
		Resolved.Color = Color;
		// Only what the kind uses: a value its editor hides must not make two shadows differ.
		switch (Shadow.Type)
		{
		case EPrismTextShadowType::Long:
			Resolved.Angle = FRotator::NormalizeAxis(Shadow.Angle);
			Resolved.Length = FMath::Max(Shadow.Length, 0.f);
			Resolved.Fade = FMath::Clamp(Shadow.Fade, 0.f, 1.f);
			break;
		case EPrismTextShadowType::Inner:
			Resolved.Offset = FVector2f(Shadow.Offset);
			break;
		default:
			Resolved.Offset = FVector2f(Shadow.Offset);
			Resolved.Spread = FMath::Max(Shadow.Spread, 0.f);
			break;
		}
	}
}
