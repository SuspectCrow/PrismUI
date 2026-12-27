#include "PrismEdgeFade.h"

#include "CommonRenderResources.h"
#include "GlobalShader.h"
#include "PipelineStateCache.h"
#include "RenderGraphUtils.h"
#include "Rendering/DrawElements.h"
#include "Rendering/RenderingCommon.h"
#include "RenderingThread.h"
#include "RHIStaticStates.h"
#include "ShaderParameterStruct.h"

BEGIN_SHADER_PARAMETER_STRUCT(FPrismEdgeFadeParameters, )
	SHADER_PARAMETER(FMatrix44f, Projection)
	SHADER_PARAMETER(FVector4f, OuterEdge)
	SHADER_PARAMETER(FVector4f, InnerEdge)
	SHADER_PARAMETER(float, Strength)
	SHADER_PARAMETER_RDG_TEXTURE(Texture2D, BehindTexture)
	SHADER_PARAMETER_RDG_TEXTURE(Texture2D, CurrentTexture)
	SHADER_PARAMETER(FIntPoint, BehindOrigin)
	SHADER_PARAMETER(FIntPoint, CurrentOrigin)
	SHADER_PARAMETER(FIntPoint, BehindSize)
	RENDER_TARGET_BINDING_SLOTS()
END_SHADER_PARAMETER_STRUCT()

class FPrismEdgeFadeVS : public FGlobalShader
{
	DECLARE_GLOBAL_SHADER(FPrismEdgeFadeVS);
	SHADER_USE_PARAMETER_STRUCT(FPrismEdgeFadeVS, FGlobalShader);
	using FParameters = FPrismEdgeFadeParameters;
};

class FPrismEdgeFadePS : public FGlobalShader
{
	DECLARE_GLOBAL_SHADER(FPrismEdgeFadePS);
	SHADER_USE_PARAMETER_STRUCT(FPrismEdgeFadePS, FGlobalShader);
	using FParameters = FPrismEdgeFadeParameters;
};

IMPLEMENT_GLOBAL_SHADER(FPrismEdgeFadeVS, "/Plugin/PrismUI/Private/PrismEdgeFade.usf", "MainVS", SF_Vertex);
IMPLEMENT_GLOBAL_SHADER(FPrismEdgeFadePS, "/Plugin/PrismUI/Private/PrismEdgeFade.usf", "MainPS", SF_Pixel);

namespace PrismEdgeFadePrivate
{
	/** Where a point of the window lands in the target, in pixels: the way Slate's own vertices go. */
	FVector2f ToTarget(const FMatrix44f& Projection, FIntPoint Extent, FVector2f Point)
	{
		const FVector4f Clip = Projection.TransformFVector4(FVector4f(Point.X, Point.Y, 0.f, 1.f));
		return FVector2f((Clip.X / Clip.W * 0.5f + 0.5f) * Extent.X, (0.5f - Clip.Y / Clip.W * 0.5f) * Extent.Y);
	}

	/** The target's pixels a strip can touch. Empty when it is out of the target or clipped away. */
	FIntRect GetPixels(const FPrismEdgeFade::FStrip& Strip, const FMatrix44f& Projection, FIntPoint Extent)
	{
		FBox2f Bounds(ForceInit);
		for (const FVector2f& Corner : { Strip.OuterStart, Strip.OuterEnd, Strip.InnerStart, Strip.InnerEnd })
		{
			Bounds += ToTarget(Projection, Extent, Corner);
		}
		FBox2f Clip(ForceInit);
		Clip += ToTarget(Projection, Extent, FVector2f(Strip.Clip.Left, Strip.Clip.Top));
		Clip += ToTarget(Projection, Extent, FVector2f(Strip.Clip.Right, Strip.Clip.Bottom));

		FIntRect Pixels(FMath::FloorToInt32(Bounds.Min.X), FMath::FloorToInt32(Bounds.Min.Y), FMath::CeilToInt32(Bounds.Max.X), FMath::CeilToInt32(Bounds.Max.Y));
		Pixels.Clip(FIntRect(FMath::RoundToInt32(Clip.Min.X), FMath::RoundToInt32(Clip.Min.Y), FMath::RoundToInt32(Clip.Max.X), FMath::RoundToInt32(Clip.Max.Y)));
		Pixels.Clip(FIntRect(FIntPoint::ZeroValue, Extent));
		return Pixels;
	}

