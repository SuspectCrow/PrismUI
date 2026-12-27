#include "Gradient/PrismGradientModel.h"

#include "Core/PrismTheme.h"

void FPrismGradientModel::SetGradient(const TArray<FPrismGradientStop>& InStops, bool bInBlendInSrgb, const UPrismTheme* InTheme)
{
	Stops = InStops;
	bBlendInSrgb = bInBlendInSrgb;
	Theme = InTheme;

	Paint = FPrismPaint();
	Paint.Type = EPrismFillType::LinearGradient;
	Paint.bInterpolateInSRGB = bBlendInSrgb;
	Paint.Stops.Reserve(Stops.Num());
	for (const FPrismGradientStop& Stop : Stops)
	{
		FPrismPaintStop& Resolved = Paint.Stops.AddDefaulted_GetRef();
		Resolved.Position = Stop.Position;
		Resolved.Color = Stop.Color.Resolve(InTheme);
	}
	Paint.Stops.StableSort([](const FPrismPaintStop& A, const FPrismPaintStop& B) { return A.Position < B.Position; });
}

FLinearColor FPrismGradientModel::ResolveBase(const FPrismColor& Color) const
{
	FPrismColor Opaque = Color;
	Opaque.Opacity = 1.f;
	return Opaque.Resolve(Theme.Get());
}

bool FPrismGradientModel::HasAlpha() const
{
	return Paint.Stops.ContainsByPredicate([](const FPrismPaintStop& Stop) { return Stop.Color.A < 1.f - KINDA_SMALL_NUMBER; });
}

FPrismColor FPrismGradientModel::MakeStopColor(const FLinearColor& Color, float Opacity)
{
	FPrismColor Result(FLinearColor(Color.R, Color.G, Color.B, 1.f));
	Result.Opacity = FMath::Clamp(Opacity * Color.A, 0.f, 1.f);
	return Result;
}

bool FPrismGradientModel::SameStops(const TArray<FPrismGradientStop>& A, const TArray<FPrismGradientStop>& B)
{
	if (A.Num() != B.Num())
	{
		return false;
	}
	for (int32 Index = 0; Index < A.Num(); ++Index)
	{
		const FPrismColor& ColorA = A[Index].Color;
		const FPrismColor& ColorB = B[Index].Color;
		if (A[Index].Position != B[Index].Position || ColorA.Token != ColorB.Token || ColorA.Value != ColorB.Value || ColorA.Opacity != ColorB.Opacity)
		{
			return false;
		}
	}
	return true;
}
