// The session's actions on assets: presets (detach, save as) and baking the gradient into a texture.
#include "Gradient/PrismGradientEditSession.h"

#include "AssetToolsModule.h"
#include "Blueprint/UserWidget.h"
#include "Core/PrismTheme.h"
#include "Engine/Blueprint.h"
#include "Gradient/PrismGradientPresetAsset.h"
#include "Misc/PackageName.h"
#include "PrismTextureBaker.h"
#include "PropertyHandle.h"
#include "Rendering/PrismShapeDesc.h"
#include "ScopedTransaction.h"
#include "Styles/PrismGradientPreset.h"
#include "UObject/Package.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientEditSessionAssetsPrivate
{
	/** CSS angles: 90 degrees runs left to right. */
	constexpr float LeftToRightDegrees = 90.f;
	/** Where a bake goes when the edited object is in no asset at all. */
	const TCHAR* FallbackBakeFolder = TEXT("/Game");
	/** Asset prefixes such as WBP_ or UI_ are this long at most. */
	constexpr int32 MaxAssetPrefixLength = 4;
}

void FPrismGradientEditSession::UsePreset(UPrismGradientPreset* NewPreset)
{
	if (!PresetHandle.IsValid() || !PresetHandle->IsValidHandle() || (NewPreset == Preset.Get() && ThemeGradient.IsNone()))
	{
		return;
	}
	const FScopedTransaction Transaction(LOCTEXT("UsePreset", "Use Gradient Preset"));
	UObject* const Value = NewPreset;
	PresetHandle->SetValue(Value);
	FName Token;
	if (TokenHandle.IsValid() && TokenHandle->IsValidHandle() && (TokenHandle->GetValue(Token) != FPropertyAccess::Success || !Token.IsNone()))
	{
		TokenHandle->SetValue(FName());
	}
	Refresh();
}

void FPrismGradientEditSession::UseThemeGradient(FName Token)
{
	if (TokenHandle.IsValid() && TokenHandle->IsValidHandle() && Token != ThemeGradient)
	{
		const FScopedTransaction Transaction(LOCTEXT("UseThemeGradient", "Use Theme Gradient"));
		TokenHandle->SetValue(Token);
		Refresh();
	}
}

void FPrismGradientEditSession::DetachPreset()
{
	const UPrismGradientPreset* Source = Preset.Get();
	if (!Source || bMultipleValues || !PresetHandle->IsValidHandle() || !StopsHandle->IsValidHandle())
	{
		return;
	}
	const TArray<FPrismGradientStop> PresetStops = Source->Stops;
	const bool bPresetBlend = Source->bBlendLikeFigma;
	FScopedTransaction Transaction(LOCTEXT("DetachPreset", "Detach Gradient Preset"));
	// The preset's colours become the objects' own, then the preset goes, so what is drawn does not change. Written in
	// place rather than through WriteStops: the objects' own stops may differ, which is not editing them one by one.
	StopsHandle->NotifyPreChange();
	TArray<void*> RawData;
	StopsHandle->AccessRawData(RawData);
	for (void* Data : RawData)
	{
		if (Data)
		{
			*static_cast<TArray<FPrismGradientStop>*>(Data) = PresetStops;
		}
	}
	StopsHandle->NotifyPostChange(EPropertyChangeType::ValueSet);
	StopsHandle->NotifyFinishedChangingProperties();
	if (BlendHandle.IsValid() && BlendHandle->IsValidHandle())
	{
		BlendHandle->SetValue(bPresetBlend);
	}
	UObject* const NoPreset = nullptr;
	PresetHandle->SetValue(NoPreset);
	if (TokenHandle.IsValid() && TokenHandle->IsValidHandle())
	{
		TokenHandle->SetValue(FName());
	}
	Refresh();
}

UPrismGradientPreset* FPrismGradientEditSession::SaveAsPreset(const FString& PackagePath, const FString& AssetName)
{
	if (!CanEdit() || !PresetHandle.IsValid() || !PresetHandle->IsValidHandle())
	{
		return nullptr;
	}
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
	UPrismGradientPreset* NewPreset = Cast<UPrismGradientPreset>(
		AssetTools.CreateAsset(AssetName, PackagePath, UPrismGradientPreset::StaticClass(), NewObject<UPrismGradientPresetFactory>()));
	if (!NewPreset)
	{
		return nullptr;
	}
	bool bBlendInSrgb = true;
	if (BlendHandle.IsValid() && BlendHandle->IsValidHandle())
	{
		BlendHandle->GetValue(bBlendInSrgb);
	}
	NewPreset->Stops = GetStops();
	NewPreset->bBlendLikeFigma = bBlendInSrgb;
	NewPreset->MarkPackageDirty();

	FScopedTransaction Transaction(LOCTEXT("SaveAsPreset", "Save Gradient as Preset"));
	UObject* const Value = NewPreset;
	PresetHandle->SetValue(Value);
	Refresh();
	return NewPreset;
}

