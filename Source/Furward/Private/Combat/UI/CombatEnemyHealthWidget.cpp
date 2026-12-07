// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Обновляет индикатор HP противника из снимка текущей цели.
 */

#include "Combat/UI/CombatEnemyHealthWidget.h"
#include "Combat/UI/CombatHealthReadout.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

void UCombatEnemyHealthWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	HealthFill->SetFillColorAndOpacity(FLinearColor::FromSRGBColor(FColor(0xC5, 0x3A, 0x2E)));
	ClearTarget();
}

void UCombatEnemyHealthWidget::SetTarget(float CurrentHealth, float MaxHealth, UTexture2D* Portrait)
{
	const FCombatHealthReadout Readout = FCombatHealthReadout::FromHealth(CurrentHealth, MaxHealth);
	HealthFill->SetPercent(Readout.Fraction);
	HealthValue->SetText(Readout.Text);
	SetPortrait(Portrait);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCombatEnemyHealthWidget::ClearTarget()
{
	SetPortrait(nullptr);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UCombatEnemyHealthWidget::SetPortrait(UTexture2D* Portrait)
{
	if (DisplayedPortrait.Get() == Portrait)
	{
		return;
	}

	UMaterialInstanceDynamic* Material = EnemyPortrait->GetDynamicMaterial();
	if (Material && Portrait)
	{
		Material->SetTextureParameterValue(TEXT("PortraitTexture"), Portrait);
		DisplayedPortrait = Portrait;
		EnemyPortrait->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		if (Material)
		{
			Material->ClearParameterValues();
		}
		DisplayedPortrait.Reset();
		EnemyPortrait->SetVisibility(ESlateVisibility::Collapsed);
	}
}
