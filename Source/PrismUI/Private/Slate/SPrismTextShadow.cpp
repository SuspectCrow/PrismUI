#include "Slate/SPrismTextShadow.h"

#include "Algo/Compare.h"
#include "Core/PrismStats.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Interfaces/ISlate3DRenderer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "PrismUIModule.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateDrawBuffer.h"
#include "Rendering/SlateRenderer.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"
#include "TextureResource.h"
#include "UObject/Package.h"
#include "Widgets/SVirtualWindow.h"

namespace PrismTextShadowPrivate
{
	/** The mask material's parameters: its texture, and 1 to draw the inverse (an inner shadow's outside). */
	const FName MaskParameter(TEXT("Mask"));
	const FName InvertParameter(TEXT("Invert"));

	/** The inner shadow material's parameters: the texture of the inner shadows, the mapping to it, and on/off. */
	const FName InnerShadowsParameter(TEXT("Shadows"));
	const FName InnerOriginParameter(TEXT("Origin"));
	const FName InnerPerPixelParameter(TEXT("PerPixel"));
	const FName InnerVisibleParameter(TEXT("Visible"));

	/** A value this small counts as none: the shadow needs no mask for it. */
	float ZeroIfTiny(float Value)
	{
		return Value > UE_KINDA_SMALL_NUMBER ? Value : 0.f;
	}

	/**
	 * Slate's blur settings for a standard deviation in pixels, worked out as Background Blur and Slate's own post
	 * process work them out: large blurs run on a smaller copy, which costs less and looks the same.
	 */
	void MakeBlurParameters(float Sigma, const FIntPoint& Size, FVector4f& OutParameters, int32& OutDownsample)
	{
		constexpr float MinStrength = 0.5f;
		constexpr float StrengthToKernelSize = 3.f;
		constexpr int32 Downsample2Threshold = 9;
		constexpr int32 Downsample3Threshold = 64;
		constexpr int32 Downsample4Threshold = 96;
		constexpr int32 MinKernelSize = 3;
		constexpr int32 MaxKernelSize = 255;

		float Strength = FMath::Max(MinStrength, Sigma);
		int32 KernelSize = FMath::RoundToInt32(Strength * StrengthToKernelSize);
		OutDownsample = 0;
		if (KernelSize > Downsample2Threshold)
		{
			OutDownsample = KernelSize >= Downsample3Threshold ? (KernelSize >= Downsample4Threshold ? 4 : 3) : 2;
			KernelSize /= OutDownsample;
		}
		if (KernelSize % 2 == 0)
		{
			++KernelSize;
		}
		KernelSize = FMath::Clamp(KernelSize, MinKernelSize, MaxKernelSize);

		FIntPoint Target = Size;
		if (OutDownsample > 0)
		{
			Target = FIntPoint(FMath::DivideAndRoundUp(Size.X, OutDownsample), FMath::DivideAndRoundUp(Size.Y, OutDownsample));
			Strength /= OutDownsample;
		}
		OutParameters = FVector4f(static_cast<float>(KernelSize), Strength, static_cast<float>(Target.X), static_cast<float>(Target.Y));
	}
}

void SPrismTextShadow::Construct(const FArguments& InArgs)
{
	// White letters: each shadow tints them with its colour. The engine's own shadow is never drawn here
	// (transparent), but its offset moves the letters, so the owner sets the text's offset on this block too.
	STextBlock::Construct(STextBlock::FArguments()
		.SimpleTextMode(InArgs._SimpleTextMode)
		.ColorAndOpacity(FSlateColor(FLinearColor::White))
		.ShadowOffset(FVector2D::ZeroVector)
		.ShadowColorAndOpacity(FLinearColor::Transparent));
	SetVisibility(EVisibility::HitTestInvisible);
#if WITH_ACCESSIBILITY
	SetAccessibleBehavior(EAccessibleBehavior::NotAccessible);
	SetCanChildrenBeAccessible(false);
#endif
}

SPrismTextShadow::~SPrismTextShadow()
{
	// The render thread may still be drawing a mask with it.
	if (MaskRenderer)
	{
		BeginCleanup(MaskRenderer);
		MaskRenderer = nullptr;
	}
}

