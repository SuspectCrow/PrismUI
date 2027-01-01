#include "PrismUIModule.h"

#include "Core/PrismThemeAssets.h"
#include "Debug/PrismDebugOverlay.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "Modules/ModuleManager.h"
#include "Rendering/PrismGradientRamp.h"
#include "Slate/SPrismTextShadow.h"

DEFINE_LOG_CATEGORY(LogPrismUI);

namespace PrismUIModulePrivate
{
	/** Only where something is drawn: a dedicated server or a cook never paints a text. */
	void LoadTextMaterials()
	{
		if (FApp::CanEverRender())
		{
			PrismTextShadow::LoadMaterials();
			PrismGradientRamp::LoadMaterial();
		}
	}

	/**
	 * The newer of the engine's two blur filters keeps the alpha of the picture behind, and round corners are blended with that
	 * alpha. In a packaged game the 3D scene has none, so a background blur with round corners is not drawn there (UE 5.8); the
	 * editor does not show it. A value in a project's DefaultEngine.ini, [ConsoleVariables], comes before this one.
	 */
	void UseBlurFilterThatKeepsRoundCorners()
	{
		if (IConsoleVariable* DualKawase = IConsoleManager::Get().FindConsoleVariable(TEXT("UI.SlatePostBlurUseDualKawaseFilter")))
		{
			DualKawase->Set(0, ECVF_SetByProjectSetting);
		}
	}
}

void FPrismUIModule::StartupModule()
{
	PrismUIModulePrivate::UseBlurFilterThatKeepsRoundCorners();

#if !UE_BUILD_SHIPPING
	PrismDebugOverlay::Startup();
#endif

	// The text materials are loaded once the engine can load assets, so the first soft shadow or gradient does not wait.
	if (GIsRunning)
	{
		PrismUIModulePrivate::LoadTextMaterials();
	}
	else
	{
		PostEngineInitHandle = FCoreDelegates::GetOnPostEngineInit().AddStatic(&PrismUIModulePrivate::LoadTextMaterials);
	}
}

void FPrismUIModule::ShutdownModule()
{
#if !UE_BUILD_SHIPPING
	PrismDebugOverlay::Shutdown();
#endif
	FCoreDelegates::GetOnPostEngineInit().Remove(PostEngineInitHandle);
	PrismTextShadow::ReleaseMaterials();
	PrismGradientRamp::ReleaseMaterial();
	// Streamable handles would otherwise outlive the module that owns the map they sit in.
	FPrismThemeAssets::ReleaseAll();
}

IMPLEMENT_MODULE(FPrismUIModule, PrismUI)
