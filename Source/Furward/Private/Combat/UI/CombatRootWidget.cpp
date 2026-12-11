// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Отображает состояние сессии и передаёт контроллеру действия слотов способностей, продолжения, смены режима и выхода.
 */

#include "Combat/UI/CombatRootWidget.h"
#include "Combat/UI/CombatAbilitySlotButton.h"
#include "Combat/UI/CombatHeroHealthWidget.h"
#include "Combat/UI/CombatEnemyHealthWidget.h"
#include "Combat/UI/CombatProgressionWidget.h"
#include "Combat/Framework/CombatPlayerController.h"
#include "Combat/Session/CombatSession.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Components/WrapBox.h"

#define LOCTEXT_NAMESPACE "FurwardCombatHUD"

namespace
{
const FName ScrapCurrencyID(TEXT("Scrap"));

}

bool UCombatRootWidget::ObserveSession(UCombatSession& Session)
{
	StopObservingSession();
	if (!General)
	{
		return false;
	}

	HeroHealth = Cast<UCombatHeroHealthWidget>(General->GetWidgetFromName(TEXT("HeroHealth")));
	EnemyHealth = Cast<UCombatEnemyHealthWidget>(General->GetWidgetFromName(TEXT("EnemyHealth")));
	if (!HeroHealth || !EnemyHealth)
	{
		return false;
	}

	CurrencyBalancePanel = General->GetWidgetFromName(TEXT("CurrencyBalance"));
	CurrencyBalanceText = Cast<UTextBlock>(General->GetWidgetFromName(TEXT("CurrencyBalanceText")));
	if (UWidget* ScrapIcon = General->GetWidgetFromName(TEXT("ScrapIcon")); ScrapIcon && DisplayCurrencyID != ScrapCurrencyID)
	{
		ScrapIcon->SetVisibility(ESlateVisibility::Collapsed);
	}
	Progression = Cast<UCombatProgressionWidget>(General->GetWidgetFromName(TEXT("Progression")));
	if (Progression)
	{
		RetryCombatProgressButton = Cast<UButton>(Progression->GetWidgetFromName(TEXT("RetryCombatProgressButton")));
		CombatProgressStatusText = Cast<UTextBlock>(Progression->GetWidgetFromName(TEXT("CombatProgressStatusText")));
		if (RetryCombatProgressButton)
		{
			RetryCombatProgressButton->OnClicked.AddUniqueDynamic(this, &UCombatRootWidget::HandleRetryCombatProgress);
		}
	}

	Farm = Cast<UUserWidget>(General->GetWidgetFromName(TEXT("Farm")));
	ReturnToExpeditionButton = Farm ? Cast<UButton>(Farm->GetWidgetFromName(TEXT("ReturnToExpeditionButton"))) : nullptr;
	FarmStatusText = Farm ? Cast<UTextBlock>(Farm->GetWidgetFromName(TEXT("FarmStatusText"))) : nullptr;
	if ((Farm && (!ReturnToExpeditionButton || !FarmStatusText)) ||
		!BindDefeatControls() || !BindLeaveControls())
	{
		return false;
	}

	if (ReturnToExpeditionButton)
	{
		ReturnToExpeditionButton->OnClicked.AddUniqueDynamic(this, &UCombatRootWidget::HandleReturnToExpedition);
	}

	CombatSession = &Session;
	AbilitySlotsPanel = Cast<UWrapBox>(General->GetWidgetFromName(TEXT("AbilitySlots")));
	if (!AbilitySlotsPanel)
	{
		return false;
	}
	HealthListener = Session.OnParticipantHealthChanged().AddUObject(this, &UCombatRootWidget::RefreshHealth);
	if (UCanvasPanel* Canvas = Cast<UCanvasPanel>(AbilitySlotsPanel->GetParent()))
	{
		AbilityCooldownNotice = NewObject<UTextBlock>(Canvas, TEXT("AbilityCooldownNotice"));
		CooldownNoticeAppearance.TextStyle.ApplyTo(*AbilityCooldownNotice, HeroHealth->GetHealthNumberFont());
		AbilityCooldownNotice->SetText(CooldownNoticeAppearance.Message);
		AbilityCooldownNotice->SetVisibility(ESlateVisibility::Collapsed);
		UCanvasPanelSlot* NoticeSlot = Canvas->AddChildToCanvas(AbilityCooldownNotice);
		NoticeSlot->SetAutoSize(true);
		NoticeSlot->SetAlignment(FVector2D(0.5, 1.0));
		NoticeSlot->SetZOrder(CastChecked<UCanvasPanelSlot>(AbilitySlotsPanel->Slot)->GetZOrder() + 1);
		AbilityCooldownListener = Session.OnAbilityCooldownRejected().AddUObject(this, &UCombatRootWidget::ShowAbilityCooldownNotice);
	}
	HitFeedbackCanvas = Cast<UCanvasPanel>(General->GetRootWidget());
	if (HitFeedbackCanvas.IsValid())
	{
		EnemyHitFeedbackListener = Session.OnEnemyHitFeedback().AddUObject(this, &UCombatRootWidget::ShowEnemyHitFeedback);
	}
	if (CurrencyBalanceText && !DisplayCurrencyID.IsNone())
	{
		CurrencyListener = Session.OnCurrencyBalancesChanged().AddUObject(this, &UCombatRootWidget::RefreshCurrencyBalance);
	}
	if (Progression || Farm)
	{
		ProgressionListener = Session.OnProgressionChanged().AddUObject(this, &UCombatRootWidget::RefreshProgression);
	}
	if (DefeatWindow)
	{
		DefeatListener = Session.OnDefeatRecorded().AddUObject(this, &UCombatRootWidget::ShowDefeat);
	}
	if (LeaveConfirmation || DefeatWindow)
	{
		ExitSaveFailedListener = Session.OnExitSaveFailed().AddUObject(this, &UCombatRootWidget::HandleExitSaveFailed);
	}
	RefreshHealth();
	RefreshCurrencyBalance();
	RefreshAbilitySlots();
	RefreshProgression();
	ShowDefeat();
	return true;
}

