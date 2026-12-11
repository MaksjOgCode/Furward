// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Связывает WBP_Root_Combat с данными сессии и передаёт контроллеру команды слотов способностей, продолжения, смены режима и выхода.
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Combat/UI/CombatAbilityTooltipAppearance.h"
#include "Combat/UI/CombatCooldownAppearance.h"
#include "CombatRootWidget.generated.h"

class UButton;
class UCanvasPanel;
class UCombatAbilitySlotButton;
class UWrapBox;
class UCombatSession;
class UCombatHeroHealthWidget;
class UCombatEnemyHealthWidget;
class UCombatProgressionWidget;
class UTextBlock;
class UTexture2D;
enum class ECombatNextStageState : uint8;

/** @brief Отображает здоровье, валюту, эффекты, кулдауны, прогресс и окна. Передаёт команды игрока контроллеру. */
UCLASS(Abstract)
class UCombatRootWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * @brief Находит элементы панели, подписывается и сразу отображает текущее состояние.
	 * @param[in] Session Сессия мира, в котором контроллер создал виджет.
	 * @return true, когда все элементы панели найдены и обновляются.
	 */
	bool ObserveSession(UCombatSession& Session);

	/** @brief Снимает подписку при выходе, удалении виджета или смене сессии. */
	void StopObservingSession();

	/** @brief Обновляет хоткеи после перестроения активных назначений Enhanced Input. */
	void RefreshAbilitySlotKeys();

protected:
	/** @brief Обновляет кулдауны, уведомление панели и подписи попаданий, пока HUD на экране. */
	void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** @brief Снимает подписку при уничтожении экранного представления. */
	void NativeDestruct() override;

