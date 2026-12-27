#pragma once

#include "Containers/StaticArray.h"
#include "CoreMinimal.h"
#include "Tokens/PrismTokenField.h"

class IPropertyHandle;

/** Which of the four numbers a control edits, one bit each. */
namespace PrismSideMask
{
	constexpr uint8 Of(int32 Index) { return static_cast<uint8>(1 << Index); }

	/** In the order of FMargin: left, top, right, bottom. */
	constexpr uint8 Horizontal = Of(0) | Of(2);
	constexpr uint8 Vertical = Of(1) | Of(3);
	constexpr uint8 All = 0xF;
}

/**
 * The four numbers of a padding or of a shape's corners, as the Details rows edit them: any of them together, with the
 * tokens laid over them the way the runtime structs resolve them. Each change is one undo step.
 */
class FPrismSides : public TSharedFromThis<FPrismSides>
{
public:
	static constexpr int32 Num = 4;

	struct FHandles
	{
		/** Left, top, right, bottom; for corners clockwise from the top left. */
		TStaticArray<TSharedPtr<IPropertyHandle>, Num> Values;
		/** The token for all four. Null for numbers that take none. */
		TSharedPtr<IPropertyHandle> Token;
		/** A token for one side, before the one for all. All null when the struct has none. */
		TStaticArray<TSharedPtr<IPropertyHandle>, Num> SideTokens;
		bool bCorners = false;
	};

	/**
	 * For an FPrismPadding, an FPrismCornerRadius or an FMargin, with the tokens that stand beside the FMargin (FindTokensOf).
	 * Null when the struct does not have the members this was written for.
	 */
	static TSharedPtr<FPrismSides> Make(const TSharedRef<IPropertyHandle>& Struct);

	/** For an FMargin with an FPrismSideTokens laid over it. Null when they lack a side. */
	static TSharedPtr<FPrismSides> MakeWithTokens(const TSharedPtr<IPropertyHandle>& Margin, const TSharedPtr<IPropertyHandle>& SideTokens);

	/**
	 * The tokens Prism keeps beside a margin: the member of the same class or struct with the margin's name and "Tokens" after it
	 * (Padding, PaddingTokens). Null when it has none.
	 */
	static TSharedPtr<IPropertyHandle> FindTokensOf(const IPropertyHandle& Margin);
	/** Whether the property is such a member, which the margin's own row shows. */
	static bool AreTokensOfMargin(const FProperty& Property);

	explicit FPrismSides(FHandles InHandles);

	/** Corner radii, not a padding. */
	bool AreCorners() const { return Handles.bCorners; }

	/** True when the sides can take a token without the others. */
	bool CanHaveToken(uint8 Mask) const;

	/** The token the sides follow. None for none, unset while there are different ones. */
	TOptional<FName> GetToken(uint8 Mask) const;
	/** The number typed by hand. Unset while there are different ones. */
	TOptional<float> GetNumber(uint8 Mask) const;
	/** What a number box shows: the number typed by hand, or for a part of a shared token what the token gives. */
	TOptional<float> GetShownNumber(uint8 Mask) const;

	/** The other sides keep what they follow. */
	void SetToken(uint8 Mask, FName Token, uint32 Flags = 0);
	/** The sides keep the numbers their token gave them, by each object's own theme. */
	void Detach(uint8 Mask);
	/** Makes room for a number typed over a token: detaches the sides, or all four when they share one that cannot be split. */
	void ReleaseForNumber(uint8 Mask);

	bool CanEdit() const;

	/** The properties SetToken changes. */
	TArray<TSharedRef<IPropertyHandle>> GetTokenHandles() const;

	/** The numbers' properties, to write them directly. */
	TArray<TSharedRef<IPropertyHandle>> GetValueHandles(uint8 Mask) const;

	/** The field a chip and its picker edit. Only for sides that can have a token. */
	TSharedRef<FPrismTokenField> MakeTokenField(uint8 Mask);

private:
	/** Everything the selected objects have, one entry for each object. */
	struct FState
	{
		TArray<FName> Token;
		TStaticArray<TArray<FName>, Num> SideTokens;
		TStaticArray<TArray<float>, Num> Values;
		TArray<UObject*> Objects;
	};

	bool Read(FState& Out) const;
	/** Writes what differs, as one undo step. */
	void Write(const FState& Before, const FState& After, const FText& Title, uint32 Flags = 0);

	FHandles Handles;
	/** Null for numbers that take no token. */
	const FPrismTokenKind* Kind = nullptr;
};
