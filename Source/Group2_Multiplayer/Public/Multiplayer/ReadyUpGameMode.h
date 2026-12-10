#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Delegates/DelegateCombinations.h"
#include "ReadyUpGameMode.generated.h"

// events used to notify blueprint implementation for ready up countdown
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCustomisationCountdownChanged, int32, SecondsRemaining);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCustomisationCountdownCancelled);

// handling the ready up process before entering the arena
UCLASS()
class GROUP2_MULTIPLAYER_API AReadyUpGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AReadyUpGameMode();

	// bp event triggered when the count down value changes
	UPROPERTY(BlueprintAssignable, Category = "Customisation|Events")
	FOnCustomisationCountdownChanged OnCountdownChanged;

	// bp event triggered when count down cancelled
	UPROPERTY(BlueprintAssignable, Category = "Customisation|Events")
	FOnCustomisationCountdownCancelled OnCountdownCancelled;

	// bp checks for whether count down is currently active
	UFUNCTION(BlueprintPure, Category = "Customisation")
	bool IsCountdownActive() const;

	// returning the remaining countdown time for ui and bp logic
	UFUNCTION(BlueprintPure, Category = "Customisation")
	int32 GetCountdownRemaining() const;

protected:
	virtual void BeginPlay() override;

	// minimum players needed before the countdown to begin can occur
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation", meta = (ClampMin = "2", ClampMax = "4"))
	int32 MinimumPlayers = 2;

	// countdown duration all players must be ready for before entering gameplay
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation", meta = (ClampMin = "1"))
	int32 CountdownDuration = 3;

	// how often controller conneciton is being checked for connection/disconneciton and ready up state
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation", meta = (ClampMin = "0.1"))
	float StateCheckInterval = 0.25f;

	// the level that is loaded when ready up countdown finishes
	// this level name can be changed in the BP_GM_Buildaspud defaults
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation")
	FName GameplayLevelName;

private:
	// refresh the controller assignments and check the countdown state
	void CheckStartConditions();

	// begin the countdown
	void StartCountdown();

	// reducing the countdown timer by 1 and entering gameplay at 0
	void AdvanceCountdown();

	// stop adn reset countdown timer for when player unready
	void CancelCountdown();

	// opening the gameplay level 
	void TravelToGameplayLevel();

	bool bCountdownActive = false;
	int32 CountdownRemaining = 0;

	// used for chekcing the controller and ready states
	FTimerHandle StateCheckTimerHandle;

	// timer for advancing the countdown
	FTimerHandle CountdownTimerHandle;
};