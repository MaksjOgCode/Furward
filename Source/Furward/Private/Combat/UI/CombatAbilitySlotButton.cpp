// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Рисует способность и её кулдаун, передаёт нажатие в HUD.
 */

#include "Combat/UI/CombatAbilitySlotButton.h"
#include "Combat/UI/CombatAbilityTooltipAppearance.h"
#include "Combat/UI/CombatCooldownMask.h"
#include "Combat/UI/CombatCooldownAppearance.h"
#include "Combat/Session/CombatSession.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateTypes.h"

#define LOCTEXT_NAMESPACE "FurwardCombatAbilitySlot"

namespace
{
/** @brief Добавляет текстуру с общим для рамки и иконки прямоугольником. */
UImage* AddSlotImage(UCanvasPanel& Canvas, FName Name)
{
	UImage* Image = NewObject<UImage>(&Canvas, Name);
	Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* ImageSlot = Canvas.AddChildToCanvas(Image);
	ImageSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	ImageSlot->SetOffsets(FMargin(0.0f));
	return Image;
}
}

UCombatAbilitySlotButton::UCombatAbilitySlotButton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InitIsFocusable(false);

	FSlateBrush InvisibleBrush;
	InvisibleBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
	FButtonStyle Style = GetStyle();
	Style.SetNormal(InvisibleBrush).SetHovered(InvisibleBrush).SetPressed(InvisibleBrush).SetDisabled(InvisibleBrush);
	Style.SetNormalPadding(FMargin(0.0f)).SetPressedPadding(FMargin(0.0f));
	SetStyle(Style);
}

void UCombatAbilitySlotButton::BindSlot(int32 InSlotIndex, FCombatAbilitySlotPressed InPressed)
{
	SlotIndex = InSlotIndex;
	Pressed = MoveTemp(InPressed);
	OnClicked.AddUniqueDynamic(this, &UCombatAbilitySlotButton::HandleClicked);
}

void UCombatAbilitySlotButton::BuildVisuals(UTexture2D* FrameTexture, FSlateFontInfo KeyFont,
	const FCombatCooldownSlotAppearance& Appearance, const FCombatAbilityTooltipAppearance& TooltipAppearance)
{
	UCanvasPanel* Canvas = NewObject<UCanvasPanel>(this, TEXT("AbilityArtwork"));
	Canvas->SetVisibility(ESlateVisibility::HitTestInvisible);
	UButtonSlot* ContentSlot = CastChecked<UButtonSlot>(SetContent(Canvas));
	ContentSlot->SetPadding(FMargin(0.0f));
	ContentSlot->SetHorizontalAlignment(HAlign_Fill);
	ContentSlot->SetVerticalAlignment(VAlign_Fill);

	FrameImage = AddSlotImage(*Canvas, TEXT("SlotFrame"));
	FrameImage->SetBrushFromTexture(FrameTexture, false);
	AbilityImage = AddSlotImage(*Canvas, TEXT("AbilityIcon"));

	UScaleBox* KeyScale = NewObject<UScaleBox>(Canvas);
	KeyScale->SetStretch(EStretch::ScaleToFit);
	KeyScale->SetStretchDirection(EStretchDirection::DownOnly);
	UCanvasPanelSlot* KeySlot = Canvas->AddChildToCanvas(KeyScale);
	KeySlot->SetAnchors(FAnchors(0.365f, 0.765f, 0.635f, 0.915f));
	KeySlot->SetOffsets(FMargin(0.0f));

	KeyLabel = NewObject<UTextBlock>(KeyScale, TEXT("SlotKey"));
	KeyFont.Size = 17;
	KeyLabel->SetFont(KeyFont);
	KeyLabel->SetJustification(ETextJustify::Center);
	KeyLabel->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(FColor(0xF7, 0xE0, 0xBD))));
	KeyLabel->SetShadowColorAndOpacity(FLinearColor::FromSRGBColor(FColor(0x21, 0x1A, 0x13)));
	KeyLabel->SetShadowOffset(FVector2D(1.0, 1.0));
	KeyScale->SetContent(KeyLabel);

	CooldownMask = NewObject<UCombatCooldownMask>(Canvas, TEXT("CooldownMask"));
	CooldownMask->SetMaskColor(Appearance.MaskColor);
	CooldownMask->SetRemainingFraction(0.0f);
	UCanvasPanelSlot* MaskSlot = Canvas->AddChildToCanvas(CooldownMask);
	MaskSlot->SetAnchors(FAnchors(0.16f, 0.115f, 0.84f, 0.725f));
	MaskSlot->SetOffsets(FMargin(0.0f));

	UScaleBox* CooldownScale = NewObject<UScaleBox>(Canvas);
	CooldownScale->SetStretch(EStretch::ScaleToFit);
	CooldownScale->SetStretchDirection(EStretchDirection::DownOnly);
	UCanvasPanelSlot* TimerSlot = Canvas->AddChildToCanvas(CooldownScale);
	TimerSlot->SetAnchors(FAnchors(0.17f, 0.115f, 0.83f, 0.725f));
	// У растянутого якоря правый и нижний отступы направлены внутрь.
	const FVector2D& Offset = Appearance.NumberOffset;
	TimerSlot->SetOffsets(FMargin(Offset.X, Offset.Y, -Offset.X, -Offset.Y));
	CooldownLabel = NewObject<UTextBlock>(CooldownScale, TEXT("CooldownRemaining"));
	Appearance.NumberStyle.ApplyTo(*CooldownLabel, KeyFont);
	CooldownLabel->SetJustification(ETextJustify::Center);
	CooldownLabel->SetVisibility(ESlateVisibility::Collapsed);
	CooldownScale->SetContent(CooldownLabel);

	BuildAbilityTooltip(KeyFont, TooltipAppearance);
}

