// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Учитывает валюты и прогресс в одной операции профиля и проверяет загружаемый снимок.
 */

#include "Profile/FurwardProfileSubsystem.h"

bool UFurwardProfileSubsystem::TryRecordExpeditionClear(FName StageID, const FGuid& EncounterID,
	const TMap<FName, int64>& CurrencyRewards)
{
	if (!CanRecordEncounter(StageID, EncounterID, CurrencyRewards))
	{
		return false;
	}

	int32& ClearCount = Progress.ExpeditionClearsByStage.FindOrAdd(StageID);
	if (ClearCount >= RequiredExpeditionClears)
	{
		return false;
	}

	++ClearCount;
	ApplyVictory(EncounterID, CurrencyRewards);
	return true;
}

bool UFurwardProfileSubsystem::TryRecordFarmVictory(FName StageID, const FGuid& EncounterID,
	const TMap<FName, int64>& CurrencyRewards)
{
	if (!CanRecordEncounter(StageID, EncounterID, CurrencyRewards))
	{
		return false;
	}

	++Progress.FarmVictoryCount;
	ApplyVictory(EncounterID, CurrencyRewards);
	return true;
}

int64 UFurwardProfileSubsystem::GetCurrencyBalance(FName CurrencyID) const
{
	return Progress.CurrencyBalances.FindRef(CurrencyID);
}

bool UFurwardProfileSubsystem::TryCreditCurrencyShare(FName CurrencyID, int64 BaseAmount, int32 Percent, int64& WholeGranted)
{
	WholeGranted = 0;
	if (CurrencyID.IsNone() || BaseAmount <= 0 || Percent < 1 || Percent > 100 || Progress.Revision == MAX_int64)
	{
		return false;
	}

	// Делим исходную сумму до умножения, чтобы поддержать весь диапазон int64.
	const int32 Hundredths = int32(BaseAmount % 100) * Percent + Progress.CurrencyHundredths.FindRef(CurrencyID);
	const int64 WholeUnits = (BaseAmount / 100) * Percent + Hundredths / 100;
	const int32 Remainder = Hundredths % 100;
	const int64 Balance = GetCurrencyBalance(CurrencyID);
	if (WholeUnits > MAX_int64 - Balance)
	{
		return false;
	}

	if (WholeUnits > 0)
	{
		Progress.CurrencyBalances.Add(CurrencyID, Balance + WholeUnits);
	}
	if (Remainder > 0)
	{
		Progress.CurrencyHundredths.Add(CurrencyID, Remainder);
	}
	else
	{
		Progress.CurrencyHundredths.Remove(CurrencyID);
	}
	WholeGranted = WholeUnits;
	++Progress.Revision;
	return true;
}

int32 UFurwardProfileSubsystem::GetExpeditionClearCount(FName StageID) const
{
	return Progress.ExpeditionClearsByStage.FindRef(StageID);
}

bool UFurwardProfileSubsystem::IsExpeditionClearComplete(FName StageID) const
{
	return GetExpeditionClearCount(StageID) >= RequiredExpeditionClears;
}

bool UFurwardProfileSubsystem::TryCompleteExpeditionStage(FName StageID, const FGuid& EncounterID,
	const TMap<FName, int64>& CurrencyRewards)
{
	if (!CanRecordEncounter(StageID, EncounterID, CurrencyRewards) ||
		!IsExpeditionClearComplete(StageID) || IsExpeditionStageCompleted(StageID))
	{
		return false;
	}

	Progress.CompletedExpeditionStages.Add(StageID);
	ApplyVictory(EncounterID, CurrencyRewards);
	return true;
}

bool UFurwardProfileSubsystem::IsExpeditionStageCompleted(FName StageID) const
{
	return Progress.CompletedExpeditionStages.Contains(StageID);
}

FFurwardProfileSnapshot UFurwardProfileSubsystem::CreateSnapshot() const
{
	return Progress;
}

bool UFurwardProfileSubsystem::SetActiveExpeditionStage(FName StageID)
{
	if (StageID.IsNone() || StageID == Progress.ActiveExpeditionStage || Progress.Revision == MAX_int64)
	{
		return false;
	}

	Progress.ActiveExpeditionStage = StageID;
	++Progress.Revision;
	return true;
}

bool UFurwardProfileSubsystem::TryRestoreSnapshot(const FFurwardProfileSnapshot& Snapshot)
{
	// Победа добавляет EncounterID, а выбор этапа также может увеличить ревизию.
	int64 VictoryCount = Snapshot.CompletedExpeditionStages.Num();
	for (const TPair<FName, int32>& Stage : Snapshot.ExpeditionClearsByStage)
	{
		if (Stage.Key.IsNone() || Stage.Value < 0 || Stage.Value > RequiredExpeditionClears)
		{
			return false;
		}
		VictoryCount += Stage.Value;
	}

	const int64 RecordedVictories = Snapshot.RecordedEncounterIDs.Num();
	if (Snapshot.Revision < RecordedVictories || VictoryCount > RecordedVictories ||
		Snapshot.FarmVictoryCount != RecordedVictories - VictoryCount)
	{
		return false;
	}

	for (const TPair<FName, int64>& Currency : Snapshot.CurrencyBalances)
	{
		if (Currency.Key.IsNone() || Currency.Value <= 0)
		{
			return false;
		}
	}

	for (const FName StageID : Snapshot.CompletedExpeditionStages)
	{
		if (Snapshot.ExpeditionClearsByStage.FindRef(StageID) != RequiredExpeditionClears)
		{
			return false;
		}
	}

	for (const FGuid& EncounterID : Snapshot.RecordedEncounterIDs)
	{
		if (!EncounterID.IsValid())
		{
			return false;
		}
	}

	for (const TPair<FName, int32>& Currency : Snapshot.CurrencyHundredths)
	{
		if (Currency.Key.IsNone() || Currency.Value <= 0 || Currency.Value >= 100)
		{
			return false;
		}
	}

	Progress = Snapshot;
	return true;
}

bool UFurwardProfileSubsystem::CanRecordEncounter(FName StageID, const FGuid& EncounterID,
	const TMap<FName, int64>& CurrencyRewards) const
{
	if (StageID.IsNone() || !EncounterID.IsValid() || Progress.RecordedEncounterIDs.Contains(EncounterID) ||
		Progress.Revision == MAX_int64)
	{
		return false;
	}

	for (const TPair<FName, int64>& Currency : CurrencyRewards)
	{
		if (Currency.Key.IsNone() || Currency.Value <= 0 || Currency.Value > MAX_int64 - GetCurrencyBalance(Currency.Key))
		{
			return false;
		}
	}
	return true;
}

void UFurwardProfileSubsystem::ApplyVictory(const FGuid& EncounterID, const TMap<FName, int64>& CurrencyRewards)
{
	for (const TPair<FName, int64>& Currency : CurrencyRewards)
	{
		Progress.CurrencyBalances.FindOrAdd(Currency.Key) += Currency.Value;
	}
	Progress.RecordedEncounterIDs.Add(EncounterID);
	++Progress.Revision;
}
