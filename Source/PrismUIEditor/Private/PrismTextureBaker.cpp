#include "PrismTextureBaker.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Misc/ScopedSlowTask.h"
#include "Rendering/PrismShapeDesc.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"
#include "TextureCompiler.h"
#include "TextureResource.h"
#include "UObject/Package.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Notifications/SNotificationList.h"

#define LOCTEXT_NAMESPACE "PrismTextureBaker"

DEFINE_LOG_CATEGORY(LogPrismUIEditor);

namespace PrismTextureBakerPrivate
{
	/** How long the notification stays: longer when it lists failures. */
	constexpr float NotificationSeconds = 4.f;
	constexpr float FailureNotificationSeconds = 10.f;

	/** How long a baked material's textures stay fully loaded: long enough for one bake. */
	constexpr float ResidentSeconds = 30.f;
}

bool PrismTextureBaker::BakePixels(UMaterialInterface* Material, int32 Size, TArray<FColor>& OutPixels, FString& OutError)
{
	OutPixels.Reset();
	if (!IsValid(Material))
	{
		OutError = TEXT("No material.");
		return false;
	}
	if (!Material->IsUIMaterial())
	{
		OutError = FString::Printf(TEXT("%s is not a User Interface material (Material Domain)."), *Material->GetName());
		return false;
	}
	if (Size < 1 || Size > MaxSize)
	{
		OutError = FString::Printf(TEXT("Size %d is outside 1..%d."), Size, MaxSize);
		return false;
	}
	if (!FApp::CanEverRender() || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		OutError = TEXT("This process cannot draw (started with -nullrhi or as a commandlet).");
		return false;
	}

	// While shaders compile the engine draws a fallback material instead, and while a texture compiles or streams
	// in, a placeholder: wait for both, so a material with a texture bakes its real pixels.
	Material->EnsureIsComplete();
	TArray<UTexture*> Textures;
	Material->GetUsedTextures(Textures);
	FTextureCompilingManager::Get().FinishCompilation(Textures);
	for (UTexture* Texture : Textures)
	{
		if (Texture)
		{
			Texture->SetForceMipLevelsToBeResident(PrismTextureBakerPrivate::ResidentSeconds);
			Texture->WaitForStreaming();
		}
	}

	// Slate blends onto the transparent clear, which multiplies colour by alpha. A float target keeps enough
	// precision to divide it back out.
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(GetTransientPackage(), NAME_None, RF_Transient);
	Target->ClearColor = FLinearColor::Transparent;
	Target->InitCustomFormat(Size, Size, PF_FloatRGBA, /*bInForceLinearGamma*/ true);
	Target->UpdateResourceImmediate(true);

	FSlateBrush Brush;
	Brush.SetResourceObject(Material);
	Brush.ImageSize = FVector2D(Size, Size);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	const TSharedRef<SWidget> Image = SNew(SImage).Image(&Brush);

	// Linear output; the pixels are encoded to sRGB below, as the screen encodes the live material.
	FWidgetRenderer* Renderer = new FWidgetRenderer(/*bUseGammaCorrection*/ false, /*bInClearTarget*/ true);
	Renderer->DrawWidget(Target, Image, FVector2D(Size, Size), 0.f);
	FlushRenderingCommands();
	BeginCleanup(Renderer);

	TArray<FLinearColor> Drawn;
	FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
	const bool bRead = Resource && Resource->ReadLinearColorPixels(Drawn, FReadSurfaceDataFlags(RCM_MinMax));
	Target->ReleaseResource();
	if (!bRead || Drawn.Num() != Size * Size)
	{
		OutError = TEXT("Could not read the drawn pixels back.");
		return false;
	}

	OutPixels.SetNumUninitialized(Drawn.Num());
	for (int32 Index = 0; Index < Drawn.Num(); ++Index)
	{
		const FLinearColor& Pixel = Drawn[Index];
		const float Alpha = FMath::Clamp(Pixel.A, 0.f, 1.f);
		const float Unpremultiply = Alpha > UE_KINDA_SMALL_NUMBER ? 1.f / Alpha : 0.f;
		const FLinearColor Straight(Pixel.R * Unpremultiply, Pixel.G * Unpremultiply, Pixel.B * Unpremultiply, Alpha);
		OutPixels[Index] = Straight.GetClamped().ToFColor(/*bSRGB*/ true);
	}
	return true;
}

