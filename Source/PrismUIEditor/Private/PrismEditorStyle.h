#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Textures/SlateIcon.h"

/** The look of Prism's own parts in the editor. Purple is Prism's alone: the mark, its line, the token chips. */
namespace PrismEditorStyle
{
	void Startup();
	void Shutdown();

	/** One of the names below. */
	const FSlateBrush* GetBrush(FName Name);

	/** One of the names below, for a menu. */
	FSlateIcon GetIcon(FName Name);

	/** The rows of the token picker: the chosen one is purple. */
	const FTableRowStyle& GetPickerRowStyle();

	/** A number to drag without a box of its own: the field around it is the box. */
	const FSpinBoxStyle& GetBareSpinBoxStyle();

	/** A slider's handle without its bar. */
	const FSliderStyle& GetBareSliderStyle();

	/** Prism's triangle, white: tint it. */
	inline const FName Mark(TEXT("Prism.Mark"));
	/** The diamond of a token, and its outline for a value that has none. White: tint them. */
	inline const FName Token(TEXT("Prism.Token"));
	inline const FName TokenEmpty(TEXT("Prism.TokenEmpty"));
	/** The chip a token sits in. */
	inline const FName Chip(TEXT("Prism.Chip"));
	inline const FName ChipHovered(TEXT("Prism.Chip.Hovered"));
	inline const FName ChipMissing(TEXT("Prism.Chip.Missing"));
	inline const FName ChipMissingHovered(TEXT("Prism.Chip.Missing.Hovered"));
	/** The box of a value typed by hand. */
	inline const FName Field(TEXT("Prism.Field"));
	/** Around a colour, so that a dark one shows on the panel. */
	inline const FName SwatchOutline(TEXT("Prism.SwatchOutline"));
	/** Behind the icon of a button that is on. */
	inline const FName ButtonOn(TEXT("Prism.ButtonOn"));

	/** White icons of the layout rows: tint them. Side is the left one and Corner the top left: turn them for the others. */
	inline const FName Side(TEXT("Prism.Side"));
	inline const FName Corner(TEXT("Prism.Corner"));
	/** Left and right together; turned, top and bottom. */
	inline const FName Sides(TEXT("Prism.Sides"));
	/** Opens the four sides or corners. */
	inline const FName Each(TEXT("Prism.Each"));
	inline const FName Ratio(TEXT("Prism.Ratio"));
	/** Turns a gradient round, and a quarter turn. */
	inline const FName Reverse(TEXT("Prism.Reverse"));
	inline const FName Rotate(TEXT("Prism.Rotate"));
	/** The kinds of fill: solid, gradient, image, material. */
	inline const FName FillKinds[] = { TEXT("Prism.FillSolid"), TEXT("Prism.FillGradient"), TEXT("Prism.FillImage"), TEXT("Prism.FillMaterial") };
	/** Which sides a stroke is on: all, left, top, right, bottom, and each with a width of its own. */
	inline const FName StrokeSides[] = { TEXT("Prism.StrokeAll"), TEXT("Prism.StrokeLeft"), TEXT("Prism.StrokeTop"), TEXT("Prism.StrokeRight"),
		TEXT("Prism.StrokeBottom"), TEXT("Prism.StrokeCustom") };
	/** For a width and for a height. */
	inline const FName SizeFixed[] = { TEXT("Prism.SizeFixed"), TEXT("Prism.SizeFixed.Height") };
	inline const FName SizeAuto[] = { TEXT("Prism.SizeAuto"), TEXT("Prism.SizeAuto.Height") };
	inline const FName SizeMin[] = { TEXT("Prism.SizeMin"), TEXT("Prism.SizeMin.Height") };
	inline const FName SizeMax[] = { TEXT("Prism.SizeMax"), TEXT("Prism.SizeMax.Height") };

	/** Around the cell of a table that is being edited. */
	inline const FName CellActive(TEXT("Prism.CellActive"));

	/** A plain white disc: tint it. */
	inline const FName Dot(TEXT("Prism.Dot"));
	/** A white square with round corners: tint it. */
	inline const FName RoundBox(TEXT("Prism.RoundBox"));
	/** A plain white rectangle: tint it. */
	inline const FName Solid(TEXT("Prism.Solid"));

	inline const FLinearColor Purple = FLinearColor::FromSRGBColor(FColor(0xA0, 0x8C, 0xFF));
	/** The part of a slider's track after its handle. */
	inline const FLinearColor Track = FLinearColor::FromSRGBColor(FColor(0x12, 0x12, 0x12));
	/** The line at the left of Prism's rows. */
	inline const FLinearColor PurpleLine = FLinearColor::FromSRGBColor(FColor(0x7A, 0x6A, 0xD0));
	inline const FLinearColor ChipText = FLinearColor::FromSRGBColor(FColor(0xE6, 0xE0, 0xFF));
	inline const FLinearColor ChipValue = FLinearColor::FromSRGBColor(FColor(0x9C, 0x90, 0xD6));
	/** Behind a selected row. */
	inline const FLinearColor SelectedRow = FLinearColor::FromSRGBColor(FColor(0x3B, 0x33, 0x5E));
	/** Around the colour of a gradient stop that is not selected. */
	inline const FLinearColor StopFrame = FLinearColor::FromSRGBColor(FColor(0x5A, 0x5A, 0x5A));
	/** For a token the theme does not have. */
	inline const FLinearColor Amber = FLinearColor::FromSRGBColor(FColor(0xFF, 0xB8, 0x00));
	inline const FLinearColor AmberText = FLinearColor::FromSRGBColor(FColor(0xFF, 0xD5, 0x73));
}
