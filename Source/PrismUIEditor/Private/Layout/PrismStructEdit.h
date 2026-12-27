#pragma once

#include "CoreMinimal.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"

/**
 * Reads and writes a struct property as a whole, for each selected object by itself. The members the panel shows as a check
 * box before another one (InlineEditConditionToggle) have no handle to write them with.
 */
namespace PrismStructEdit
{
	/** One entry for each object. Only until the next change of the property. */
	template <typename StructType>
	TArray<const StructType*> Read(const IPropertyHandle& Handle)
	{
		TArray<const StructType*> Result;
		Handle.EnumerateConstRawData([&Result](const void* Data, const int32, const int32)
		{
			if (Data)
			{
				Result.Add(static_cast<const StructType*>(Data));
			}
			return true;
		});
		return Result;
	}

	/** True when the test holds for any object. */
	template <typename StructType>
	bool Any(const IPropertyHandle& Handle, TFunctionRef<bool(const StructType&)> Test)
	{
		return Read<StructType>(Handle).ContainsByPredicate([&Test](const StructType* Value) { return Test(*Value); });
	}

	/** One undo step, or none when nothing changed. Change gets the object's index. */
	template <typename StructType>
	void Edit(const TSharedRef<IPropertyHandle>& Handle, const FText& Title, TFunctionRef<void(StructType&, int32)> Change,
		EPropertyValueSetFlags::Type Flags = EPropertyValueSetFlags::DefaultFlags)
	{
		// The value as its own default: every member is written, not only those that differ from one.
		const auto ToText = [](const StructType& Value)
		{
			FString Text;
			StructType::StaticStruct()->ExportText(Text, &Value, &Value, nullptr, PPF_None, nullptr);
			return Text;
		};
		const TArray<const StructType*> Now = Read<StructType>(*Handle);
		bool bChanged = false;
		TArray<FString> Values;
		for (int32 Index = 0; Index < Now.Num(); ++Index)
		{
			StructType Value = *Now[Index];
			Change(Value, Index);
			bChanged |= Values.Add_GetRef(ToText(Value)) != ToText(*Now[Index]);
		}
		if (bChanged)
		{
			const FScopedTransaction Transaction(Title);
			Handle->SetPerObjectValues(Values, Flags);
		}
	}
}
