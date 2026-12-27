#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ShaderCore.h"

/**
 * Prism UI's own shaders. The engine collects global shaders before most modules load, so they live in a module of their
 * own that loads at PostConfigInit; everything else of Prism UI needs the engine and loads later.
 */
class FPrismUIShadersModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// Unreal maps only the project's own Shaders folder by itself. The materials include their files by this path too.
		const TCHAR* const ShaderDirectory = TEXT("/Plugin/PrismUI");
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("PrismUI"));
		if (Plugin.IsValid() && !AllShaderSourceDirectoryMappings().Contains(ShaderDirectory))
		{
			AddShaderSourceDirectoryMapping(ShaderDirectory, FPaths::Combine(Plugin->GetBaseDir(), TEXT("Shaders")));
		}
	}
};

IMPLEMENT_MODULE(FPrismUIShadersModule, PrismUIShaders)