bool FPrismGradientEditSession::MakePaint(FPrismPaint& OutPaint) const
{
	const UPrismTheme* Theme = FindTheme();
	// The struct the stops belong to holds the shape: a fill or a text gradient.
	const TSharedPtr<IPropertyHandle> Parent = StopsHandle->GetParentHandle();
	const FStructProperty* Struct = Parent.IsValid() && Parent->IsValidHandle() ? CastField<FStructProperty>(Parent->GetProperty()) : nullptr;
	if (Struct)
	{
		TArray<void*> RawData;
		Parent->AccessRawData(RawData);
		const void* First = RawData.Num() > 0 ? RawData[0] : nullptr;
		if (First && Struct->Struct == FPrismFill::StaticStruct())
		{
			return static_cast<const FPrismFill*>(First)->Resolve(Theme, OutPaint);
		}
		if (First && Struct->Struct == FPrismGradient::StaticStruct())
		{
			return static_cast<const FPrismGradient*>(First)->Resolve(Theme, OutPaint);
		}
	}
	FPrismGradient Gradient;
	Gradient.Type = EPrismGradientType::Linear;
	Gradient.Angle = PrismGradientEditSessionAssetsPrivate::LeftToRightDegrees;
	Gradient.Stops = GetStops();
	if (BlendHandle.IsValid() && BlendHandle->IsValidHandle())
	{
		BlendHandle->GetValue(Gradient.bBlendLikeFigma);
	}
	return Gradient.Resolve(Theme, OutPaint);
}

FName FPrismGradientEditSession::GetAssetPackage() const
{
	TArray<UObject*> Objects;
	StopsHandle->GetOuterObjects(Objects);
	const UObject* Source = Objects.Num() > 0 ? Objects[0] : nullptr;
	// The UMG designer shows a preview widget, which lives in no asset: the bake goes beside its Widget Blueprint.
	if (Source && Source->GetOutermost() == GetTransientPackage())
	{
		const UUserWidget* UserWidget = Source->GetTypedOuter<UUserWidget>();
		const UBlueprint* Blueprint = UserWidget ? UBlueprint::GetBlueprintFromClass(UserWidget->GetClass()) : nullptr;
		Source = Blueprint ? static_cast<const UObject*>(Blueprint) : nullptr;
	}
	return Source ? Source->GetOutermost()->GetFName() : FName();
}

void FPrismGradientEditSession::GetBakeTarget(FString& OutFolder, FString& OutBaseName) const
{
	const FName Package = GetAssetPackage();
	const FString PackageName = Package.IsNone() ? FString() : Package.ToString();
	OutFolder = PackageName.IsEmpty() ? PrismGradientEditSessionAssetsPrivate::FallbackBakeFolder : FPackageName::GetLongPackagePath(PackageName);
	OutBaseName = PackageName.IsEmpty() ? FString(TEXT("Gradient")) : FPackageName::GetShortName(PackageName);
	// WBP_Menu gives T_Menu_...: the texture takes its own prefix.
	int32 Underscore = INDEX_NONE;
	if (OutBaseName.FindChar(TEXT('_'), Underscore) && Underscore > 0 && Underscore <= PrismGradientEditSessionAssetsPrivate::MaxAssetPrefixLength
		&& Underscore + 1 < OutBaseName.Len())
	{
		bool bPrefix = true;
		for (int32 Index = 0; Index < Underscore; ++Index)
		{
			bPrefix &= FChar::IsUpper(OutBaseName[Index]);
		}
		if (bPrefix)
		{
			OutBaseName.RightChopInline(Underscore + 1);
		}
	}
}

UTexture2D* FPrismGradientEditSession::BakeToTexture(int32 Size) const
{
	FPrismPaint Paint;
	if (bMultipleValues || !MakePaint(Paint))
	{
		return nullptr;
	}
	FString Folder;
	FString BaseName;
	GetBakeTarget(Folder, BaseName);
	return PrismTextureBaker::BakeGradientToTexture(Paint, Size, Folder, FString::Printf(TEXT("T_%s_Gradient_%d"), *BaseName, Size));
}

void FPrismGradientEditSession::OnObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
	if (Object && (Object == Preset.Get() || (TokenHandle.IsValid() && Object->IsA<UPrismTheme>())))
	{
		Refresh();
	}
}

#undef LOCTEXT_NAMESPACE