FString PrismTextureBaker::MakeTextureName(const UMaterialInterface& Material, int32 Size)
{
	FString Base = Material.GetName();
	for (const TCHAR* Prefix : { TEXT("MI_"), TEXT("M_") })
	{
		if (Base.StartsWith(Prefix, ESearchCase::CaseSensitive))
		{
			Base.RightChopInline(FCString::Strlen(Prefix));
			break;
		}
	}
	return FString::Printf(TEXT("T_%s_%d"), *Base, Size);
}

UTexture2D* PrismTextureBaker::CreateTexture(const TArray<FColor>& Pixels, int32 Size, const FString& Folder, const FString& Name, FString& OutError,
	TextureAddress Address)
{
	if (Size < 1 || Size > MaxSize || Pixels.Num() != Size * Size)
	{
		OutError = FString::Printf(TEXT("%d pixels do not make a %d x %d texture."), Pixels.Num(), Size, Size);
		return nullptr;
	}

	FString AssetName = Name;
	FString PackageName = Folder / AssetName;
	for (int32 Suffix = 2; FindPackage(nullptr, *PackageName) || FPackageName::DoesPackageExist(PackageName); ++Suffix)
	{
		AssetName = FString::Printf(TEXT("%s_%d"), *Name, Suffix);
		PackageName = Folder / AssetName;
	}
	FText Reason;
	if (!FPackageName::IsValidLongPackageName(PackageName, /*bIncludeReadOnlyRoots*/ false, &Reason))
	{
		OutError = FString::Printf(TEXT("%s: %s"), *PackageName, *Reason.ToString());
		return nullptr;
	}

	UPackage* Package = CreatePackage(*PackageName);
	UTexture2D* Texture = NewObject<UTexture2D>(Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
	Texture->Source.Init(Size, Size, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8*>(Pixels.GetData()));
	Texture->SRGB = true;
	Texture->LODGroup = TEXTUREGROUP_UI;
	Texture->MipGenSettings = TMGS_NoMipmaps;
	// Uncompressed: block compression smears grain one pixel wide.
	Texture->CompressionSettings = TC_EditorIcon;
	Texture->AddressX = Address;
	Texture->AddressY = Address;
	Texture->PostEditChange();

	FAssetRegistryModule::AssetCreated(Texture);
	Package->MarkPackageDirty();
	return Texture;
}

TArray<UTexture2D*> PrismTextureBaker::BakeToTextures(const TArray<UMaterialInterface*>& Materials, int32 Size)
{
	TArray<UTexture2D*> Created;
	TArray<FString> Failures;

	FScopedSlowTask Task(Materials.Num(), LOCTEXT("Baking", "Baking Prism textures"));
	Task.MakeDialogDelayed(0.5f, /*bShowCancelButton*/ true);
	for (UMaterialInterface* Material : Materials)
	{
		if (Task.ShouldCancel())
		{
			break;
		}
		Task.EnterProgressFrame(1.f, FText::FromString(GetNameSafe(Material)));

		FString Error;
		TArray<FColor> Pixels;
		UTexture2D* Texture = nullptr;
		if (BakePixels(Material, Size, Pixels, Error))
		{
			const FString Folder = FPackageName::GetLongPackagePath(Material->GetOutermost()->GetName());
			Texture = CreateTexture(Pixels, Size, Folder, MakeTextureName(*Material, Size), Error);
		}

		if (Texture)
		{
			Created.Add(Texture);
			UE_LOG(LogPrismUIEditor, Log, TEXT("[Bake] Material=%s Texture=%s Size=%d"), *GetPathNameSafe(Material), *Texture->GetPathName(), Size);
		}
		else
		{
			Failures.Add(FString::Printf(TEXT("%s: %s"), *GetNameSafe(Material), *Error));
			UE_LOG(LogPrismUIEditor, Warning, TEXT("[Bake] Material=%s Failed=%s"), *GetPathNameSafe(Material), *Error);
		}
	}

	const int32 Skipped = Materials.Num() - Created.Num() - Failures.Num();
	FText Message = FText::Format(LOCTEXT("BakeDone", "Prism bake: {0} new texture(s), not saved yet. {1} skipped, {2} failed."),
		Created.Num(), Skipped, Failures.Num());
	if (!Failures.IsEmpty())
	{
		Message = FText::Format(INVTEXT("{0}\n{1}"), Message, FText::FromString(FString::Join(Failures, TEXT("\n"))));
	}
	FNotificationInfo Info(Message);
	Info.ExpireDuration = Failures.IsEmpty() ? PrismTextureBakerPrivate::NotificationSeconds : PrismTextureBakerPrivate::FailureNotificationSeconds;
	Info.bUseSuccessFailIcons = true;
	if (const TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
	{
		Item->SetCompletionState(Failures.IsEmpty() ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
	}

	if (!Created.IsEmpty() && GEditor)
	{
		TArray<UObject*> Selection(Created);
		GEditor->SyncBrowserToObjects(Selection);
	}
	return Created;
}

void PrismTextureBaker::BakeGradientPixels(const FPrismPaint& Paint, int32 Size, TArray<FColor>& OutPixels)
{
	OutPixels.SetNumUninitialized(Size * Size);
	const FVector2f ShapeSize(Size, Size);
	for (int32 Y = 0; Y < Size; ++Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			// Each pixel takes the colour at its centre.
			OutPixels[Y * Size + X] = Paint.Evaluate(FVector2f(X + 0.5f, Y + 0.5f), ShapeSize).ToFColorSRGB();
		}
	}
}

UTexture2D* PrismTextureBaker::BakeGradientToTexture(const FPrismPaint& Paint, int32 Size, const FString& Folder, const FString& Name)
{
	using namespace PrismTextureBakerPrivate;
	FString Error;
	UTexture2D* Texture = nullptr;
	if (Size < 1 || Size > MaxSize)
	{
		Error = FString::Printf(TEXT("%d is not a size from 1 to %d."), Size, MaxSize);
	}
	else
	{
		TArray<FColor> Pixels;
		BakeGradientPixels(Paint, Size, Pixels);
		// Clamped: a repeating gradient would blend its two ends at the edges.
		Texture = CreateTexture(Pixels, Size, Folder, Name, Error, TA_Clamp);
	}

	FNotificationInfo Info(Texture
		? FText::Format(LOCTEXT("GradientBaked", "Baked the gradient into {0}, not saved yet."), FText::FromString(Texture->GetPathName()))
		: FText::Format(LOCTEXT("GradientBakeFailed", "Could not bake the gradient: {0}"), FText::FromString(Error)));
	Info.ExpireDuration = Texture ? NotificationSeconds : FailureNotificationSeconds;
	Info.bUseSuccessFailIcons = true;
	if (const TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
	{
		Item->SetCompletionState(Texture ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
	}
	if (!Texture)
	{
		UE_LOG(LogPrismUIEditor, Warning, TEXT("[BakeGradient] Folder=%s Name=%s Size=%d Failed=%s"), *Folder, *Name, Size, *Error);
		return nullptr;
	}
	UE_LOG(LogPrismUIEditor, Log, TEXT("[BakeGradient] Texture=%s Size=%d"), *Texture->GetPathName(), Size);
	if (GEditor)
	{
		TArray<UObject*> Selection({ Texture });
		GEditor->SyncBrowserToObjects(Selection);
	}
	return Texture;
}

#undef LOCTEXT_NAMESPACE