	FRDGTexture* CopyPixels(FRDGBuilder& GraphBuilder, FRDGTexture* Target, const FIntRect& Pixels, const TCHAR* Name)
	{
		// The same format, sRGB or not, so what is read is what was written.
		const ETextureCreateFlags Flags = ETextureCreateFlags::ShaderResource | (Target->Desc.Flags & ETextureCreateFlags::SRGB);
		FRDGTexture* Result = GraphBuilder.CreateTexture(FRDGTextureDesc::Create2D(Pixels.Size(), Target->Desc.Format, FClearValueBinding::None, Flags), Name);
		AddCopyTexturePass(GraphBuilder, Target, Result, Pixels.Min, FIntPoint::ZeroValue, Pixels.Size());
		return Result;
	}

	/** Slate hands the render thread a bare pointer, so a drawer goes only after every frame that was sent before it. */
	template <typename DrawerType, typename... ArgTypes>
	TSharedPtr<DrawerType, ESPMode::ThreadSafe> MakeDrawer(ArgTypes&&... Args)
	{
		return TSharedPtr<DrawerType, ESPMode::ThreadSafe>(new DrawerType(Forward<ArgTypes>(Args)...), [](DrawerType* Drawer)
		{
			ENQUEUE_RENDER_COMMAND(DeletePrismEdgeFadeDrawer)([Drawer](FRHICommandListImmediate&) { delete Drawer; });
		});
	}
}

struct FPrismEdgeFade::FCopy
{
	/** The frame the copy belongs to. It is worth nothing in another one. */
	const FRDGBuilder* Builder = nullptr;
	const FRDGTexture* Target = nullptr;
	FRDGTexture* Texture = nullptr;
	FIntRect Pixels;
};

class FPrismEdgeFade::FBehind : public ICustomSlateElement
{
public:
	FBehind(const FStrip& InStrip, const TSharedRef<FCopy, ESPMode::ThreadSafe>& InCopy)
		: Strip(InStrip)
		, Copy(InCopy)
	{
	}

	using ICustomSlateElement::Draw_RenderThread;
	virtual void Draw_RenderThread(FRDGBuilder& GraphBuilder, const FDrawPassInputs& Inputs) override
	{
		*Copy = FCopy();
		const FIntRect Pixels = PrismEdgeFadePrivate::GetPixels(Strip, Inputs.ElementsMatrix, Inputs.OutputTexture->Desc.Extent);
		if (Pixels.Area() > 0)
		{
			Copy->Builder = &GraphBuilder;
			Copy->Target = Inputs.OutputTexture;
			Copy->Pixels = Pixels;
			Copy->Texture = PrismEdgeFadePrivate::CopyPixels(GraphBuilder, Inputs.OutputTexture, Pixels, TEXT("PrismEdgeFade.Behind"));
		}
	}

private:
	const FStrip Strip;
	const TSharedRef<FCopy, ESPMode::ThreadSafe> Copy;
};

class FPrismEdgeFade::FOver : public ICustomSlateElement
{
public:
	FOver(const FStrip& InStrip, const TSharedRef<FCopy, ESPMode::ThreadSafe>& InCopy)
		: Strip(InStrip)
		, Copy(InCopy)
	{
	}