private:
	/** @brief Читает состояние участников после уведомления и обновляет текст и полосы. */
	void RefreshHealth();

	/** @brief Создаёт короткую подпись в точке попадания или промаха. */
	void ShowEnemyHitFeedback(const FVector& WorldAnchor, TOptional<float> AppliedDamage);

	/** @brief Перепроецирует подписи в экран, поднимает их и удаляет по окончании анимации. */
	void UpdateEnemyHitFeedback(float DeltaTime);

	/** @brief Создаёт кнопки в AbilitySlots по числу слотов выбранного героя. */
	void RebuildAbilitySlotControls(int32 SlotCount);

	/** @brief Читает снимки слотов и обновляет иконки, доступность и подсказки. */
	void RefreshAbilitySlots();

	/** @brief Показывает или продлевает одно уведомление над панелью способностей. */
	void ShowAbilityCooldownNotice();

	/** @brief Размещает уведомление над фактическими слотами и скрывает его по сроку. */
	void UpdateAbilityCooldownNotice();

	/** @brief Передаёт индекс слота контроллеру и сразу обновляет его показания. */
	void RequestAbilitySlot(int32 SlotIndex);

	/** @brief Читает готовую сумму валюты через сессию и обновляет индикатор General. */
	void RefreshCurrencyBalance();

	/** @brief Выбирает панель режима и обновляет активный этап и доступные действия. */
	void RefreshProgression();

	/** @brief Показывает ход автоматического перехода и предлагает повтор только при ошибке. */
	void RefreshProgressStatus(ECombatNextStageState State);

	/** @brief Передаёт контроллеру повтор операции, завершившейся ошибкой. */
	UFUNCTION()
	void HandleRetryCombatProgress();

	/** @brief Показывает зафиксированный заработок и переводит ввод в окно поражения. */
	void ShowDefeat();

	/** @brief Скрывает окно поражения и возвращает фокус боевому viewport. */
	void HideDefeat();

	/** @brief Находит элементы окна поражения и подписывается на кнопку эвакуации. */
	bool BindDefeatControls();

	/** @brief Проверяет элементы подтверждения выхода и подписывается на нажатия. */
	bool BindLeaveControls();

	/** @brief Открывает модальное окно и приостанавливает бой. */
	UFUNCTION()
	void HandleOpenLeave();

	/** @brief Снимает приостановку и возвращает к прежнему столкновению. */
	UFUNCTION()
	void HandleCancelLeave();

	/** @brief Показывает ожидание и передаёт подтверждение выхода контроллеру. */
	UFUNCTION()
	void HandleConfirmLeave();

	/** @brief Запрашивает эвакуацию через общий путь сохранения перед выходом. */
	UFUNCTION()
	void HandleEvacuate();

	/** @brief Запрашивает фарм и закрывает окно поражения после подготовки нового боя. */
	UFUNCTION()
	void HandleEnterFarm();

	/** @brief Запрашивает возврат в экспедицию или повтор подготовки столкновения в фарме. */
	UFUNCTION()
	void HandleReturnToExpedition();

	/**
	 * @brief Показывает ожидание записи и блокирует кнопку до результата.
	 * @param[in,out] Action Кнопка выхода или эвакуации.
	 * @param[in,out] Status Строка состояния активного окна.
	 * @return true, если контроллер принял запрос.
	 */
	bool SubmitExit(UButton& Action, UTextBlock& Status);

	/** @brief Показывает ошибку записи в активном окне и разрешает повтор. */
	void HandleExitSaveFailed();

	/** @brief Вложенный WBP_Combat_General с именем General в дереве WBP_Root_Combat. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UUserWidget> General;

	/** @brief Идентификатор валюты, которую показывает общий боевой HUD. None скрывает индикатор. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|HUD")
	FName DisplayCurrencyID = TEXT("Scrap");

	/** @brief Общий контейнер иконки валюты и суммы. Не участвует в обработке кликов. */
	UPROPERTY(Transient)
	TObjectPtr<UWidget> CurrencyBalancePanel;

	/** @brief Число справа от иконки в панели General. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CurrencyBalanceText;

	/** @brief Общая рамка слотов, заданная в Class Defaults WBP_Root_Combat. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|HUD")
	TObjectPtr<UTexture2D> AbilitySlotFrame;

	/** @brief Ширина и высота квадрата слота до применения DPI. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|HUD", meta = (ClampMin = "32.0"))
	float AbilitySlotSize = 112.0f;

	/** @brief Настройки цифр и затемнения слотов в Class Defaults боевого HUD. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|HUD|Cooldown")
	FCombatCooldownSlotAppearance CooldownSlotAppearance;

	/** @brief Настройки сообщения над панелью при отклонении активации. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|HUD|Cooldown")
	FCombatCooldownNoticeAppearance CooldownNoticeAppearance;

	/** @brief Настройки подсказок слотов в Class Defaults боевого HUD. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|HUD|Ability Tooltip")
	FCombatAbilityTooltipAppearance AbilityTooltipAppearance;

	/** @brief Кнопки в порядке слотов героя. Их удерживает дерево панели General. */
	TArray<TWeakObjectPtr<UCombatAbilitySlotButton>> AbilityControls;

	/** @brief Контейнер динамических кнопок, заданный в WBP_Combat_General. */
	UPROPERTY(Transient)
	TObjectPtr<UWrapBox> AbilitySlotsPanel;

	/** @brief Общая подпись при отклонении команды слота во время кулдауна. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AbilityCooldownNotice;

	/** @brief Конец показа подписи в реальном времени интерфейса. */
	double AbilityCooldownNoticeUntil = 0.0;

	/** @brief Подписка на отклонение активации из-за кулдауна. */
	FDelegateHandle AbilityCooldownListener;

	/** @brief Вложенная шкала героя, получающая текущее состояние сессии. */
	UPROPERTY(Transient)
	TObjectPtr<UCombatHeroHealthWidget> HeroHealth;

	/** @brief Вложенная шкала текущей цели в панели General. */
	UPROPERTY(Transient)
	TObjectPtr<UCombatEnemyHealthWidget> EnemyHealth;

	/** @brief Вложенная панель WBP_Combat_Progression в General. */
	UPROPERTY(Transient)
	TObjectPtr<UCombatProgressionWidget> Progression;

	/** @brief Панель WBP_Combat_Farm в General, видимая в режиме Farm. */
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> Farm;

	/** @brief Команда возврата из фарма в текущую экспедицию. */
	UPROPERTY(Transient)
	TObjectPtr<UButton> ReturnToExpeditionButton;

	/** @brief Сообщение о неудавшейся подготовке возврата. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FarmStatusText;

	/** @brief Кнопка повтора записи или подготовки, доступная только при ошибке. */
	UPROPERTY(Transient)
	TObjectPtr<UButton> RetryCombatProgressButton;

	/** @brief Сообщение об ожидании, завершении экспедиции или причине повтора. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CombatProgressStatusText;

	/** @brief Модальное окно WBP_Combat_Leave в корневом HUD. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UUserWidget> LeaveConfirmation;

	/** @brief Кнопка открытия окна в General. */
	UPROPERTY(Transient)
	TObjectPtr<UButton> LeaveButton;

	/** @brief Подтверждение выхода или повтор записи. */
	UPROPERTY(Transient)
	TObjectPtr<UButton> ConfirmLeaveButton;

	/** @brief Закрывает окно и продолжает бой до принятия команды выхода. */
	UPROPERTY(Transient)
	TObjectPtr<UButton> CancelLeaveButton;

	/** @brief Вопрос, ожидание или причина ошибки записи. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LeaveStatusText;

	/** @brief Вложенный WBP_Combat_Defeat в корневом HUD. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UUserWidget> DefeatWindow;

	/** @brief Сумма скрапа из снимка поражения. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DefeatScrapAmount;

	/** @brief Показывает состояние эвакуации или ошибку входа в фарм. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> EvacuationStatusText;

	/** @brief Начинает эвакуацию или повторяет запись после ошибки. */
	UPROPERTY(Transient)
	TObjectPtr<UButton> EvacuateButton;

	/** @brief Выбирает фарм, если сессия разрешает вход после поражения. */
	UPROPERTY(Transient)
	TObjectPtr<UButton> EnterFarmButton;

	/** @brief Слабая ссылка на сессию. Её удерживает GameMode. */
	TWeakObjectPtr<UCombatSession> CombatSession;

	/** @brief Подписка на изменения здоровья участников в текущей сессии. */
	FDelegateHandle HealthListener;

	/** @brief Подписка на подтверждённые результаты атак по противнику. */
	FDelegateHandle EnemyHitFeedbackListener;

	/** @brief Холст панели General. Вложенные модальные окна располагаются над панелью. */
	TWeakObjectPtr<UCanvasPanel> HitFeedbackCanvas;

	/** @brief Подпись и снимок мировой позиции на случай немедленной замены противника. */
	struct FHitFeedback
	{
		TWeakObjectPtr<UTextBlock> Label;
		FVector WorldAnchor;
		float HorizontalOffset;
		float Age = 0.0f;
	};
	TArray<FHitFeedback> ActiveHitFeedback;

	/** @brief Смещает последовательные подписи, чтобы быстрые попадания оставались различимыми. */
	int32 NextHitFeedbackLane = 0;

	/** @brief Подписка на открытие баланса и применение валютной награды текущей сессией. */
	FDelegateHandle CurrencyListener;

	/** @brief Подписка на данные экспедиции и состояние перехода. */
	FDelegateHandle ProgressionListener;

	/** @brief Подписка на поражение героя после захвата данных об итогах. */
	FDelegateHandle DefeatListener;

	/** @brief Подписка на ошибку записи перед выходом или эвакуацией. */
	FDelegateHandle ExitSaveFailedListener;
};
