#pragma once

#include "CoreMinimal.h"
#include "Tokens/PrismTokenKind.h"

class IPropertyHandle;
class UPackage;

/**
 * The token a Details row edits and, when the row has one, the value it stands in for. Each change is one undo step.
 * A row whose token is spread over several properties, such as two sides of a padding, derives from this.
 */
class FPrismTokenField : public TSharedFromThis<FPrismTokenField>
{
public:
	/** InValue: the property used while there is no token (a colour or a number), or null for a row that is only a token. */
	FPrismTokenField(const FPrismTokenKind& InKind, TSharedRef<IPropertyHandle> InToken, TSharedPtr<IPropertyHandle> InValue = nullptr);
	virtual ~FPrismTokenField();

	const FPrismTokenKind& GetKind() const { return Kind; }

	/** None for no token. Unset while there are different ones. */
	virtual TOptional<FName> GetToken() const;

	/** False only when no selected object has a token. */
	bool HasToken() const;

	virtual bool HasValue() const { return Value.IsValid(); }
	virtual bool CanEdit() const;

	void SetToken(FName Token);

	/** Clears the token. A row with a value takes over what the token gave each object, so nothing changes on screen. */
	void Detach();

	/** Shows a token on the selected objects without an undo step, until EndTry. SetToken and Detach end it themselves. */
	void Try(FName Token);
	/** Puts back what was there before the first Try. */
	void EndTry();

	/** The theme the values shown come from. */
	const UPrismTheme& GetTheme() const;

	/** What the theme holds for the token. Looked up once a frame, however many parts of the row ask. */
	const FPrismTokenPreview& GetPreview() const;

	/** What the row shows now, in the token or by hand: a token made from this field starts with it. */
	FPrismTokenPreview GetShownValue() const;

	/** The colour on screen: the token's, or the value typed by hand when the theme lacks the token. Unset for other kinds. */
	TOptional<FLinearColor> GetShownColor() const;

protected:
	/** Flags: EPropertyValueSetFlags. */
	virtual void WriteToken(FName Token, uint32 Flags);
	virtual void WriteDetached();
	/** Every property WriteToken changes. */
	virtual TArray<TSharedRef<IPropertyHandle>> GetWritten() const;
	/** The colour typed by hand. Unset when the value is none, or not the same everywhere. */
	virtual TOptional<FLinearColor> ReadColor() const;
	/** The same for a number. */
	virtual TOptional<float> ReadNumber() const;
	/** Keeps what a try will change, for PutBack. False when it cannot be read. */
	virtual bool Remember();
	virtual void PutBack();

private:
	/** After a change, so that the row does not show the last token for a frame. */
	void ForgetPreview() { PreviewFrame.Reset(); }

	bool bTrying = false;
	/** What PutBack writes: the properties and, for each, the value of each object. */
	TArray<TSharedRef<IPropertyHandle>> TriedHandles;
	TArray<TArray<FString>> TriedValues;
	/** Trying is no change to save: these had none. */
	TArray<TWeakObjectPtr<UPackage>> CleanPackages;

	const FPrismTokenKind& Kind;
	TSharedRef<IPropertyHandle> Token;
	TSharedPtr<IPropertyHandle> Value;

	mutable FPrismTokenPreview Preview;
	mutable TOptional<uint64> PreviewFrame;
};
