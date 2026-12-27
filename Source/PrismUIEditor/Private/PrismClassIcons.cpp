#include "PrismClassIcons.h"

#include "Brushes/SlateImageBrush.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Styling/SlateStyle.h"

namespace PrismClassIconsPrivate
{
	const FVector2f IconSize(16.f, 16.f);
	const FVector2f ThumbnailSize(64.f, 64.f);
}

void PrismClassIcons::Add(FSlateStyleSet& Style, const FString& Folder)
{
	using namespace PrismClassIconsPrivate;
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Folder / TEXT("Classes/*.svg")), /*Files*/ true, /*Directories*/ false);
	for (const FString& File : Files)
	{
		const FString Class = TEXT("Prism") + FPaths::GetBaseFilename(File);
		Style.Set(FName(TEXT("ClassIcon.") + Class), new FSlateVectorImageBrush(Folder / TEXT("Classes") / File, IconSize));
		const FString Large = Folder / TEXT("Thumbnails") / File;
		Style.Set(FName(TEXT("ClassThumbnail.") + Class), new FSlateVectorImageBrush(FPaths::FileExists(Large) ? Large : Folder / TEXT("Classes") / File, ThumbnailSize));
	}
}