void UCombatAbilitySlotButton::BuildAbilityTooltip(FSlateFontInfo Font, const FCombatAbilityTooltipAppearance& Appearance)
{
	UBorder* Panel = NewObject<UBorder>(this, TEXT("AbilityTooltip"));
	Panel->SetVisibility(ESlateVisibility::HitTestInvisible);
	Panel->SetPadding(FMargin(12.0f, 8.0f));
	Panel->SetBrush(FSlateRoundedBoxBrush(Appearance.BackgroundColor, 4.0f, Appearance.BorderColor, 1.0f));
	UVerticalBox* TextPanel = NewObject<UVerticalBox>(Panel);
	Panel->SetContent(TextPanel);

	TooltipTitle = NewObject<UTextBlock>(TextPanel, TEXT("AbilityTooltipTitle"));
	Font.Size = Appearance.TitleFontSize;
	TooltipTitle->SetFont(Font);
	TooltipTitle->SetColorAndOpacity(FSlateColor(Appearance.TitleColor));
	TooltipTitle->SetWrapTextAt(220.0f);
	TextPanel->AddChildToVerticalBox(TooltipTitle);

	TooltipStatus = NewObject<UTextBlock>(TextPanel, TEXT("AbilityTooltipStatus"));
	Font.Size = Appearance.StatusFontSize;
	TooltipStatus->SetFont(Font);
	TooltipStatus->SetColorAndOpacity(FSlateColor(Appearance.StatusColor));
	TooltipStatus->SetWrapTextAt(220.0f);
	TooltipStatus->SetVisibility(ESlateVisibility::Collapsed);
	TextPanel->AddChildToVerticalBox(TooltipStatus)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	SetToolTip(Panel);
}

void UCombatAbilitySlotButton::SetKeyLabel(const FText& Text)
{
	KeyLabel->SetText(Text);
}

