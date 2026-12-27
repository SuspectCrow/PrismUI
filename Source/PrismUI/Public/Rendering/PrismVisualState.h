#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Rendering/PrismShapeDesc.h"

/**
 * Everything about a widget's look that can change with its interaction state, resolved to plain values: the shape,
 * the colour of its content and a render transform. Two of these can be interpolated, which is how every Prism widget
 * animates between normal, hovered, pressed and the rest.
 */
struct PRISMUI_API FPrismVisualState
{
	FPrismShapeDesc Shape;

	/**
	 * Colour handed down to the content: text and icons that use the foreground colour follow it.
	 * When unset the content keeps whatever colour it would have had.
	 */
	bool bHasContentColor = false;
	FLinearColor ContentColor = FLinearColor::White;

	/** Render transform around the widget's centre. It moves pixels, not layout: neighbours do not shift. */
	float Scale = 1.f;
	FVector2f Translation = FVector2f::ZeroVector;
	float RotationDegrees = 0.f;

	bool HasTransform() const;

	static void Lerp(const FPrismVisualState& A, const FPrismVisualState& B, float Alpha, FPrismVisualState& Out);

	bool operator==(const FPrismVisualState& Other) const;
	bool operator!=(const FPrismVisualState& Other) const { return !(*this == Other); }
};

/**
 * Runs one transition between two visual states.
 *
 * Plain C++ with no clock of its own: the owner calls Advance with the frame's delta time while IsActive, and stops
 * calling when it returns false. Nothing here ticks by itself, so an idle widget costs nothing.
 */
class PRISMUI_API FPrismVisualTransition
{
public:
	/** Begins moving from one state to another. Starting again mid-way is how an interrupted animation blends. */
	void Start(const FPrismVisualState& InFrom, const FPrismVisualState& InTo, const FPrismResolvedTransition& InTransition);
	void Stop() { bActive = false; }

	bool IsActive() const { return bActive; }
	const FPrismVisualState& GetTarget() const { return To; }

	/**
	 * Moves time forward and writes the state to show. Returns false when the target has been reached; OutState is
	 * then exactly the target and the transition is no longer active.
	 */
	bool Advance(float DeltaTime, FPrismVisualState& OutState);

private:
	FPrismVisualState From;
	FPrismVisualState To;
	FPrismResolvedTransition Transition;
	float Elapsed = 0.f;
	bool bActive = false;
};
