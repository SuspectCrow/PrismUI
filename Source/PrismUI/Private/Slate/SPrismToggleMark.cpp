#include "Slate/SPrismToggleMark.h"

#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"

namespace PrismToggleMarkPrivate
{
	/** The check mark's three corners, as shares of the mark's size: down-stroke start, the turn, up-stroke end. */
	const FVector2f CheckStart(0.24f, 0.52f);
	const FVector2f CheckTurn(0.43f, 0.70f);
	const FVector2f CheckEnd(0.77f, 0.32f);
	/** Line thickness of the check mark as a share of the mark's smaller side. */
	constexpr float CheckThickness = 0.11f;
	constexpr float MinCheckThickness = 1.f;

	/** The radio dot's diameter, fully grown, as a share of the mark's smaller side. */
	constexpr float DotSize = 0.5f;

	/** An icon in place of the mark grows from this share of its size as it fades in. */
	constexpr float IconStartScale = 0.6f;

	/** The chevron's three corners when it points down. Pointing up mirrors them top to bottom. */
	const FVector2f ChevronLeft(0.25f, 0.38f);
	const FVector2f ChevronTip(0.5f, 0.62f);
	const FVector2f ChevronRight(0.75f, 0.38f);

	/** Below this the mark is not drawn at all. */
	constexpr float MinVisibleAmount = 0.001f;

	/** Draws an icon this tall in the middle of a square or a circle around Center. */
	void DrawIcon(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geometry, const FPrismMarkIcon& Icon, FVector2f Center, float Height, const FLinearColor& Color)
	{
		const FVector2f IconSize(Height * Icon.Aspect, Height);
		if (Icon.IsSet() && Height > 0.f && Color.A > 0.f)
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Geometry.ToPaintGeometry(IconSize, FSlateLayoutTransform(Center - IconSize * 0.5f)), &Icon.Brush, ESlateDrawEffect::None, Color);
		}
	}
}

void FPrismMarkIcon::Set(UObject* InResource, float InAspect)
{
	Resource = InResource;
	Aspect = InAspect;
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.SetResourceObject(InResource);
}

void SPrismToggleMark::Construct(const FArguments& InArgs)
{
	Kind = InArgs._Kind;
	SetCanTick(false);
}

