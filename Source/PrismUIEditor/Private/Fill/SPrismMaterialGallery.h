#pragma once

#include "AssetRegistry/AssetData.h"
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FAssetThumbnail;
class FPrismFillEdit;
class SWrapBox;
struct FStreamableHandle;

/** The materials a fill can be drawn with, as pictures: Prism's noises and the project's own of the User Interface domain. */
class SPrismMaterialGallery : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismMaterialGallery) {}
		/** Goes to the settings of the material the fill has. */
		SLATE_EVENT(FSimpleDelegate, OnEdit)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismFillEdit>& InFill);
	/** Leaves the materials whose name has every word of the text. */
	void Search(const FString& Text);
	/** What is shown: Prism's first. */
	TArray<FAssetData> GetShown() const;
	void Choose(const FAssetData& Asset);

private:
	struct FEntry
	{
		FAssetData Asset;
		FText Name;
		TSharedPtr<FAssetThumbnail> Thumbnail;
		/** Kept while it is searched: a picture is drawn once. */
		TSharedPtr<SWidget> Tile;
	};
	struct FGroup
	{
		TArray<FEntry> Entries;
		TSharedPtr<SWrapBox> Box;
		TArray<FAssetData> Shown;
	};

	void AddGroup(FGroup& Group, const TArray<FAssetData>& Assets, bool bPrism);
	/** A picture is drawn from the material itself: until it is loaded there is only what was saved with it, if anything. */
	void LoadAll();
	void Show(FGroup& Group, const TArray<FString>& Words);
	/** Below the pictures while the fill has a material. */
	TSharedRef<SWidget> MakeFooter(const FSimpleDelegate& OnEdit) const;
	TSharedRef<SWidget> MakeTile(const FEntry& Entry);

	TSharedPtr<FPrismFillEdit> Fill;
	TSharedPtr<FStreamableHandle> Loading;
	FGroup Prism;
	FGroup Project;
};
