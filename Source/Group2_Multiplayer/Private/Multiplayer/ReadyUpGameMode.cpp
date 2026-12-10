#include "Multiplayer/ReadyUpGameMode.h"

#include "Multiplayer/MultiplayerGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

// constructor
AReadyUpGameMode::AReadyUpGameMode()
{
	DefaultPawnClass = nullptr;
}

void AReadyUpGameMode::BeginPlay()
{
	Super::BeginPlay();

	// get the multiplayer game instance which handles the storing of current players and controller assignments
	UMultiplayerGameInstance* MultiplayerGameInstance = Cast<UMultiplayerGameInstance>(GetGameInstance());

	if (MultiplayerGameInstance)
	{
		// refresh the player assignments when build a spud starts
		MultiplayerGameInstance->ResetSession();
	}

	CheckStartConditions();

	// use the world timer to constantly chekc for player connections and ready up states
	GetWorldTimerManager().SetTimer(StateCheckTimerHandle, this, &AReadyUpGameMode::CheckStartConditions, StateCheckInterval, true);
}

void AReadyUpGameMode::CheckStartConditions()
{
	// get the multiplayer game instance
	UMultiplayerGameInstance* MultiplayerGameInstance = Cast<UMultiplayerGameInstance>(GetGameInstance());

	// safety chekc
	if (!MultiplayerGameInstance)
	{
		return;
	}

	// use the synchronise controller method fromt he game instance to handle dyncamic connection/disconnections and player assignments
	MultiplayerGameInstance->SynchroniseControllers();

	// ready up conditional checks for player count and ready state
	const bool bEnoughPlayers = MultiplayerGameInstance->GetJoinedPlayerCount() >= MinimumPlayers;
	const bool bEveryoneReady = MultiplayerGameInstance->AreAllJoinedPlayersReady();

	// only start count down when conditions are met 
	if (bEnoughPlayers && bEveryoneReady)
	{
		if (!bCountdownActive)
		{
			StartCountdown();
		}

		return;
	}

	// cancel the countdown if a player unreadys
	if (bCountdownActive)
	{
		CancelCountdown();
	}
}

void AReadyUpGameMode::StartCountdown()
{
	// check count down hasnt started already
	if (bCountdownActive)
	{
		return;
	}

	// set count down active
	bCountdownActive = true;
	CountdownRemaining = CountdownDuration;

	// tell the bps the countodwn has started for ui
	OnCountdownChanged.Broadcast(CountdownRemaining);

	// advance timer every second
	GetWorldTimerManager().SetTimer(CountdownTimerHandle, this, &AReadyUpGameMode::AdvanceCountdown, 1.0f, true);
}

void AReadyUpGameMode::AdvanceCountdown()
{
	// return if count down is not active 
	if (!bCountdownActive)
	{
		return;
	}

	// reduce the timer by 1 seocnd
	--CountdownRemaining;

	// when count down hits 0 travel to gameplay
	if (CountdownRemaining <= 0)
	{
		GetWorldTimerManager().ClearTimer(CountdownTimerHandle);
		bCountdownActive = false;
		TravelToGameplayLevel();
		return;
	}

	// let the bps know the countdown changed
	OnCountdownChanged.Broadcast(CountdownRemaining);
}

void AReadyUpGameMode::CancelCountdown()
{
	// if the count down is nto active then return
	if (!bCountdownActive)
	{
		return;
	}

	// stop the timer
	GetWorldTimerManager().ClearTimer(CountdownTimerHandle);

	// reset the countdown 
	bCountdownActive = false;
	CountdownRemaining = 0;

	// let the bps know to remove ui etc
	OnCountdownCancelled.Broadcast();
}

void AReadyUpGameMode::TravelToGameplayLevel()
{
	// check the level name has been set first then open this level
	if (!GameplayLevelName.IsNone())
	{
		UGameplayStatics::OpenLevel(this, GameplayLevelName);
	}
}

// state check for count down being active
bool AReadyUpGameMode::IsCountdownActive() const
{
	return bCountdownActive;
}

// getter for remaining seconds
int32 AReadyUpGameMode::GetCountdownRemaining() const
{
	return CountdownRemaining;
}