void UCombatAbilitySlotButton::UpdateAbility(const FCombatAbilitySlotSnapshot* Snapshot)
{
	const bool bConfigured = Snapshot != nullptr;
	const bool bAvailable = bConfigured && Snapshot->bCanActivate;
	const bool bWaitingForFirstHit = bConfigured && Snapshot->bWaitingForFirstHit;
	const float Fraction = bConfigured && Snapshot->CooldownDuration > 0.0f
		? FMath::Clamp(Snapshot->CooldownRemaining / Snapshot->CooldownDuration, 0.0f, 1.0f)
		: 0.0f;
	const int32 Cooldown = Fraction > 0.0f ? FMath::CeilToInt(Snapshot->CooldownRemaining) : 0;
	CooldownMask->SetRemainingFraction(Fraction);
	CooldownLabel->SetVisibility(Cooldown > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Cooldown > 0 && Cooldown != ShownCooldownSeconds)
	{
		CooldownLabel->SetText(FText::AsNumber(Cooldown));
	}
	const int32 Effect = bConfigured ? FMath::CeilToInt(Snapshot->EffectRemaining) : 0;
	UTexture2D* Texture = bConfigured ? Snapshot->Icon : nullptr;
	if (AbilityImage->GetBrush().GetResourceObject() != Texture)
	{
		AbilityImage->SetBrushFromTexture(Texture, false);
	}
	AbilityImage->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	FLinearColor FrameTint(0.24f, 0.26f, 0.30f);
	FLinearColor IconTint(0.62f, 0.64f, 0.70f);
	if (Effect > 0)
	{
		FrameTint = FLinearColor(1.0f, 0.80f, 0.44f);
		IconTint = FLinearColor::White;
	}
	else if (Cooldown > 0)
	{
		FrameTint = FLinearColor(0.54f, 0.48f, 0.39f);
		IconTint = FLinearColor::White;
	}
	else if (bAvailable)
	{
		FrameTint = FLinearColor::White;
		IconTint = FLinearColor::White;
	}
	else if (bConfigured)
	{
		FrameTint = FLinearColor(0.48f, 0.52f, 0.60f);
	}

	if (FrameImage->GetColorAndOpacity() != FrameTint)
	{
		FrameImage->SetColorAndOpacity(FrameTint);
	}
	if (AbilityImage->GetColorAndOpacity() != IconTint)
	{
		AbilityImage->SetColorAndOpacity(IconTint);
	}

	const FText Name = bConfigured ? Snapshot->DisplayName : FText::GetEmpty();
	if (bHasAbility == bConfigured && bShownAvailable == bAvailable && bShownWaitingForFirstHit == bWaitingForFirstHit &&
		ShownCooldownSeconds == Cooldown && ShownEffectSeconds == Effect && ShownName.EqualTo(Name))
	{
		return;
	}

	bHasAbility = bConfigured;
	bShownAvailable = bAvailable;
	bShownWaitingForFirstHit = bWaitingForFirstHit;
	ShownCooldownSeconds = Cooldown;
	ShownEffectSeconds = Effect;
	ShownName = Name;
	if (!bConfigured)
	{
		TooltipTitle->SetText(LOCTEXT("Empty", "Пустой слот"));
		TooltipStatus->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	TooltipTitle->SetText(Name.IsEmpty() ? LOCTEXT("Ability", "Способность") : Name);
	FText Status;
	if (Effect > 0 && Cooldown > 0)
	{
		Status = FText::Format(LOCTEXT("ActiveAndCooldown", "Активно: {0} с\nПерезарядка: {1} с"),
			FText::AsNumber(Effect), FText::AsNumber(Cooldown));
	}
	else if (Effect > 0)
	{
		Status = FText::Format(LOCTEXT("Active", "Активно: {0} с"), FText::AsNumber(Effect));
	}
	else if (Cooldown > 0)
	{
		Status = FText::Format(LOCTEXT("Cooldown", "Перезарядка: {0} с"), FText::AsNumber(Cooldown));
	}
	else if (bWaitingForFirstHit)
	{
		Status = LOCTEXT("WaitingForFirstHit", "Откроется после первого попадания");
	}
	else if (!bAvailable)
	{
		Status = LOCTEXT("Unavailable", "Сейчас недоступно");
	}
	TooltipStatus->SetText(Status);
	TooltipStatus->SetVisibility(Status.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void UCombatAbilitySlotButton::HandleClicked()
{
	if (bHasAbility)
	{
		Pressed.ExecuteIfBound(SlotIndex);
	}
}

#undef LOCTEXT_NAMESPACE