	using ICustomSlateElement::Draw_RenderThread;
	virtual void Draw_RenderThread(FRDGBuilder& GraphBuilder, const FDrawPassInputs& Inputs) override
	{
		const FCopy Kept = *Copy;
		*Copy = FCopy();
		const FIntPoint Extent = Inputs.OutputTexture->Desc.Extent;
		const FIntRect Pixels = PrismEdgeFadePrivate::GetPixels(Strip, Inputs.ElementsMatrix, Extent);
		if (Kept.Builder != &GraphBuilder || Kept.Target != Inputs.OutputTexture || Pixels.Area() <= 0)
		{
			return;
		}

		FPrismEdgeFadeParameters* Parameters = GraphBuilder.AllocParameters<FPrismEdgeFadeParameters>();
		Parameters->Projection = Inputs.ElementsMatrix;
		Parameters->OuterEdge = FVector4f(Strip.OuterStart, Strip.OuterEnd);
		Parameters->InnerEdge = FVector4f(Strip.InnerStart, Strip.InnerEnd);
		Parameters->Strength = Strip.Strength;
		Parameters->BehindTexture = Kept.Texture;
		Parameters->BehindOrigin = Kept.Pixels.Min;
		Parameters->BehindSize = Kept.Pixels.Size();
		Parameters->CurrentTexture = PrismEdgeFadePrivate::CopyPixels(GraphBuilder, Inputs.OutputTexture, Pixels, TEXT("PrismEdgeFade.Current"));
		Parameters->CurrentOrigin = Pixels.Min;
		Parameters->RenderTargets[0] = FRenderTargetBinding(Inputs.OutputTexture, ERenderTargetLoadAction::ELoad);

		const FGlobalShaderMap* ShaderMap = GetGlobalShaderMap(GMaxRHIFeatureLevel);
		const TShaderMapRef<FPrismEdgeFadeVS> VertexShader(ShaderMap);
		const TShaderMapRef<FPrismEdgeFadePS> PixelShader(ShaderMap);
		GraphBuilder.AddPass(RDG_EVENT_NAME("PrismEdgeFade"), Parameters, ERDGPassFlags::Raster,
			[Parameters, VertexShader, PixelShader, Extent, Pixels](FRDGAsyncTask, FRHICommandList& RHICmdList)
			{
				RHICmdList.SetViewport(0.f, 0.f, 0.f, Extent.X, Extent.Y, 1.f);
				RHICmdList.SetScissorRect(true, Pixels.Min.X, Pixels.Min.Y, Pixels.Max.X, Pixels.Max.Y);

				FGraphicsPipelineStateInitializer PipelineState;
				RHICmdList.ApplyCachedRenderTargets(PipelineState);
				// The shader mixes the two itself.
				PipelineState.BlendState = TStaticBlendState<>::GetRHI();
				PipelineState.RasterizerState = TStaticRasterizerState<FM_Solid, CM_None>::GetRHI();
				PipelineState.DepthStencilState = TStaticDepthStencilState<false, CF_Always>::GetRHI();
				PipelineState.BoundShaderState.VertexDeclarationRHI = GEmptyVertexDeclaration.VertexDeclarationRHI;
				PipelineState.BoundShaderState.VertexShaderRHI = VertexShader.GetVertexShader();
				PipelineState.BoundShaderState.PixelShaderRHI = PixelShader.GetPixelShader();
				PipelineState.PrimitiveType = PT_TriangleStrip;
				SetGraphicsPipelineState(RHICmdList, PipelineState, 0);
				SetShaderParameters(RHICmdList, VertexShader, VertexShader.GetVertexShader(), *Parameters);
				SetShaderParameters(RHICmdList, PixelShader, PixelShader.GetPixelShader(), *Parameters);
				RHICmdList.DrawPrimitive(0, 2, 1);
				RHICmdList.SetScissorRect(false, 0.f, 0.f, 0.f, 0.f);
			});
	}

private:
	const FStrip Strip;
	const TSharedRef<FCopy, ESPMode::ThreadSafe> Copy;
};

FPrismEdgeFade::FPrismEdgeFade()
	: Copy(MakeShared<FCopy, ESPMode::ThreadSafe>())
{
}

void FPrismEdgeFade::PaintBehind(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FStrip& Strip)
{
	// A new one for every paint: the render thread may still be drawing the last one.
	Behind = PrismEdgeFadePrivate::MakeDrawer<FBehind>(Strip, Copy.ToSharedRef());
	FSlateDrawElement::MakeCustom(OutDrawElements, LayerId, Behind);
}

void FPrismEdgeFade::PaintOver(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FStrip& Strip)
{
	Over = PrismEdgeFadePrivate::MakeDrawer<FOver>(Strip, Copy.ToSharedRef());
	FSlateDrawElement::MakeCustom(OutDrawElements, LayerId, Over);
}