bool UCombatRootWidget::BindDefeatControls()
{
	if (!DefeatWindow)
	{
		return true;
	}

	DefeatScrapAmount = Cast<UTextBlock>(DefeatWindow->GetWidgetFromName(TEXT("DefeatScrapAmount")));
	EvacuationStatusText = Cast<UTextBlock>(DefeatWindow->GetWidgetFromName(TEXT("EvacuationStatusText")));
	EvacuateButton = Cast<UButton>(DefeatWindow->GetWidgetFromName(TEXT("EvacuateButton")));
	if (!DefeatScrapAmount || !EvacuationStatusText || !EvacuateButton)
	{
		return false;
	}

	EvacuateButton->OnClicked.AddUniqueDynamic(this, &UCombatRootWidget::HandleEvacuate);
	EnterFarmButton = Cast<UButton>(DefeatWindow->GetWidgetFromName(TEXT("EnterFarmButton")));
	if (EnterFarmButton)
	{
		EnterFarmButton->OnClicked.AddUniqueDynamic(this, &UCombatRootWidget::HandleEnterFarm);
	}
	DefeatWindow->SetVisibility(ESlateVisibility::Collapsed);
	return true;
}

void UCombatRootWidget::ShowDefeat()
{
	const UCombatSession* Session = CombatSession.Get();
	if (!DefeatWindow || DefeatWindow->GetVisibility() == ESlateVisibility::Visible ||
		!Session || Session->GetPhase() != ECombatPhase::Defeated)
	{
		return;
	}

	const TOptional<FCombatDefeatSnapshot> Defeat = Session->GetDefeatSnapshot();
	if (!Defeat.IsSet())
	{
		return;
	}

	DefeatScrapAmount->SetText(FText::Format(LOCTEXT("DefeatScrapEarned", "+{0}"), FText::AsNumber(Defeat->ScrapEarned)));
	EvacuationStatusText->SetText(FText::GetEmpty());
	EvacuateButton->SetIsEnabled(true);
	if (EnterFarmButton)
	{
		EnterFarmButton->SetIsEnabled(Session->CanEnterFarm());
	}
	if (LeaveButton)
	{
		LeaveButton->SetIsEnabled(false);
	}
	if (ReturnToExpeditionButton)
	{
		ReturnToExpeditionButton->SetIsEnabled(false);
	}
	DefeatWindow->SetVisibility(ESlateVisibility::Visible);
	if (ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>())
	{
		Controller->SetCombatInputMode(EvacuateButton);
	}
}

