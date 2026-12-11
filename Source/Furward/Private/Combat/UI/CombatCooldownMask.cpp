// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Рисует оставшуюся часть маски по часовой стрелке от верхней точки иконки.
 */

#include "Combat/UI/CombatCooldownMask.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

/** @brief Закрашивает остаток площади скошенного прямоугольника, обходя границу по часовой стрелке. */
class SCombatCooldownMask : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCombatCooldownMask) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&) {}

	void SetRemainingFraction(float Fraction)
	{
		if (RemainingFraction != Fraction)
		{
			RemainingFraction = Fraction;
			Invalidate(EInvalidateWidgetReason::Paint);
		}
	}

	void SetMaskColor(FLinearColor Color)
	{
		MaskColor = Color;
		Invalidate(EInvalidateWidgetReason::Paint);
	}

private:
	FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D::ZeroVector;
	}

	int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Elements,
		int32 LayerId, const FWidgetStyle& Style, bool) const override
	{
		if (RemainingFraction <= 0.0f)
		{
			return LayerId;
		}

		constexpr float Corner = 0.15f;
		const FVector2f Center(0.5f, 0.5f);
		const FVector2f Boundary[] = {
			{0.5f, 0.0f}, {1.0f - Corner, 0.0f}, {1.0f, Corner}, {1.0f, 1.0f - Corner},
			{1.0f - Corner, 1.0f}, {Corner, 1.0f}, {0.0f, 1.0f - Corner}, {0.0f, Corner},
			{Corner, 0.0f}, {0.5f, 0.0f}
		};

		// Площадь веера меняется линейно вдоль каждого ребра. Это даёт точную долю даже у скошенных краёв.
		constexpr float TwiceTotalArea = 2.0f * (1.0f - 2.0f * Corner * Corner);
		float AreaToReveal = (1.0f - RemainingFraction) * TwiceTotalArea;
		const FVector2f Size(Geometry.GetLocalSize());
		const FColor Color = (Style.GetColorAndOpacityTint() * MaskColor).ToFColorSRGB();

		TArray<FSlateVertex> Vertices;
		TArray<SlateIndex> Indices;
		Vertices.Reserve(UE_ARRAY_COUNT(Boundary) + 1);
		Indices.Reserve(3 * (UE_ARRAY_COUNT(Boundary) - 1));
		const auto AddVertex = [&](FVector2f Point)
		{
			Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Geometry.GetAccumulatedRenderTransform(),
				Point * Size, FVector2f::ZeroVector, Color));
		};
		AddVertex(Center);

		for (int32 Index = 1; Index < UE_ARRAY_COUNT(Boundary); ++Index)
		{
			const FVector2f From = Boundary[Index - 1];
			const FVector2f To = Boundary[Index];
			const float Area = FVector2f::CrossProduct(From - Center, To - Center);
			if (AreaToReveal >= Area)
			{
				AreaToReveal -= Area;
				continue;
			}

			if (Vertices.Num() == 1)
			{
				AddVertex(FMath::Lerp(From, To, AreaToReveal / Area));
				AreaToReveal = 0.0f;
			}
			AddVertex(To);
			Indices.Add(0);
			Indices.Add(SlateIndex(Vertices.Num() - 2));
			Indices.Add(SlateIndex(Vertices.Num() - 1));
		}

		if (!Indices.IsEmpty())
		{
			FSlateDrawElement::MakeCustomVerts(Elements, LayerId, FSlateResourceHandle(), Vertices, Indices, nullptr, 0, 0);
		}
		return LayerId;
	}

	float RemainingFraction = 0.0f;
	FLinearColor MaskColor = FLinearColor::Transparent;
};

void UCombatCooldownMask::SetRemainingFraction(float Fraction)
{
	RemainingFraction = FMath::Clamp(Fraction, 0.0f, 1.0f);
	SetVisibility(RemainingFraction > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Mask)
	{
		Mask->SetRemainingFraction(RemainingFraction);
	}
}

void UCombatCooldownMask::SetMaskColor(FLinearColor Color)
{
	MaskColor = Color;
	if (Mask)
	{
		Mask->SetMaskColor(Color);
	}
}

void UCombatCooldownMask::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Mask.Reset();
}

TSharedRef<SWidget> UCombatCooldownMask::RebuildWidget()
{
	SAssignNew(Mask, SCombatCooldownMask);
	Mask->SetMaskColor(MaskColor);
	Mask->SetRemainingFraction(RemainingFraction);
	return Mask.ToSharedRef();
}
