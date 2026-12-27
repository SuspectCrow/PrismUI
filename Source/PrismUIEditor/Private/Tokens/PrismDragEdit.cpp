#include "Tokens/PrismDragEdit.h"

#include "Editor.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "PrismDragEdit"

FPrismDragEdit::FPrismDragEdit(TSharedRef<IPropertyHandle> InHandle)
	: Handles({ InHandle })
	, Name(InHandle->GetPropertyDisplayName())
{
}

FPrismDragEdit::FPrismDragEdit(TArray<TSharedRef<IPropertyHandle>> InHandles, FText InName)
	: Handles(MoveTemp(InHandles))
	, Name(MoveTemp(InName))
{
	check(!Handles.IsEmpty());
}

FPrismDragEdit::~FPrismDragEdit()
{
	End();
}

FText FPrismDragEdit::GetTitle() const
{
	return FText::Format(LOCTEXT("Edit", "Edit {0}"), Name);
}

void FPrismDragEdit::Begin()
{
	if (!bDragging && GEditor)
	{
		bDragging = true;
		LastValue.Reset();
		GEditor->BeginTransaction(GetTitle());
	}
}

void FPrismDragEdit::Set(const FString& Value)
{
	if (bDragging)
	{
		LastValue = Value;
		for (const TSharedRef<IPropertyHandle>& Handle : Handles)
		{
			Handle->SetValueFromFormattedString(Value, EPropertyValueSetFlags::InteractiveChange);
		}
		return;
	}
	// Dropped by the editor when nothing is written.
	const FScopedTransaction Transaction(GetTitle());
	for (const TSharedRef<IPropertyHandle>& Handle : Handles)
	{
		// Not PPF_PropertyWindow: that rounds. Several different values never compare equal to one.
		FString Current;
		if (Handle->GetValueAsFormattedString(Current, PPF_None) != FPropertyAccess::Success || Current != Value)
		{
			Handle->SetValueFromFormattedString(Value);
		}
	}
}

void FPrismDragEdit::End()
{
	if (!bDragging)
	{
		return;
	}
	bDragging = false;
	if (!LastValue.IsEmpty())
	{
		// The finished change: the designer copies it from the preview to the Blueprint only now.
		for (const TSharedRef<IPropertyHandle>& Handle : Handles)
		{
			Handle->SetValueFromFormattedString(LastValue);
		}
	}
	if (GEditor)
	{
		GEditor->EndTransaction();
	}
}

#undef LOCTEXT_NAMESPACE