void SPrismToggleMark::SetKind(EPrismIndicatorKind InKind)
{
	if (Kind != InKind)
	{
		Kind = InKind;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismToggleMark::SetLook(const FPrismMarkLook& InLook)
{
	Look = InLook;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SPrismToggleMark::SetAmount(float InAmount, const FPrismResolvedTransition& InTransition)
{
	InAmount = FMath::Clamp(InAmount, 0.f, 1.f);
	if (InAmount == TargetAmount && (bAnimating || Amount == TargetAmount))
	{
		return;
	}

	TargetAmount = InAmount;
	if (InTransition.IsInstant())
	{
		Amount = TargetAmount;
		bAnimating = false;
	}
	else
	{
		// Start from what is shown now, so a quick double toggle does not jump.
		StartAmount = Amount;
		Transition = InTransition;
		Elapsed = 0.f;
		bAnimating = true;
		if (!Timer.IsValid())
		{
			Timer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismToggleMark::HandleTimer));
		}
	}
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SPrismToggleMark::AdvanceTime(float DeltaTime)
{
	if (!bAnimating)
	{
		return;
	}
	Elapsed += FMath::Max(DeltaTime, 0.f);
	if (Transition.IsFinished(Elapsed))
	{
		Amount = TargetAmount;
		bAnimating = false;
	}
	else
	{
		// Not clamped: an easing that overshoots may carry the thumb a little past its end and back.
		Amount = FMath::Lerp(StartAmount, TargetAmount, Transition.Evaluate(Elapsed));
	}
	Invalidate(EInvalidateWidgetReason::Paint);
}

EActiveTimerReturnType SPrismToggleMark::HandleTimer(double CurrentTime, float DeltaTime)
{
	AdvanceTime(DeltaTime);
	if (bAnimating)
	{
		return EActiveTimerReturnType::Continue;
	}
	Timer.Reset();
	return EActiveTimerReturnType::Stop;
}

void SPrismToggleMark::ComputeThumb(FVector2f MarkSize, float InAmount, FVector2f& OutPosition, float& OutDiameter, float Inset)
{
	OutDiameter = FMath::Max(MarkSize.Y - 2.f * Inset, 0.f);
	const float Travel = FMath::Max(MarkSize.X - 2.f * Inset - OutDiameter, 0.f);
	OutPosition = FVector2f(Inset + Travel * InAmount, Inset);
}

int32 SPrismToggleMark::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace PrismToggleMarkPrivate;

	const FVector2f Size = AllottedGeometry.GetLocalSize();
	if (Size.X <= 0.f || Size.Y <= 0.f)
	{
		return LayerId;
	}
	const FLinearColor Color = InWidgetStyle.GetForegroundColor() * InWidgetStyle.GetColorAndOpacityTint();
	const float SmallerSide = FMath::Min(Size.X, Size.Y);

	if ((Kind == EPrismIndicatorKind::Check || Kind == EPrismIndicatorKind::Radio) && Look.Mark.IsSet())
	{
		const float Shown = FMath::Clamp(Amount, 0.f, 1.f);
		DrawIcon(OutDrawElements, LayerId, AllottedGeometry, Look.Mark, Size * 0.5f, SmallerSide * Look.MarkSize * FMath::Lerp(IconStartScale, 1.f, Shown), Color.CopyWithNewOpacity(Color.A * Shown));
		return LayerId;
	}

	switch (Kind)
	{
	case EPrismIndicatorKind::Switch:
	{
		// The thumb is always there; the amount only says where.
		FVector2f Position;
		float Diameter = 0.f;
		ComputeThumb(Size, Amount, Position, Diameter, Look.ThumbInset);
		if (Diameter > 0.f)
		{
			const FLinearColor ThumbColor = Look.ThumbColor.IsSet() ? *Look.ThumbColor * InWidgetStyle.GetColorAndOpacityTint() : Color;
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(FVector2f(Diameter, Diameter), FSlateLayoutTransform(Position)), &RoundBrush, ESlateDrawEffect::None, ThumbColor);
			if (Look.ThumbOn.IsSet() || Look.ThumbOff.IsSet())
			{
				// Their own colour and opacity: a thumb that is not there leaves them as the thumb.
				const float Shown = FMath::Clamp(Amount, 0.f, 1.f);
				const FLinearColor IconColor = Look.ThumbIconColor * InWidgetStyle.GetColorAndOpacityTint();
				const FVector2f Center = Position + FVector2f(Diameter, Diameter) * 0.5f;
				DrawIcon(OutDrawElements, LayerId + 1, AllottedGeometry, Look.ThumbOff, Center, Diameter * Look.ThumbIconSize, IconColor.CopyWithNewOpacity(IconColor.A * (1.f - Shown)));
				DrawIcon(OutDrawElements, LayerId + 1, AllottedGeometry, Look.ThumbOn, Center, Diameter * Look.ThumbIconSize, IconColor.CopyWithNewOpacity(IconColor.A * Shown));
				return LayerId + 1;
			}
		}
		break;
	}
	case EPrismIndicatorKind::Radio:
	{
		const float Diameter = SmallerSide * DotSize * Amount;
		if (Amount > MinVisibleAmount && Diameter > 0.f)
		{
			const FVector2f Position = (Size - FVector2f(Diameter, Diameter)) * 0.5f;
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(FVector2f(Diameter, Diameter), FSlateLayoutTransform(Position)), &RoundBrush, ESlateDrawEffect::None, Color);
		}
		break;
	}
	case EPrismIndicatorKind::Chevron:
	{
		// Always drawn. The amount carries each corner to its mirror image, so half way it is a flat line.
		const float Flip = FMath::Clamp(Amount, 0.f, 1.f);
		const auto Corner = [&](const FVector2f& Down)
		{
			return FVector2f(Down.X, FMath::Lerp(Down.Y, 1.f - Down.Y, Flip)) * Size;
		};
		TArray<FVector2f> Points;
		Points.Add(Corner(ChevronLeft));
		Points.Add(Corner(ChevronTip));
		Points.Add(Corner(ChevronRight));
		const float Thickness = FMath::Max(SmallerSide * CheckThickness, MinCheckThickness) * AllottedGeometry.Scale;
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), MoveTemp(Points), ESlateDrawEffect::None, Color, /*bAntialias*/ true, Thickness);
		break;
	}
	default:
	{
		if (Amount <= MinVisibleAmount)
		{
			break;
		}
		// The mark is drawn like a pen would: the down-stroke first, then the up-stroke, as far as the amount goes.
		const FVector2f Start = CheckStart * Size;
		const FVector2f Turn = CheckTurn * Size;
		const FVector2f End = CheckEnd * Size;
		const float DownLength = FVector2f::Distance(Start, Turn);
		const float UpLength = FVector2f::Distance(Turn, End);
		const float Drawn = FMath::Clamp(Amount, 0.f, 1.f) * (DownLength + UpLength);

		TArray<FVector2f, TInlineAllocator<3>> Points;
		Points.Add(Start);
		if (Drawn <= DownLength)
		{
			Points.Add(FMath::Lerp(Start, Turn, DownLength > 0.f ? Drawn / DownLength : 1.f));
		}
		else
		{
			Points.Add(Turn);
			Points.Add(FMath::Lerp(Turn, End, UpLength > 0.f ? (Drawn - DownLength) / UpLength : 1.f));
		}

		// Line thickness is given in screen pixels, so it is scaled here like everything else is by the geometry.
		const float Thickness = FMath::Max(SmallerSide * CheckThickness, MinCheckThickness) * AllottedGeometry.Scale;
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), TArray<FVector2f>(Points), ESlateDrawEffect::None, Color, /*bAntialias*/ true, Thickness);
		break;
	}
	}
	return LayerId;
}

FVector2D SPrismToggleMark::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D::ZeroVector;
}