void UCombatRootWidget::HideDefeat()
{
	if (!DefeatWindow || DefeatWindow->GetVisibility() != ESlateVisibility::Visible)
	{
		return;
	}

	DefeatWindow->SetVisibility(ESlateVisibility::Collapsed);
	if (ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>())
	{
		Controller->SetCombatInputMode();
	}
}

bool UCombatRootWidget::BindLeaveControls()
{
	LeaveButton = Cast<UButton>(General->GetWidgetFromName(TEXT("LeaveButton")));
	if (!LeaveConfirmation)
	{
		return !LeaveButton;
	}

	ConfirmLeaveButton = Cast<UButton>(LeaveConfirmation->GetWidgetFromName(TEXT("ConfirmLeaveButton")));
	CancelLeaveButton = Cast<UButton>(LeaveConfirmation->GetWidgetFromName(TEXT("CancelLeaveButton")));
	LeaveStatusText = Cast<UTextBlock>(LeaveConfirmation->GetWidgetFromName(TEXT("LeaveStatusText")));
	if (!LeaveButton || !ConfirmLeaveButton || !CancelLeaveButton || !LeaveStatusText)
	{
		return false;
	}

	LeaveButton->OnClicked.AddUniqueDynamic(this, &UCombatRootWidget::HandleOpenLeave);
	ConfirmLeaveButton->OnClicked.AddUniqueDynamic(this, &UCombatRootWidget::HandleConfirmLeave);
	CancelLeaveButton->OnClicked.AddUniqueDynamic(this, &UCombatRootWidget::HandleCancelLeave);
	LeaveConfirmation->SetVisibility(ESlateVisibility::Collapsed);
	LeaveButton->SetIsEnabled(true);
	return true;
}

void UCombatRootWidget::HandleOpenLeave()
{
	ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>();
	if (Controller && Controller->SetLeaveConfirmationOpen(true))
	{
		const UCombatSession* Session = CombatSession.Get();
		const ECombatNextStageState State = Session ? Session->GetProgressionForDisplay().NextStageState : ECombatNextStageState::Unavailable;
		const bool bStartupFailed = State == ECombatNextStageState::ProfileUnavailable || State == ECombatNextStageState::InvalidConfiguration;
		LeaveStatusText->SetText(bStartupFailed ? LOCTEXT("LeaveAfterFailedStart", "Закрыть игру?") :
			LOCTEXT("LeavePrompt", "Покинуть бой? Зачистка сохранится."));
		ConfirmLeaveButton->SetIsEnabled(true);
		CancelLeaveButton->SetIsEnabled(true);
		LeaveConfirmation->SetVisibility(ESlateVisibility::Visible);
	}
}

