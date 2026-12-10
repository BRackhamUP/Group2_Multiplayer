#include "Multiplayer/ReadyUpPlayerController.h"

#include "Multiplayer/MultiplayerGameInstance.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"
#include "TimerManager.h"

// enble tick for calulaitng the player ready hold amount
AReadyUpPlayerController::AReadyUpPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AReadyUpPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// get the unreal asssigned local player to this controller
	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!LocalPlayer)
	{
		return;
	}

	// find the controllers position in unreal asssigned local player array
	const int32 LocalPlayerIndex = GetGameInstance()->GetLocalPlayers().IndexOfByKey(LocalPlayer);

	// player 1 joins automatically, delay till next tick to let the level initialise first
	if (LocalPlayerIndex == 0)
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &AReadyUpPlayerController::AutoJoinPlayerOne);
	}
}

void AReadyUpPlayerController::SetupInputComponent()
{
	APlayerController::SetupInputComponent();

	// get the local player to access the enhanced input 
	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!LocalPlayer)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

	// remove any prior mapping context first to prevent keeping an existing copy, then add the mapping context
	if (InputSubsystem && LobbyMappingContext)
	{
		InputSubsystem->RemoveMappingContext(LobbyMappingContext);
		InputSubsystem->AddMappingContext(LobbyMappingContext, 0);
	}

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);

	if (!EnhancedInputComponent)
	{
		return;
	}

	if (ReadyAction)
	{
		// begin ready hold when pressed
		EnhancedInputComponent->BindAction(ReadyAction, ETriggerEvent::Started, this, &AReadyUpPlayerController::HandleReadyPressed);

		// stop the hold if button is no longer being pressed or the action is cancelled
		EnhancedInputComponent->BindAction(ReadyAction, ETriggerEvent::Completed, this, &AReadyUpPlayerController::HandleReadyReleased);
		EnhancedInputComponent->BindAction(ReadyAction, ETriggerEvent::Canceled, this, &AReadyUpPlayerController::HandleReadyReleased);
	}

	if (UnreadyAction)
	{
		EnhancedInputComponent->BindAction(UnreadyAction, ETriggerEvent::Started, this, &AReadyUpPlayerController::HandleUnready);
	}

	if (PreviousCosmeticAction)
	{
		EnhancedInputComponent->BindAction(PreviousCosmeticAction, ETriggerEvent::Started, this, &AReadyUpPlayerController::HandlePreviousCosmetic);
	}

	if (NextCosmeticAction)
	{
		EnhancedInputComponent->BindAction(NextCosmeticAction, ETriggerEvent::Started, this, &AReadyUpPlayerController::HandleNextCosmetic);
	}

	if (NavigateCustomisationAction)
	{
		EnhancedInputComponent->BindAction(NavigateCustomisationAction, ETriggerEvent::Started, this, &AReadyUpPlayerController::HandleNavigateCustomisation);
	}

	if (RotateSpud)
	{
		EnhancedInputComponent->BindAction(RotateSpud, ETriggerEvent::Triggered, this, &AReadyUpPlayerController::HandleRotateSpud);
	}
}

void AReadyUpPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// prevetn build a spud specific controls remaining active when leaving the level
	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (LocalPlayer)
	{
		UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

		if (InputSubsystem && LobbyMappingContext)
		{
			InputSubsystem->RemoveMappingContext(LobbyMappingContext);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AReadyUpPlayerController::AutoJoinPlayerOne()
{
	UMultiplayerGameInstance* MultiplayerGameInstance = GetMultiplayerGameInstance();

	if (!MultiplayerGameInstance)
	{
		return;
	}

	// each controller has an unreal platform user id
	const FPlatformUserId PlatformUserId = GetPlatformUserId();

	if (!PlatformUserId.IsValid())
	{
		return;
	}

	// do not let it joing again if this controller already has a session player slot
	if (MultiplayerGameInstance->GetPlayerNumberForPlatformUser(PlatformUserId.GetInternalId()) != INDEX_NONE)
	{
		return;
	}

	MultiplayerGameInstance->JoinPlayer(PlatformUserId.GetInternalId());
}

int32 AReadyUpPlayerController::GetPlayerNumber() const
{
	// get the session player number assocciated eith this controller
	const FPlatformUserId PlatformUserId = GetPlatformUserId();

	if (!PlatformUserId.IsValid())
	{
		return INDEX_NONE;
	}

	const UMultiplayerGameInstance* MultiplayerGameInstance = GetMultiplayerGameInstance();

	if (!MultiplayerGameInstance)
	{
		return INDEX_NONE;
	}

	return MultiplayerGameInstance->GetPlayerNumberForPlatformUser(PlatformUserId.GetInternalId());
}

// helper method for getting the multiplayer game instance
UMultiplayerGameInstance* AReadyUpPlayerController::GetMultiplayerGameInstance() const
{
	return Cast<UMultiplayerGameInstance>(GetGameInstance());
}

void AReadyUpPlayerController::HandleReadyPressed()
{
	UMultiplayerGameInstance* MultiplayerGameInstance = GetMultiplayerGameInstance();

	if (!MultiplayerGameInstance)
	{
		return;
	}

	const FPlatformUserId PlatformUserId = GetPlatformUserId();

	if (!PlatformUserId.IsValid())
	{
		return;
	}

	const int32 PlayerNumber = GetPlayerNumber();

	// the first time the a button is pressed joins the lobby then press and hold to ready up
	if (PlayerNumber == INDEX_NONE)
	{
		MultiplayerGameInstance->JoinPlayer(PlatformUserId.GetInternalId());
		return;
	}

	// get session players to check if the player is part of the session
	const TArray<FSessionPlayerData>& SessionPlayers = MultiplayerGameInstance->GetSessionPlayers();

	// checkk they are valid players and not ready
	if (!SessionPlayers.IsValidIndex(PlayerNumber) || SessionPlayers[PlayerNumber].bReady)
	{
		return;
	}

	// begin tracking for how long they have held the ready buttton
	bHoldingReadyButton = true;
	ReadyHoldTime = 0.0f;
	ReadyHoldProgress = 0.0f;
}

void AReadyUpPlayerController::HandleReadyReleased()
{
	if (!bHoldingReadyButton)
	{
		return;
	}

	// reset the ready up progress if they release the button early
	bHoldingReadyButton = false;
	ReadyHoldTime = 0.0f;
	ReadyHoldProgress = 0.0f;
}

void AReadyUpPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// checkc they are holding ready up 
	if (!bHoldingReadyButton)
	{
		return;
	}

	const int32 PlayerNumber = GetPlayerNumber();

	// also cancel hold if they are no longer valid through disconnection or something
	if (PlayerNumber == INDEX_NONE)
	{
		bHoldingReadyButton = false;
		ReadyHoldTime = 0.0f;
		ReadyHoldProgress = 0.0f;
		return;
	}

	UMultiplayerGameInstance* MultiplayerGameInstance = GetMultiplayerGameInstance();

	if (!MultiplayerGameInstance)
	{
		return;
	}

	const TArray<FSessionPlayerData>& SessionPlayers = MultiplayerGameInstance->GetSessionPlayers();

	if (!SessionPlayers.IsValidIndex(PlayerNumber))
	{
		return;
	}

	// stop the hold if player disconnects or is already ready
	if (!SessionPlayers[PlayerNumber].bConnected || SessionPlayers[PlayerNumber].bReady)
	{
		bHoldingReadyButton = false;
		ReadyHoldTime = 0.0f;

		// keep the progress at 100% complete for players whos ready bool is true
		if (SessionPlayers[PlayerNumber].bReady)
		{
			ReadyHoldProgress = 1.0f;
		}
		else
		{
			ReadyHoldProgress = 0.0f;
		}

		return;
	}

	// increas the held time with delta seconds so the duration is consistent regardless of framerate
	ReadyHoldTime += DeltaSeconds;
	ReadyHoldProgress = FMath::Clamp(ReadyHoldTime / RequiredReadyHoldTime, 0.0f, 1.0f);

	if (ReadyHoldTime < RequiredReadyHoldTime)
	{
		return;
	}

	// ready up the player when the required hold time has been reached
	MultiplayerGameInstance->ReadyPlayer(PlayerNumber);

	bHoldingReadyButton = false;
	ReadyHoldTime = RequiredReadyHoldTime;
	ReadyHoldProgress = 1.0f;
}

void AReadyUpPlayerController::HandleUnready()
{
	const int32 PlayerNumber = GetPlayerNumber();
	UMultiplayerGameInstance* MultiplayerGameInstance = GetMultiplayerGameInstance();

	// check the player is a valis session player
	if (PlayerNumber == INDEX_NONE || !MultiplayerGameInstance)
	{
		return;
	}

	// tell the game instance ot unready the player and reset the progress
	if (MultiplayerGameInstance->UnreadyPlayer(PlayerNumber))
	{
		bHoldingReadyButton = false;
		ReadyHoldTime = 0.0f;
		ReadyHoldProgress = 0.0f;
	}
}

void AReadyUpPlayerController::HandlePreviousCosmetic()
{
	// cycle backwards throught the list
	CycleSelectedCosmetic(-1);
}

void AReadyUpPlayerController::HandleNextCosmetic()
{
	// cycle forward throught the list
	CycleSelectedCosmetic(1);
}

void AReadyUpPlayerController::CycleSelectedCosmetic(int32 Direction)
{
	const int32 PlayerNumber = GetPlayerNumber();
	UMultiplayerGameInstance* MultiplayerGameInstance = GetMultiplayerGameInstance();

	if (PlayerNumber == INDEX_NONE || !MultiplayerGameInstance)
	{
		return;
	}

	MultiplayerGameInstance->CycleCosmetic(PlayerNumber, Direction);
}

void AReadyUpPlayerController::HandleNavigateCustomisation(const FInputActionValue& Value)
{
	const int32 PlayerNumber = GetPlayerNumber();

	if (PlayerNumber == INDEX_NONE)
	{
		return;
	}

	// read the vertical navigaiton input
	const float AxisValue = Value.Get<float>();

	// ignore the little deadzone/stick drift
	if (FMath::IsNearlyZero(AxisValue))
	{
		return;
	}

	// positive input moves up and negative input moves down, game instance uses this to change the slected category 
	int32 Direction;

	if (AxisValue > 0.0f)
	{
		Direction = -1;
	}
	else
	{
		Direction = 1;
	}

	UMultiplayerGameInstance* MultiplayerGameInstance = GetMultiplayerGameInstance();

	if (!MultiplayerGameInstance)
	{
		return;
	}

	MultiplayerGameInstance->MoveCustomisationSelection(PlayerNumber, Direction);
}

void AReadyUpPlayerController::HandleRotateSpud(const FInputActionValue& Value)
{
	const int32 PlayerNumber = GetPlayerNumber();

	if (PlayerNumber == INDEX_NONE)
	{
		return;
	}

	// read the horiz input used for rotating spuds
	const float StickX = Value.Get<float>();

	// get the rotation amount for this frame and iv reversed the direction because the spuds are facing the player when costomising
	const float DeltaYaw = StickX * -120.0f * GetWorld()->GetDeltaSeconds();

	// player number and roationg amount are used by the bps to apply rotation
	RotatePreviewCharacter(PlayerNumber, DeltaYaw);
}