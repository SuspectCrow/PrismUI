#include "Agent/PrismAgentReferenceCommandlet.h"

#include "Agent/PrismAgentReference.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "PrismUIModule.h"

int32 UPrismAgentReferenceCommandlet::Main(const FString& Params)
{
	const FString Folder = PrismAgentReference::GetFolder();
	const TMap<FString, FString> Pages = PrismAgentReference::Build();
	const TArray<FString> Stale = PrismAgentReference::FindStale(Pages);
	int32 Failed = 0;
	for (const FString& Path : Stale)
	{
		const FString* Text = Pages.Find(Path);
		const bool bDone = Text ? FFileHelper::SaveStringToFile(*Text, *(Folder / Path), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
			: IFileManager::Get().Delete(*(Folder / Path));
		Failed += bDone ? 0 : 1;
	}
	UE_LOG(LogPrismUI, Display, TEXT("[AgentReference] Pages=%d Changed=%d Failed=%d Folder=%s"), Pages.Num(), Stale.Num() - Failed, Failed, *Folder);
	return Failed == 0 ? 0 : 1;
}