void SPrismTextShadow::SetShadows(TConstArrayView<FPrismResolvedTextShadow> InShadows)
{
	using namespace PrismTextShadowPrivate;
	if (Algo::Compare(Shadows, InShadows))
	{
		return;
	}
	Shadows.Reset(InShadows.Num());
	Shadows.Append(InShadows.GetData(), InShadows.Num());

	// One mask per kind and shape. A mask still in use is kept with its texture; the others' textures are kept aside.
	TArray<FMask> OldMasks = MoveTemp(Masks);
	Masks.Reset();
	Passes.Reset(Shadows.Num());
	InnerPasses.Reset();
	TArray<float, TInlineAllocator<4>> ExtraMargins;
	// The first shadow is on top, so it is painted last.
	for (int32 Index = Shadows.Num() - 1; Index >= 0; --Index)
	{
		FPrismResolvedTextShadow Shadow = Shadows[Index];
		Shadow.Blur = ZeroIfTiny(FMath::Clamp(Shadow.Blur, 0.f, PrismTextShadow::MaxBlur));
		Shadow.Spread = ZeroIfTiny(FMath::Clamp(Shadow.Spread, 0.f, PrismTextShadow::MaxSpread));
		Shadow.Length = ZeroIfTiny(FMath::Clamp(Shadow.Length, 0.f, PrismTextShadow::MaxLength));
		Shadow.Fade = FMath::Clamp(Shadow.Fade, 0.f, 1.f);
		const bool bInner = Shadow.Type == EPrismTextShadowType::Inner;

		int32 MaskIndex = INDEX_NONE;
		if (Shadow.Type != EPrismTextShadowType::Drop || Shadow.Blur > 0.f || Shadow.Spread > 0.f)
		{
			FPrismResolvedTextShadow Shape = Shadow;
			Shape.Offset = FVector2f::ZeroVector;
			Shape.Color = FLinearColor::Transparent;
			const auto SameShape = [&Shape](const FMask& Mask) { return Mask.Shape == Shape; };
			MaskIndex = Masks.IndexOfByPredicate(SameShape);
			if (MaskIndex == INDEX_NONE)
			{
				const int32 OldIndex = OldMasks.IndexOfByPredicate(SameShape);
				MaskIndex = Masks.Add(OldIndex != INDEX_NONE ? MoveTemp(OldMasks[OldIndex]) : FMask());
				if (OldIndex != INDEX_NONE)
				{
					OldMasks.RemoveAtSwap(OldIndex, EAllowShrinking::No);
				}
				Masks[MaskIndex].Shape = Shape;
				ExtraMargins.Add(0.f);
			}
			if (bInner)
			{
				// The mask must cover the whole texture of the inner shadows wherever the offset moves it.
				ExtraMargins[MaskIndex] = FMath::Max(ExtraMargins[MaskIndex], Shadow.Offset.GetAbsMax());
			}
		}
		(bInner ? InnerPasses : Passes).Add({ Shadow, MaskIndex });
	}

	// Textures of masks no shadow uses any more go aside, and new masks take them first.
	for (FMask& Old : OldMasks)
	{
		if (Old.Resources.Texture && SpareMasks.Num() < PrismTextShadow::MaxSpareMasks)
		{
			SpareMasks.Add(MoveTemp(Old.Resources));
		}
	}
	for (int32 Index = 0; Index < Masks.Num(); ++Index)
	{
		FMask& Mask = Masks[Index];
		if (!Mask.Resources.Texture && SpareMasks.Num() > 0)
		{
			Mask.Resources = SpareMasks.Pop(EAllowShrinking::No);
			Mask.bReady = false;
		}
		if (Mask.ExtraMargin != ExtraMargins[Index])
		{
			Mask.ExtraMargin = ExtraMargins[Index];
			Mask.bReady = false;
		}
	}

	// What drawing a mask needs is made here, not while painting: making objects in the middle of a paint can stall it.
	if (Masks.Num() > 0 && !MaskRenderer && FApp::CanEverRender())
	{
		MaskRenderer = new FWidgetRenderer(/*bUseGammaCorrection*/ false, /*bInClearTarget*/ true);
	}
	if (InnerPasses.Num() > 0)
	{
		EnsureInnerResources();
	}
	++Inner.Revision;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SPrismTextShadow::EnsureInnerResources()
{
	using namespace PrismTextShadowPrivate;
	UMaterialInterface* InnerMaterial = PrismTextShadow::GetInnerMaterial();
	if (!InnerMaterial)
	{
		ReportMaskProblem(EMaskProblem::NoMaterial, FIntPoint::ZeroValue);
		return;
	}
	if (!Inner.Material)
	{
		// Visible stays 0 until the texture holds the shadows, so the letters never show an empty or stale one.
		Inner.Material = UMaterialInstanceDynamic::Create(InnerMaterial, GetTransientPackage());
		Inner.Material->SetScalarParameterValue(InnerVisibleParameter, 0.f);
	}
	if (!Inner.Texture && FApp::CanEverRender())
	{
		Inner.Texture = MakeTexture(FIntPoint(PrismTextShadow::MaskSizeStep), PF_FloatRGBA);
		Inner.Material->SetTextureParameterValue(InnerShadowsParameter, Inner.Texture);
	}
}

void SPrismTextShadow::InvalidateMasks()
{
	++LayoutRevision;
	Invalidate(EInvalidateWidgetReason::Paint);
}

bool SPrismTextShadow::GetPass(int32 Index, FPrismResolvedTextShadow& OutPass) const
{
	if (!Passes.IsValidIndex(Index))
	{
		return false;
	}
	OutPass = Passes[Index].Shadow;
	return true;
}

FIntPoint SPrismTextShadow::GetMaskTextureSize(int32 MaskIndex) const
{
	const UTextureRenderTarget2D* Texture = Masks.IsValidIndex(MaskIndex) ? Masks[MaskIndex].Resources.Texture.Get() : nullptr;
	return Texture ? FIntPoint(Texture->SizeX, Texture->SizeY) : FIntPoint::ZeroValue;
}

UMaterialInstanceDynamic* SPrismTextShadow::GetInnerShadowMaterial() const
{
	return Inner.Material;
}

const UTextureRenderTarget2D* SPrismTextShadow::GetMaskTexture(int32 MaskIndex) const
{
	return Masks.IsValidIndex(MaskIndex) ? Masks[MaskIndex].Resources.Texture.Get() : nullptr;
}

bool SPrismTextShadow::IsMaskCurrent(const FMask& Mask, const FGeometry& AllottedGeometry, float Resolution) const
{
	constexpr float SizeTolerance = 0.01f;
	const FMaskKey& Key = Mask.Key;
	const FText& Text = GetText();
	return Mask.bReady
		&& Key.Scale == AllottedGeometry.Scale
		&& Key.Resolution == Resolution
		&& Key.LocalSize.Equals(AllottedGeometry.GetLocalSize(), SizeTolerance)
		&& Key.LayoutRevision == LayoutRevision
		&& (Key.Text.IdenticalTo(Text) || Key.Text.IsDisplayStringEqualTo(Text))
		&& Key.Font.IsIdenticalTo(GetFontRef())
		&& Key.Transform == GetTransformPolicyImpl()
		&& Key.EngineShadowOffset == GetShadowOffset()
		&& Key.Margin == GetMargin();
}

UTextureRenderTarget2D* SPrismTextShadow::MakeTexture(const FIntPoint& Size, EPixelFormat Format)
{
	const FIntPoint Wanted(FMath::DivideAndRoundUp(Size.X, PrismTextShadow::MaskSizeStep) * PrismTextShadow::MaskSizeStep,
		FMath::DivideAndRoundUp(Size.Y, PrismTextShadow::MaskSizeStep) * PrismTextShadow::MaskSizeStep);
	UTextureRenderTarget2D* Texture = NewObject<UTextureRenderTarget2D>(GetTransientPackage(), NAME_None, RF_Transient);
	Texture->ClearColor = FLinearColor::Transparent;
	Texture->Filter = TF_Bilinear;
	Texture->AddressX = TA_Clamp;
	Texture->AddressY = TA_Clamp;
	Texture->InitCustomFormat(Wanted.X, Wanted.Y, Format, /*bInForceLinearGamma*/ true);
	Texture->UpdateResourceImmediate(true);
	return Texture;
}

void SPrismTextShadow::FitTexture(UTextureRenderTarget2D& Texture, const FIntPoint& Size)
{
	// Rounded up, so a text that grows a little keeps its texture; made smaller only when it is much too large.
	const FIntPoint Wanted(FMath::DivideAndRoundUp(Size.X, PrismTextShadow::MaskSizeStep) * PrismTextShadow::MaskSizeStep,
		FMath::DivideAndRoundUp(Size.Y, PrismTextShadow::MaskSizeStep) * PrismTextShadow::MaskSizeStep);
	const bool bTooSmall = Texture.SizeX < Size.X || Texture.SizeY < Size.Y;
	const bool bTooLarge = Texture.SizeX > 2 * Wanted.X || Texture.SizeY > 2 * Wanted.Y;
	if (bTooSmall || bTooLarge)
	{
		Texture.ResizeTarget(Wanted.X, Wanted.Y);
	}
}

SPrismTextShadow::EMaskProblem SPrismTextShadow::EnsureMaskResources(FMask& Mask, const FIntPoint& Size) const
{
	using namespace PrismTextShadowPrivate;
	ISlate3DRenderer* Renderer = MaskRenderer ? MaskRenderer->GetSlateRenderer() : nullptr;
	if (!Renderer || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		return EMaskProblem::NoRenderer;
	}
	UMaterialInterface* MaskMaterial = PrismTextShadow::GetMaskMaterial();
	if (!MaskMaterial)
	{
		return EMaskProblem::NoMaterial;
	}
	if (!MaskWindow.IsValid())
	{
		MaskWindow = SNew(SVirtualWindow).Size(FVector2D(Size));
	}

	FMaskResources& Resources = Mask.Resources;
	if (!Resources.Texture)
	{
		// One channel is enough: the letters are white, so it holds their coverage, and the material reads it as opacity.
		Resources.Texture = MakeTexture(Size, PF_G8);
	}
	else
	{
		FitTexture(*Resources.Texture, Size);
	}
	if (!Resources.Material)
	{
		Resources.Material = UMaterialInstanceDynamic::Create(MaskMaterial, GetTransientPackage());
	}
	// Set every time: the texture and material may come from a mask of another kind.
	Resources.Material->SetTextureParameterValue(MaskParameter, Resources.Texture);
	Resources.Material->SetScalarParameterValue(InvertParameter, Mask.Shape.Type == EPrismTextShadowType::Inner ? 1.f : 0.f);
	if (Mask.Brush.GetResourceObject() != Resources.Material)
	{
		Mask.Brush.SetResourceObject(Resources.Material);
		Mask.Brush.DrawAs = ESlateBrushDrawType::Image;
	}
	return EMaskProblem::None;
}

void SPrismTextShadow::SubmitDraw(FSlateDrawBuffer& DrawBuffer, UTextureRenderTarget2D& Target) const
{
	ISlate3DRenderer& Renderer = *MaskRenderer->GetSlateRenderer();
	Renderer.DrawWindow_GameThread(DrawBuffer);
	const FRenderThreadUpdateContext Context =
	{
		&DrawBuffer,
		FApp::GetCurrentTime() - GStartTime,
		static_cast<float>(FApp::GetDeltaTime()),
		FPlatformTime::Seconds() - GStartTime,
		static_cast<float>(FApp::GetDeltaTime()),
		Target.GameThread_GetRenderTargetResource(),
		&Renderer,
		/*bClearTarget*/ true
	};
	FSlateApplication::Get().GetRenderer()->AddWidgetRendererUpdate(Context, /*bDeferredRenderTargetUpdate*/ false);
}

void SPrismTextShadow::DrawMask(FMask& Mask, const FPaintArgs& Args, const FGeometry& AllottedGeometry) const
{
	PRISM_SCOPE_CYCLE(STAT_PrismTextShadowMask, "PrismUI.TextShadowMaskDraw");
	INC_DWORD_STAT(STAT_PrismTextShadowMasks);
	const FVector2f LocalSize = AllottedGeometry.GetLocalSize();
	const float Scale = AllottedGeometry.Scale;
	const float PixelsPerUnit = Mask.PixelsPerUnit;
	UTextureRenderTarget2D& Texture = *Mask.Resources.Texture;
	const FIntPoint TextureSize(Texture.SizeX, Texture.SizeY);
	const FIntPoint Used(FMath::CeilToInt32(LocalSize.X * PixelsPerUnit) + Mask.MarginMin.X + Mask.MarginMax.X,
		FMath::CeilToInt32(LocalSize.Y * PixelsPerUnit) + Mask.MarginMin.Y + Mask.MarginMax.Y);

	ISlate3DRenderer& Renderer = *MaskRenderer->GetSlateRenderer();
	MaskWindow->Resize(FVector2D(TextureSize));
	FScopeLock ResourceLock(FSlateApplication::Get().GetRenderer()->GetResourceCriticalSection());
	ISlate3DRenderer::FScopedAcquireDrawBuffer ScopedDrawBuffer(Renderer);
	FSlateDrawBuffer& DrawBuffer = ScopedDrawBuffer.GetDrawBuffer();
	// A draw buffer does not initialise its offset; whoever draws with it sets it (the blur's rectangle is moved by it).
	DrawBuffer.ViewOffset = FVector2f::ZeroVector;
	FSlateWindowElementList& Elements = DrawBuffer.AddWindowElementList(MaskWindow.ToSharedRef());

	// The letters exactly as the text lays them out: the window's units are the text's at the widget's scale, so the
	// lines and glyphs are the same. A render transform then draws them at the mask's resolution, and the margin moves
	// them in. This block's colour is white, so the texture holds their coverage.
	const FGeometry WindowGeometry = FGeometry::MakeRoot(FVector2f(TextureSize) / Scale, FSlateLayoutTransform(Scale));
	const FSlateRenderTransform ToMaskResolution(PixelsPerUnit / Scale);
	const FSlateRect WindowRect(0.f, 0.f, static_cast<float>(TextureSize.X), static_cast<float>(TextureSize.Y));
	// A spread paints them again over a disc around their place, a long shadow along a line; together the copies are
	// the shadow's shape.
	const float SigmaPixels = PrismTextShadow::GetBlurSigma(Mask.Shape.Blur, PixelsPerUnit);
	if (Mask.Shape.Type == EPrismTextShadowType::Long)
	{
		PrismTextShadow::MakeLongOffsets(Mask.Shape.Length * PixelsPerUnit, Mask.Shape.Angle, Mask.Shape.Fade, SigmaPixels, CopyOffsets, CopyLevels);
	}
	else
	{
		PrismTextShadow::MakeSpreadOffsets(Mask.Shape.Spread * PixelsPerUnit, SigmaPixels, CopyOffsets);
		CopyLevels.Init(1.f, CopyOffsets.Num());
	}
	int32 LettersLayer = 0;
	for (int32 Index = 0; Index < CopyOffsets.Num(); ++Index)
	{
		const FVector2f Position = (FVector2f(Mask.MarginMin) + CopyOffsets[Index]) / Scale;
		const FGeometry LettersGeometry = WindowGeometry.MakeChild(LocalSize, FSlateLayoutTransform(Position), ToMaskResolution, FVector2f::ZeroVector);
		// Opaque grey: the copy painted last over a pixel sets it, so a long shadow keeps the level of its nearest copy.
		FWidgetStyle CopyStyle;
		const float Level = CopyLevels[Index];
		CopyStyle.BlendColorAndOpacityTint(FLinearColor(Level, Level, Level, 1.f));
		LettersLayer = FMath::Max(LettersLayer, STextBlock::OnPaint(Args, LettersGeometry, WindowRect, Elements, 0, CopyStyle, /*bParentEnabled*/ true));
	}

	// Then Slate's blur, in place, over the part in use.
	if (Mask.Shape.Blur > 0.f)
	{
		FVector4f BlurParameters;
		int32 Downsample = 0;
		PrismTextShadowPrivate::MakeBlurParameters(SigmaPixels, Used, BlurParameters, Downsample);
		FSlateDrawElement::MakePostProcessBlur(Elements, LettersLayer + 1, WindowGeometry.ToPaintGeometry(FVector2f(Used) / Scale, FSlateLayoutTransform()),
			BlurParameters, Downsample);
	}
	SubmitDraw(DrawBuffer, Texture);
}

void SPrismTextShadow::ReportMaskProblem(EMaskProblem Problem, const FIntPoint& Size) const
{
	if (bReportedMaskProblem || !FApp::CanEverRender())
	{
		return;
	}
	bReportedMaskProblem = true;
	const TCHAR* Result = TEXT("NoRenderer");
	const TCHAR* Consequence = TEXT("its soft shadows are drawn hard and its inner shadows are not drawn");
	switch (Problem)
	{
	case EMaskProblem::TooLarge:
		Result = TEXT("TooLarge");
		break;
	case EMaskProblem::NotGameThread:
		Result = TEXT("NotGameThread");
		break;
	case EMaskProblem::NoMaterial:
		Result = TEXT("NoMaterial");
		Consequence = TEXT("a shadow material of /PrismUI/Materials is missing (run Tools/Python/prism_create_text_materials.py), so its soft shadows are drawn hard and its inner shadows are not drawn");
		break;
	default:
		break;
	}
	UE_LOG(LogPrismUI, Warning, TEXT("[Text] ShadowMask Text=\"%s\" Size=%dx%d Result=%s: %s."),
		*GetText().ToString().Left(32), Size.X, Size.Y, Result, Consequence);
}

bool SPrismTextShadow::UpdateMask(FMask& Mask, const FPaintArgs& Args, const FGeometry& AllottedGeometry) const
{
	const float Scale = AllottedGeometry.Scale;
	const float Resolution = PrismTextShadow::GetMaskResolution(Mask.Shape.Blur, Scale, PrismTextShadow::GetResolutionSetting());
	if (IsMaskCurrent(Mask, AllottedGeometry, Resolution))
	{
		return true;
	}
	Mask.bReady = false;

	const FVector2f LocalSize = AllottedGeometry.GetLocalSize();
	if (LocalSize.X <= 0.f || LocalSize.Y <= 0.f || Scale <= 0.f)
	{
		return false;
	}
	const float PixelsPerUnit = Scale * Resolution;
	// An inner mask also covers the margin of the inner shadows' texture, which is in screen pixels.
	const bool bInner = Mask.Shape.Type == EPrismTextShadowType::Inner;
	const float ExtraUnits = Mask.ExtraMargin + (bInner ? static_cast<float>(PrismTextShadow::InnerMarginPixels) / Scale : 0.f);
	FIntPoint MarginMin;
	FIntPoint MarginMax;
	PrismTextShadow::GetMaskMargins(Mask.Shape, ExtraUnits, PixelsPerUnit, MarginMin, MarginMax);
	const FIntPoint Used(FMath::CeilToInt32(LocalSize.X * PixelsPerUnit) + MarginMin.X + MarginMax.X,
		FMath::CeilToInt32(LocalSize.Y * PixelsPerUnit) + MarginMin.Y + MarginMax.Y);
	// A mask is made of objects and drawn through the renderer, which only the game thread may do; a loading screen
	// paints on a thread of its own.
	EMaskProblem Problem = EMaskProblem::None;
	if (Used.GetMax() > PrismTextShadow::MaxMaskSize)
	{
		Problem = EMaskProblem::TooLarge;
	}
	else if (!IsInGameThread())
	{
		Problem = EMaskProblem::NotGameThread;
	}
	else
	{
		Problem = EnsureMaskResources(Mask, Used);
	}
	if (Problem != EMaskProblem::None)
	{
		ReportMaskProblem(Problem, Used);
		return false;
	}

	Mask.MarginMin = MarginMin;
	Mask.MarginMax = MarginMax;
	Mask.PixelsPerUnit = PixelsPerUnit;
	DrawMask(Mask, Args, AllottedGeometry);
	++NumMaskDraws;
	if (bInner)
	{
		++Inner.Revision;
	}

	FMaskKey& Key = Mask.Key;
	Key.LocalSize = LocalSize;
	Key.Scale = Scale;
	Key.Resolution = Resolution;
	Key.Text = FTextSnapshot(GetText());
	Key.Font = GetFontRef();
	Key.Transform = GetTransformPolicyImpl();
	Key.EngineShadowOffset = GetShadowOffset();
	Key.Margin = GetMargin();
	Key.LayoutRevision = LayoutRevision;
	Mask.bReady = true;
	return true;
}

void SPrismTextShadow::UpdateInnerShadows(const FPaintArgs& Args, const FGeometry& AllottedGeometry) const
{
	// Materials and textures change on the game thread only; a loading screen paints on its own and keeps what was drawn.
	if (!Inner.Material || !Inner.Texture || !IsInGameThread())
	{
		return;
	}
	bool bMasksReady = true;
	for (const FPass& Pass : InnerPasses)
	{
		bMasksReady &= UpdateMask(Masks[Pass.MaskIndex], Args, AllottedGeometry);
	}
	constexpr float SizeTolerance = 0.01f;
	const bool bChanged = Inner.DrawnRevision != Inner.Revision || Inner.Scale != AllottedGeometry.Scale
		|| !Inner.LocalSize.Equals(AllottedGeometry.GetLocalSize(), SizeTolerance);
	// A mask that cannot be drawn has been reported; the texture keeps what it last showed.
	if (bChanged && bMasksReady)
	{
		DrawInnerShadows(AllottedGeometry);
	}
	UpdateInnerMapping(AllottedGeometry);
}

void SPrismTextShadow::DrawInnerShadows(const FGeometry& AllottedGeometry) const
{
	using namespace PrismTextShadowPrivate;
	const float Scale = AllottedGeometry.Scale;
	const FVector2f LocalSize = AllottedGeometry.GetLocalSize();
	const int32 TextureMargin = PrismTextShadow::InnerMarginPixels;
	const FIntPoint Size(FMath::CeilToInt32(LocalSize.X * Scale) + 2 * TextureMargin, FMath::CeilToInt32(LocalSize.Y * Scale) + 2 * TextureMargin);
	// Drawn or not, this state has been dealt with: a text too large is not tried again on every paint.
	Inner.DrawnRevision = Inner.Revision;
	Inner.Scale = Scale;
	Inner.LocalSize = LocalSize;
	if (Size.GetMax() > PrismTextShadow::MaxMaskSize || LocalSize.X <= 0.f || LocalSize.Y <= 0.f || Scale <= 0.f)
	{
		ReportMaskProblem(EMaskProblem::TooLarge, Size);
		Inner.Material->SetScalarParameterValue(InnerVisibleParameter, 0.f);
		return;
	}
	FitTexture(*Inner.Texture, Size);
	const FIntPoint TextureSize(Inner.Texture->SizeX, Inner.Texture->SizeY);

	ISlate3DRenderer& Renderer = *MaskRenderer->GetSlateRenderer();
	MaskWindow->Resize(FVector2D(TextureSize));
	FScopeLock ResourceLock(FSlateApplication::Get().GetRenderer()->GetResourceCriticalSection());
	ISlate3DRenderer::FScopedAcquireDrawBuffer ScopedDrawBuffer(Renderer);
	FSlateDrawBuffer& DrawBuffer = ScopedDrawBuffer.GetDrawBuffer();
	DrawBuffer.ViewOffset = FVector2f::ZeroVector;
	FSlateWindowElementList& Elements = DrawBuffer.AddWindowElementList(MaskWindow.ToSharedRef());

	// Each inner shadow is its mask inverted (the outside of the letters, blurred), moved by its offset and tinted;
	// laid over each other in order, the lowest first. The masks are large enough to cover the texture everywhere.
	const FGeometry WindowGeometry = FGeometry::MakeRoot(FVector2f(TextureSize) / Scale, FSlateLayoutTransform(Scale));
	const FVector2f Origin(static_cast<float>(TextureMargin) / Scale);
	int32 Layer = 0;
	for (const FPass& Pass : InnerPasses)
	{
		const FMask& Mask = Masks[Pass.MaskIndex];
		const UTextureRenderTarget2D* MaskTexture = Mask.Resources.Texture;
		const FVector2f QuadSize = FVector2f(MaskTexture->SizeX, MaskTexture->SizeY) / Mask.PixelsPerUnit;
		const FVector2f QuadPosition = Origin + Pass.Shadow.Offset - FVector2f(Mask.MarginMin) / Mask.PixelsPerUnit;
		FSlateDrawElement::MakeBox(Elements, Layer++, WindowGeometry.ToPaintGeometry(QuadSize, FSlateLayoutTransform(QuadPosition)),
			&Mask.Brush, ESlateDrawEffect::None, Pass.Shadow.Color);
	}
	SubmitDraw(DrawBuffer, *Inner.Texture);
	++NumInnerDraws;
	Inner.Material->SetScalarParameterValue(InnerVisibleParameter, 1.f);
	// The texture may have a new size: the mapping is set again.
	Inner.PerPixel = FVector4f::Zero();
}

void SPrismTextShadow::UpdateInnerMapping(const FGeometry& AllottedGeometry) const
{
	using namespace PrismTextShadowPrivate;
	if (Inner.Scale <= 0.f)
	{
		return;
	}
	// The inner layer has this widget's geometry (they share an overlay slot's place). Its material gets the screen
	// pixel it draws at and needs the place in the texture: through the widget's local space, which the texture's
	// pixels follow at the scale it was drawn at, past its margin. Affine, so an origin and a step per pixel say all.
	const FSlateRenderTransform ToLocal = AllottedGeometry.GetAccumulatedRenderTransform().Inverse();
	const FVector2f TextureSize(static_cast<float>(Inner.Texture->SizeX), static_cast<float>(Inner.Texture->SizeY));
	const FVector2f TextureMargin(static_cast<float>(PrismTextShadow::InnerMarginPixels));
	const float PixelsPerUnit = Inner.Scale;
	const auto ToTexture = [&](const FVector2f& Screen)
	{
		return (ToLocal.TransformPoint(Screen) * PixelsPerUnit + TextureMargin) / TextureSize;
	};
	const FVector2f Origin = ToTexture(FVector2f::ZeroVector);
	const FVector2f StepX = ToTexture(FVector2f(1.f, 0.f)) - Origin;
	const FVector2f StepY = ToTexture(FVector2f(0.f, 1.f)) - Origin;
	const FVector4f NewOrigin(Origin.X, Origin.Y, 0.f, 0.f);
	const FVector4f NewPerPixel(StepX.X, StepX.Y, StepY.X, StepY.Y);
	if (NewOrigin != Inner.Origin || NewPerPixel != Inner.PerPixel)
	{
		Inner.Origin = NewOrigin;
		Inner.PerPixel = NewPerPixel;
		Inner.Material->SetVectorParameterValue(InnerOriginParameter, FLinearColor(NewOrigin.X, NewOrigin.Y, NewOrigin.Z, NewOrigin.W));
		Inner.Material->SetVectorParameterValue(InnerPerPixelParameter, FLinearColor(NewPerPixel.X, NewPerPixel.Y, NewPerPixel.Z, NewPerPixel.W));
	}
}

int32 SPrismTextShadow::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const ESlateDrawEffect DrawEffects = ShouldBeEnabled(bParentEnabled) ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	for (const FPass& Pass : Passes)
	{
		if (Pass.MaskIndex != INDEX_NONE)
		{
			FMask& Mask = Masks[Pass.MaskIndex];
			if (UpdateMask(Mask, Args, AllottedGeometry))
			{
				// The whole texture, its margin around the letters' box, moved by the shadow's offset.
				const UTextureRenderTarget2D* Texture = Mask.Resources.Texture;
				const FVector2f QuadSize = FVector2f(Texture->SizeX, Texture->SizeY) / Mask.PixelsPerUnit;
				const FVector2f QuadOffset = Pass.Shadow.Offset - FVector2f(Mask.MarginMin) / Mask.PixelsPerUnit;
				FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(QuadSize, FSlateLayoutTransform(QuadOffset)),
					&Mask.Brush, DrawEffects, InWidgetStyle.GetColorAndOpacityTint() * Pass.Shadow.Color);
				++LayerId;
				continue;
			}
			// Without its mask a soft shadow is drawn hard rather than not at all (a long one as the letters alone);
			// UpdateMask has said why.
		}

		// Same size and layout, only moved: the text block lays the text out once and paints it again.
		const FGeometry PassGeometry = AllottedGeometry.MakeChild(FSlateRenderTransform(Pass.Shadow.Offset), FVector2f::ZeroVector);
		FWidgetStyle PassStyle(InWidgetStyle);
		PassStyle.BlendColorAndOpacityTint(Pass.Shadow.Color);
		LayerId = STextBlock::OnPaint(Args, PassGeometry, MyCullingRect, OutDrawElements, LayerId, PassStyle, bParentEnabled) + 1;
	}

	// The inner shadows are painted by the layer above the text, from a texture kept up to date here.
	if (InnerPasses.Num() > 0)
	{
		UpdateInnerShadows(Args, AllottedGeometry);
	}
	return LayerId;
}

void SPrismTextShadow::AddReferencedObjects(FReferenceCollector& Collector)
{
	for (FMask& Mask : Masks)
	{
		Collector.AddReferencedObject(Mask.Resources.Texture);
		Collector.AddReferencedObject(Mask.Resources.Material);
	}
	for (FMaskResources& Spare : SpareMasks)
	{
		Collector.AddReferencedObject(Spare.Texture);
		Collector.AddReferencedObject(Spare.Material);
	}
	Collector.AddReferencedObject(Inner.Texture);
	Collector.AddReferencedObject(Inner.Material);
}

FString SPrismTextShadow::GetReferencerName() const
{
	return TEXT("SPrismTextShadow");
}
