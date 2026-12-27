#pragma once

#include "Blueprint/WidgetTree.h"
#include "Components/Spacer.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Slate/SPrismScrollFrame.h"
#include "Tests/PrismTestCommon.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/PrismReveal.h"
#include "Widgets/PrismScrollBox.h"
#include "Widgets/PrismSection.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismSectionTestsPrivate
{
	inline UWorld* FindAnyWorld()
	{
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.World())
				{
					return Context.World();
				}
			}
		}
		return nullptr;
	}

	/** The gap above a widget: its slot's in a Vertical Box, or the reveal's around it. */
	inline float TopPadding(const UWidget* Widget)
	{
		if (const UPrismReveal* Reveal = Widget ? Cast<UPrismReveal>(Widget->GetParent()) : nullptr)
		{
			return Reveal->GetContentPadding().Top;
		}
		const UVerticalBoxSlot* Slot = Widget ? Cast<UVerticalBoxSlot>(Widget->Slot) : nullptr;
		return Slot ? Slot->GetPadding().Top : -1.f;
	}

	inline USpacer* MakeGap(UWidgetTree& Tree, float Height)
	{
		USpacer* Spacer = Tree.ConstructWidget<USpacer>(USpacer::StaticClass());
		Spacer->SetSize(FVector2D(10.0, Height));
		return Spacer;
	}

	/** An untitled section without padding, holding a column of widgets: it is exactly as tall as they are. */
	inline UPrismSection* MakeSection(UWorld& World, UWidgetTree& Tree, const TArray<UWidget*>& Content)
	{
		UPrismSection* Section = CreateWidget<UPrismSection>(&World, UPrismSection::StaticClass());
		FPrismSectionLook Look;
		Look.Padding = FMargin(0.f);
		Section->SetLook(Look);
		UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		for (UWidget* Widget : Content)
		{
			Column->AddChildToVerticalBox(Widget);
		}
		Section->SetContentForSlot(UPrismSection::ContentSlotName, Column);
		return Section;
	}

	/**
	 * A settings page 1100 long in a view 200 long. A (0..600) holds A1 (100..300) and A2 (300..500) between rows; then
	 * B (600..950), C (950..1050) and a short D (1050..1100), both past the furthest the content scrolls.
	 */
	struct FPage
	{
		UPrismSection* Host = nullptr;
		UPrismScrollBox* Box = nullptr;
		UPrismSection* A = nullptr;
		UPrismSection* A1 = nullptr;
		UPrismSection* A2 = nullptr;
		UPrismSection* B = nullptr;
		UPrismSection* C = nullptr;
		UPrismSection* D = nullptr;
		TSharedPtr<SScrollBox> Slate;

		bool Build(UWorld& World)
		{
			Host = CreateWidget<UPrismSection>(&World, UPrismSection::StaticClass());
			UWidgetTree& Tree = *Host->WidgetTree;
			Box = Tree.ConstructWidget<UPrismScrollBox>(UPrismScrollBox::StaticClass());
			A1 = MakeSection(World, Tree, { MakeGap(Tree, 200.f) });
			A2 = MakeSection(World, Tree, { MakeGap(Tree, 200.f) });
			A = MakeSection(World, Tree, { MakeGap(Tree, 100.f), A1, A2, MakeGap(Tree, 100.f) });
			B = MakeSection(World, Tree, { MakeGap(Tree, 350.f) });
			C = MakeSection(World, Tree, { MakeGap(Tree, 100.f) });
			D = MakeSection(World, Tree, { MakeGap(Tree, 50.f) });
			for (UPrismSection* Section : { A, B, C, D })
			{
				Box->AddChild(Section);
			}
			Box->TakeWidget();
			Slate = StaticCastSharedPtr<SScrollBox>(Box->GetScrollFrame()->GetContent());
			return Slate.IsValid();
		}

		/** Lays the box out in its 100 x 200 view and runs one tick of its scroll box, as a frame would. */
		void Tick() const
		{
			Slate->SlatePrepass(1.f);
			Slate->Tick(FGeometry::MakeRoot(FVector2f(100.f, 200.f), FSlateLayoutTransform()), 0.0, 0.016f);
		}

		void ScrollTo(float Offset) const
		{
			Box->SetScrollOffset(Offset);
			Tick();
		}
	};
}

#endif
