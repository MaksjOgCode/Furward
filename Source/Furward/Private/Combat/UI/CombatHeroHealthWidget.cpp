// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Считает долю здоровья героя и переводит авторскую палитру из sRGB для UMG.
 */

#include "Combat/UI/CombatHeroHealthWidget.h"
#include "Combat/UI/CombatHealthReadout.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

namespace
{
struct FHeroHealthPalette
{
	FColor Fill;
	FColor Lens;
};

FHeroHealthPalette ChoosePalette(float Fraction)
{
	if (Fraction > 0.70f)
	{
		return {FColor(0x7B, 0x84, 0x29), FColor(0xB8, 0xBA, 0x3A)};
	}
	if (Fraction >= 0.35f)
	{
		return {FColor(0xC8, 0x96, 0x33), FColor(0xF2, 0xC8, 0x62)};
	}
	return {FColor(0xC5, 0x3A, 0x2E), FColor(0xD9, 0x5F, 0x48)};
}
}

FSlateFontInfo UCombatHeroHealthWidget::GetHealthNumberFont() const
{
	return HealthValue->GetFont();
}

void UCombatHeroHealthWidget::SetHealth(float CurrentHealth, float MaxHealth)
{
	const FCombatHealthReadout Readout = FCombatHealthReadout::FromHealth(CurrentHealth, MaxHealth);
	const FHeroHealthPalette Palette = ChoosePalette(Readout.Fraction);

	HealthFill->SetPercent(Readout.Fraction);
	HealthFill->SetFillColorAndOpacity(FLinearColor::FromSRGBColor(Palette.Fill));
	HealthLens->SetColorAndOpacity(FLinearColor::FromSRGBColor(Palette.Lens));

	HealthValue->SetText(Readout.Text);
}
