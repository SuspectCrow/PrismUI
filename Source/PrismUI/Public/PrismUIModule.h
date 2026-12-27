#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

PRISMUI_API DECLARE_LOG_CATEGORY_EXTERN(LogPrismUI, Log, All);

/**
 * Runtime module of the Prism UI design system. Themes live in UPrismThemeSubsystem; the module maps the plugin's
 * shaders and loads the text shadow materials once the engine has started.
 */
class FPrismUIModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	FDelegateHandle PostEngineInitHandle;
};
