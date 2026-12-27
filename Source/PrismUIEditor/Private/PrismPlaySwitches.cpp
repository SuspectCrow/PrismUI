#include "PrismPlaySwitches.h"

#include "Editor.h"
#include "HAL/IConsoleManager.h"

void FPrismPlaySwitches::Bind()
{
	StartHandle = FEditorDelegates::PreBeginPIE.AddRaw(this, &FPrismPlaySwitches::HandlePlayStarting);
	EndHandle = FEditorDelegates::EndPIE.AddRaw(this, &FPrismPlaySwitches::HandlePlayEnded);
}

void FPrismPlaySwitches::Unbind()
{
	FEditorDelegates::PreBeginPIE.Remove(StartHandle);
	FEditorDelegates::EndPIE.Remove(EndHandle);
}

void FPrismPlaySwitches::HandlePlayStarting(const bool bIsSimulating)
{
	SavedSwitches.Reset();
	for (const TCHAR* Name : { TEXT("Prism.ReducedMotion"), TEXT("Prism.TextScale") })
	{
		if (const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			SavedSwitches.Add({ Name, Variable->GetString() });
		}
	}
}

void FPrismPlaySwitches::HandlePlayEnded(const bool bIsSimulating)
{
	for (const FSavedSwitch& Saved : SavedSwitches)
	{
		IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Saved.Name);
		if (Variable && Variable->GetString() != Saved.Value)
		{
			// Whatever set it while playing, the console included, does not stand in the way.
			Variable->SetWithCurrentPriority(*Saved.Value);
		}
	}
	SavedSwitches.Reset();
}