void UCombatRootWidget::HandleCancelLeave()
{
	ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>();
	if (Controller && Controller->SetLeaveConfirmationOpen(false))
	{
		LeaveConfirmation->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCombatRootWidget::HandleConfirmLeave()
{
	CancelLeaveButton->SetIsEnabled(false);
	if (!SubmitExit(*ConfirmLeaveButton, *LeaveStatusText))
	{
		const UCombatSession* Session = CombatSession.Get();
		CancelLeaveButton->SetIsEnabled(Session && Session->GetPhase() != ECombatPhase::Leaving);
	}
}

void UCombatRootWidget::HandleEvacuate()
{
	if (DefeatWindow->GetVisibility() != ESlateVisibility::Visible || !EvacuateButton->GetIsEnabled())
	{
		return;
	}

	if (EnterFarmButton)
	{
		EnterFarmButton->SetIsEnabled(false);
	}
	if (!SubmitExit(*EvacuateButton, *EvacuationStatusText) && EnterFarmButton)
	{
		const UCombatSession* Session = CombatSession.Get();
		EnterFarmButton->SetIsEnabled(Session && Session->CanEnterFarm());
	}
}

void UCombatRootWidget::HandleEnterFarm()
{
	if (DefeatWindow->GetVisibility() != ESlateVisibility::Visible || !EnterFarmButton->GetIsEnabled())
	{
		return;
	}

	EvacuateButton->SetIsEnabled(false);
	EnterFarmButton->SetIsEnabled(false);
	ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>();
	if (!Controller || !Controller->RequestEnterFarm())
	{
		const UCombatSession* Session = CombatSession.Get();
		EvacuationStatusText->SetText(LOCTEXT("EnterFarmFailed", "Не удалось начать фарм. Повтори попытку."));
		EvacuateButton->SetIsEnabled(true);
		EnterFarmButton->SetIsEnabled(Session && Session->CanEnterFarm());
		EvacuateButton->SetUserFocus(GetOwningPlayer());
		return;
	}

	HideDefeat();
	if (LeaveButton)
	{
		LeaveButton->SetIsEnabled(true);
	}
}

void UCombatRootWidget::HandleReturnToExpedition()
{
	if (!Farm->IsVisible() || !ReturnToExpeditionButton->GetIsEnabled())
	{
		return;
	}

	ReturnToExpeditionButton->SetIsEnabled(false);
	ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>();
	const UCombatSession* Session = CombatSession.Get();
	const bool bRetry = Session && Session->GetProgressionForDisplay().NextStageState == ECombatNextStageState::EncounterFailed;
	if (Controller && (bRetry ? Controller->RetryCombatProgress() : Controller->RequestReturnToExpedition()))
	{
		return;
	}

	ReturnToExpeditionButton->SetIsEnabled(true);
	FarmStatusText->SetText(bRetry ? LOCTEXT("RetryFarmEncounterFailed", "Не удалось повторить подготовку боя.") :
		LOCTEXT("ReturnToExpeditionFailed", "Не удалось продолжить экспедицию. Повтори попытку."));
	FarmStatusText->SetVisibility(ESlateVisibility::HitTestInvisible);
}

bool UCombatRootWidget::SubmitExit(UButton& Action, UTextBlock& Status)
{
	Status.SetText(LOCTEXT("LeaveSaving", "Сохраняем прогресс…"));
	Action.SetIsEnabled(false);

	ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>();
	if (Controller && Controller->RequestExitCombat(NAME_None))
	{
		return true;
	}

	Status.SetText(LOCTEXT("LeaveUnavailable", "Выход недоступен. Проверь слот сохранения."));
	Action.SetIsEnabled(true);
	return false;
}

void UCombatRootWidget::HandleExitSaveFailed()
{
	if (DefeatWindow && DefeatWindow->GetVisibility() == ESlateVisibility::Visible)
	{
		EvacuationStatusText->SetText(LOCTEXT("EvacuationSaveFailed", "Не удалось сохранить. Повтори эвакуацию."));
		EvacuateButton->SetIsEnabled(true);
		EvacuateButton->SetUserFocus(GetOwningPlayer());
	}
	else if (LeaveConfirmation && LeaveConfirmation->GetVisibility() == ESlateVisibility::Visible)
	{
		LeaveStatusText->SetText(LOCTEXT("LeaveSaveFailed", "Не удалось сохранить. Нажми «Выйти» для повтора."));
		ConfirmLeaveButton->SetIsEnabled(true);
		CancelLeaveButton->SetIsEnabled(false);
	}
}

void UCombatRootWidget::StopObservingSession()
{
	HideDefeat();
	if (UCombatSession* Session = CombatSession.Get())
	{
		Session->OnParticipantHealthChanged().Remove(HealthListener);
		Session->OnEnemyHitFeedback().Remove(EnemyHitFeedbackListener);
		Session->OnAbilityCooldownRejected().Remove(AbilityCooldownListener);
		Session->OnCurrencyBalancesChanged().Remove(CurrencyListener);
		Session->OnProgressionChanged().Remove(ProgressionListener);
		Session->OnDefeatRecorded().Remove(DefeatListener);
		Session->OnExitSaveFailed().Remove(ExitSaveFailedListener);
		Session->SetLeaveConfirmationOpen(false);
	}
	if (LeaveButton)
	{
		LeaveButton->OnClicked.RemoveDynamic(this, &UCombatRootWidget::HandleOpenLeave);
	}
	if (ConfirmLeaveButton)
	{
		ConfirmLeaveButton->OnClicked.RemoveDynamic(this, &UCombatRootWidget::HandleConfirmLeave);
	}
	if (CancelLeaveButton)
	{
		CancelLeaveButton->OnClicked.RemoveDynamic(this, &UCombatRootWidget::HandleCancelLeave);
	}
	if (EvacuateButton)
	{
		EvacuateButton->OnClicked.RemoveDynamic(this, &UCombatRootWidget::HandleEvacuate);
	}
	if (RetryCombatProgressButton)
	{
		RetryCombatProgressButton->OnClicked.RemoveDynamic(this, &UCombatRootWidget::HandleRetryCombatProgress);
	}
	if (EnterFarmButton)
	{
		EnterFarmButton->OnClicked.RemoveDynamic(this, &UCombatRootWidget::HandleEnterFarm);
	}
	if (ReturnToExpeditionButton)
	{
		ReturnToExpeditionButton->OnClicked.RemoveDynamic(this, &UCombatRootWidget::HandleReturnToExpedition);
	}
	if (AbilitySlotsPanel)
	{
		AbilitySlotsPanel->ClearChildren();
		AbilitySlotsPanel = nullptr;
	}
	AbilityControls.Reset();
	if (AbilityCooldownNotice)
	{
		AbilityCooldownNotice->RemoveFromParent();
		AbilityCooldownNotice = nullptr;
	}
	AbilityCooldownNoticeUntil = 0.0;
	AbilityCooldownListener.Reset();
	for (const FHitFeedback& Feedback : ActiveHitFeedback)
	{
		if (UTextBlock* Label = Feedback.Label.Get())
		{
			Label->RemoveFromParent();
		}
	}
	ActiveHitFeedback.Reset();
	NextHitFeedbackLane = 0;
	HitFeedbackCanvas.Reset();
	EnemyHitFeedbackListener.Reset();

	DefeatListener.Reset();
	ExitSaveFailedListener.Reset();
	HeroHealth = nullptr;
	if (EnemyHealth)
	{
		EnemyHealth->ClearTarget();
		EnemyHealth = nullptr;
	}
	HealthListener.Reset();
	CurrencyListener.Reset();
	CurrencyBalancePanel = nullptr;
	CurrencyBalanceText = nullptr;
	ProgressionListener.Reset();
	if (Progression)
	{
		Progression->HideProgress();
		Progression = nullptr;
	}
	CombatSession.Reset();
}

void UCombatRootWidget::RebuildAbilitySlotControls(int32 SlotCount)
{
	AbilitySlotsPanel->ClearChildren();
	AbilityControls.Reset();
	AbilityControls.Reserve(SlotCount);

	const FSlateFontInfo KeyFont = HeroHealth->GetHealthNumberFont();
	for (int32 SlotIndex = 0; SlotIndex < SlotCount; ++SlotIndex)
	{
		USizeBox* Box = NewObject<USizeBox>(this);
		Box->SetWidthOverride(AbilitySlotSize);
		Box->SetHeightOverride(AbilitySlotSize);
		UCombatAbilitySlotButton* Button = NewObject<UCombatAbilitySlotButton>(Box);
		Button->BuildVisuals(AbilitySlotFrame, KeyFont, CooldownSlotAppearance, AbilityTooltipAppearance);
		Button->BindSlot(SlotIndex, FCombatAbilitySlotPressed::CreateUObject(this, &UCombatRootWidget::RequestAbilitySlot));
		Box->SetContent(Button);
		AbilitySlotsPanel->AddChildToWrapBox(Box);
		AbilityControls.Add(Button);
	}
	RefreshAbilitySlotKeys();
}

void UCombatRootWidget::RefreshAbilitySlotKeys()
{
	const ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>();
	for (int32 SlotIndex = 0; SlotIndex < AbilityControls.Num(); ++SlotIndex)
	{
		if (UCombatAbilitySlotButton* Button = AbilityControls[SlotIndex].Get())
		{
			Button->SetKeyLabel(Controller ? Controller->GetAbilitySlotKeyText(SlotIndex) : FText::GetEmpty());
		}
	}
}

void UCombatRootWidget::RequestAbilitySlot(int32 SlotIndex)
{
	if (ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>())
	{
		Controller->RequestUseAbilitySlot(SlotIndex);
		RefreshAbilitySlots();
	}
}

void UCombatRootWidget::RefreshAbilitySlots()
{
	const UCombatSession* Session = CombatSession.Get();
	if (!Session || !AbilitySlotsPanel)
	{
		return;
	}
	if (Session->GetAbilitySlotCount() != AbilityControls.Num())
	{
		RebuildAbilitySlotControls(Session->GetAbilitySlotCount());
	}

	for (int32 SlotIndex = 0; SlotIndex < AbilityControls.Num(); ++SlotIndex)
	{
		if (UCombatAbilitySlotButton* Button = AbilityControls[SlotIndex].Get())
		{
			const TOptional<FCombatAbilitySlotSnapshot> Snapshot = Session->GetAbilitySlotForDisplay(SlotIndex);
			Button->UpdateAbility(Snapshot.GetPtrOrNull());
		}
	}
}

void UCombatRootWidget::ShowAbilityCooldownNotice()
{
	if (CooldownNoticeAppearance.DisplaySeconds <= 0.0f)
	{
		return;
	}
	AbilityCooldownNoticeUntil = FPlatformTime::Seconds() + CooldownNoticeAppearance.DisplaySeconds;
	UpdateAbilityCooldownNotice();
}

void UCombatRootWidget::UpdateAbilityCooldownNotice()
{
	if (!AbilityCooldownNotice || AbilityCooldownNoticeUntil == 0.0)
	{
		return;
	}
	if (FPlatformTime::Seconds() >= AbilityCooldownNoticeUntil)
	{
		AbilityCooldownNotice->SetVisibility(ESlateVisibility::Collapsed);
		AbilityCooldownNoticeUntil = 0.0;
		return;
	}

	const FGeometry& CanvasGeometry = AbilityCooldownNotice->GetParent()->GetCachedGeometry();
	FBox2D SlotBounds(ForceInit);
	for (UWidget* SlotWidget : AbilitySlotsPanel->GetAllChildren())
	{
		const FGeometry& Geometry = SlotWidget->GetCachedGeometry();
		if (!Geometry.GetLocalSize().IsZero())
		{
			SlotBounds += CanvasGeometry.AbsoluteToLocal(Geometry.LocalToAbsolute(FVector2D::ZeroVector));
			SlotBounds += CanvasGeometry.AbsoluteToLocal(Geometry.LocalToAbsolute(Geometry.GetLocalSize()));
		}
	}

	if (SlotBounds.bIsValid)
	{
		CastChecked<UCanvasPanelSlot>(AbilityCooldownNotice->Slot)->SetPosition(
			FVector2D(SlotBounds.GetCenter().X, SlotBounds.Min.Y) + CooldownNoticeAppearance.Offset);
		AbilityCooldownNotice->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UCombatRootWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshAbilitySlots();
	UpdateAbilityCooldownNotice();
	UpdateEnemyHitFeedback(InDeltaTime);
}

void UCombatRootWidget::ShowEnemyHitFeedback(const FVector& WorldAnchor, TOptional<float> AppliedDamage)
{
	UCanvasPanel* Canvas = HitFeedbackCanvas.Get();
	if (!Canvas || !HeroHealth)
	{
		return;
	}

	constexpr int32 MaxLabels = 16;
	if (ActiveHitFeedback.Num() >= MaxLabels)
	{
		if (UTextBlock* Oldest = ActiveHitFeedback[0].Label.Get())
		{
			Oldest->RemoveFromParent();
		}
		ActiveHitFeedback.RemoveAt(0);
	}

	const bool bDamaged = AppliedDamage.IsSet();
	UTextBlock* Label = NewObject<UTextBlock>(Canvas);
	FSlateFontInfo Font = HeroHealth->GetHealthNumberFont();
	Font.Size = bDamaged ? 27 : 23;
	Label->SetFont(Font);
	Label->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(
		bDamaged ? FColor(255, 213, 149) : FColor(219, 217, 207))));
	Label->SetShadowColorAndOpacity(FLinearColor::FromSRGBColor(FColor(0x21, 0x1A, 0x13)));
	Label->SetShadowOffset(FVector2D(1.0, 2.0));
	Label->SetVisibility(ESlateVisibility::HitTestInvisible);
	Label->SetRenderOpacity(0.0f);

	FText Caption = LOCTEXT("EnemyAttackMiss", "MISS");
	if (bDamaged)
	{
		FNumberFormattingOptions Format;
		Format.SetUseGrouping(false).SetMaximumFractionalDigits(1);
		Caption = AppliedDamage.GetValue() < 0.1f
			? FText::Format(LOCTEXT("EnemyDamageBelowThreshold", "<{0}"), FText::AsNumber(0.1f, &Format))
			: FText::AsNumber(AppliedDamage.GetValue(), &Format);
	}
	Label->SetText(Caption);

	UCanvasPanelSlot* LabelSlot = Canvas->AddChildToCanvas(Label);
	LabelSlot->SetAutoSize(true);
	LabelSlot->SetAlignment(FVector2D(0.5, 1.0));
	LabelSlot->SetZOrder(1);

	constexpr float Lanes[] = {0.0f, -64.0f, 64.0f, -116.0f, 116.0f};
	ActiveHitFeedback.Add({Label, WorldAnchor, Lanes[NextHitFeedbackLane]});
	NextHitFeedbackLane = (NextHitFeedbackLane + 1) % UE_ARRAY_COUNT(Lanes);
}

void UCombatRootWidget::UpdateEnemyHitFeedback(float DeltaTime)
{
	if (ActiveHitFeedback.IsEmpty())
	{
		NextHitFeedbackLane = 0;
		return;
	}

	constexpr float Lifetime = 0.65f;
	const APlayerController* Controller = GetOwningPlayer();
	const UCanvasPanel* Canvas = HitFeedbackCanvas.Get();
	for (int32 Index = ActiveHitFeedback.Num() - 1; Index >= 0; --Index)
	{
		FHitFeedback& Feedback = ActiveHitFeedback[Index];
		UTextBlock* Label = Feedback.Label.Get();
		Feedback.Age += DeltaTime;
		if (!Label || !Canvas || Feedback.Age >= Lifetime)
		{
			if (Label)
			{
				Label->RemoveFromParent();
			}
			ActiveHitFeedback.RemoveAt(Index, 1, EAllowShrinking::No);
			continue;
		}

		FVector2D ScreenPosition;
		if (!Controller || !Controller->ProjectWorldLocationToScreen(Feedback.WorldAnchor, ScreenPosition))
		{
			Label->SetRenderOpacity(0.0f);
			continue;
		}

		FVector2D Position = FVector2D::ZeroVector;
		USlateBlueprintLibrary::ScreenToWidgetLocal(this, Canvas->GetCachedGeometry(), ScreenPosition, Position);
		const float Progress = Feedback.Age / Lifetime;
		CastChecked<UCanvasPanelSlot>(Label->Slot)->SetPosition(
			Position + FVector2D(Feedback.HorizontalOffset, -46.0f * Progress));
		Label->SetRenderOpacity(FMath::Min(1.0f, (1.0f - Progress) / 0.65f));
	}
}

void UCombatRootWidget::NativeDestruct()
{
	StopObservingSession();
	Super::NativeDestruct();
}

void UCombatRootWidget::RefreshHealth()
{
	if (const UCombatSession* Session = CombatSession.Get())
	{
		const FCombatParticipantHealth Health = Session->GetHeroHealthForDisplay();
		HeroHealth->SetHealth(Health.Current, Health.Maximum);
		if (const TOptional<FCombatEnemyHealthView> Target = Session->GetEnemyHealthForDisplay())
		{
			EnemyHealth->SetTarget(Target->Health.Current, Target->Health.Maximum, Target->Portrait);
		}
		else
		{
			EnemyHealth->ClearTarget();
		}
	}
}

void UCombatRootWidget::RefreshCurrencyBalance()
{
	const UCombatSession* Session = CombatSession.Get();
	if (!CurrencyBalanceText || !Session)
	{
		return;
	}
	UWidget* Indicator = CurrencyBalancePanel ? CurrencyBalancePanel.Get() : CurrencyBalanceText.Get();
	if (DisplayCurrencyID.IsNone())
	{
		Indicator->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FText Amount = FText::AsNumber(Session->GetCurrencyBalanceForDisplay(DisplayCurrencyID));
	CurrencyBalanceText->SetText(CurrencyBalancePanel && DisplayCurrencyID == ScrapCurrencyID
		? Amount
		: FText::Format(LOCTEXT("CurrencyBalance", "{0}  {1}"), FText::FromName(DisplayCurrencyID), Amount));
	Indicator->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCombatRootWidget::RefreshProgression()
{
	const UCombatSession* Session = CombatSession.Get();
	if (!Session)
	{
		return;
	}

	const FCombatProgressionSnapshot Snapshot = Session->GetProgressionForDisplay();
	const bool bFarmMode = Session->GetMode() == ECombatMode::Farm;
	const bool bStartupFailed = Snapshot.NextStageState == ECombatNextStageState::ProfileUnavailable ||
		Snapshot.NextStageState == ECombatNextStageState::InvalidConfiguration;
	const bool bEncounterFailed = Snapshot.NextStageState == ECombatNextStageState::EncounterFailed;
	if (Farm)
	{
		const bool bShowFarm = bFarmMode && !Snapshot.StageID.IsNone();
		Farm->SetVisibility(bShowFarm ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (bShowFarm)
		{
			if (ReturnToExpeditionButton)
			{
				ReturnToExpeditionButton->SetIsEnabled(bEncounterFailed || Session->CanReturnToExpedition());
				if (UTextBlock* Label = Cast<UTextBlock>(ReturnToExpeditionButton->GetContent()))
				{
					Label->SetText(bEncounterFailed ? LOCTEXT("RetryFarmEncounter", "Повторить подготовку") :
						LOCTEXT("ReturnToExpedition", "Продолжить экспедицию"));
				}
				FarmStatusText->SetText(bEncounterFailed ?
					LOCTEXT("FarmEncounterFailed", "Не удалось подготовить бой. Повтори попытку или покинь бой.") : FText::GetEmpty());
				FarmStatusText->SetVisibility(bEncounterFailed ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			}
		}
	}

	if (!Progression)
	{
		return;
	}

	if (bStartupFailed)
	{
		Progression->HideProgress();
		Progression->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		RefreshProgressStatus(Snapshot.NextStageState);
		return;
	}

	if (bFarmMode || Snapshot.StageID.IsNone() || Snapshot.RequiredClears <= 0)
	{
		Progression->HideProgress();
		Progression->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	Progression->ShowProgress(Snapshot);
	Progression->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	RefreshProgressStatus(Snapshot.NextStageState);
}

void UCombatRootWidget::RefreshProgressStatus(ECombatNextStageState State)
{
	if (RetryCombatProgressButton)
	{
		const bool bCanRetry = State == ECombatNextStageState::SaveFailed || State == ECombatNextStageState::StartFailed ||
			State == ECombatNextStageState::EnvironmentFailed || State == ECombatNextStageState::EncounterFailed;
		RetryCombatProgressButton->SetVisibility(bCanRetry ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (!CombatProgressStatusText)
	{
		return;
	}

	FText Message;
	switch (State)
	{
	case ECombatNextStageState::ExpeditionComplete:
		Message = LOCTEXT("ExpeditionComplete", "Экспедиция завершена");
		break;
	case ECombatNextStageState::Saving:
		Message = LOCTEXT("NextStageSaving", "Сохраняем прогресс…");
		break;
	case ECombatNextStageState::SaveFailed:
		Message = LOCTEXT("NextStageSaveFailed", "Не удалось сохранить победу. Повтори попытку.");
		break;
	case ECombatNextStageState::StartFailed:
		Message = LOCTEXT("NextStageStartFailed", "Не удалось подготовить следующий этап. Повтори попытку.");
		break;
	case ECombatNextStageState::EnvironmentLoading:
		Message = LOCTEXT("EnvironmentLoading", "Загружаем окружение…");
		break;
	case ECombatNextStageState::EnvironmentFailed:
		Message = LOCTEXT("EnvironmentFailed", "Не удалось загрузить арену. Повтори загрузку или покинь бой.");
		break;
	case ECombatNextStageState::EncounterFailed:
		Message = LOCTEXT("EncounterFailed", "Не удалось подготовить продолжение боя. Повтори попытку или покинь бой.");
		break;
	case ECombatNextStageState::ProfileUnavailable:
		Message = LOCTEXT("ProfileUnavailable", "Не удалось открыть профиль. Закрой игру и выбери доступный слот.");
		break;
	case ECombatNextStageState::InvalidConfiguration:
		Message = LOCTEXT("InvalidConfiguration", "Проверь правила боя, окружение, противников и награды этапа.");
		break;
	default:
		break;
	}

	CombatProgressStatusText->SetText(Message);
	CombatProgressStatusText->SetVisibility(Message.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void UCombatRootWidget::HandleRetryCombatProgress()
{
	ACombatPlayerController* Controller = GetOwningPlayer<ACombatPlayerController>();
	if (Controller && Controller->RetryCombatProgress())
	{
		return;
	}

	if (CombatProgressStatusText)
	{
		CombatProgressStatusText->SetText(LOCTEXT("CombatProgressRetryUnavailable", "Повтор сейчас недоступен. Проверь слот сохранения и настройки этапа."));
		CombatProgressStatusText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

#undef LOCTEXT_NAMESPACE
