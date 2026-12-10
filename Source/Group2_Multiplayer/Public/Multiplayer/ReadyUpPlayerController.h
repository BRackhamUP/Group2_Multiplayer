#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ReadyUpPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UMultiplayerGameInstance;
struct FInputActionValue;

// handling contorller input during build a spud
// the inout actions are passed to multiplayer instance which is managing the assignments
UCLASS()
class GROUP2_MULTIPLAYER_API AReadyUpPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AReadyUpPlayerController();

	// used for tracking how long players hold down the ready button
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "Customisation|Ready")
	float ReadyHoldProgress = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Customisation|Ready")
	bool bHoldingReadyButton = false;

protected:

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// enhanced input mapping used for build a spud
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation|Input")
	TObjectPtr<UInputMappingContext> LobbyMappingContext;

	// input actions used for controlling the build a spud cosmetic level
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation|Input")
	TObjectPtr<UInputAction> ReadyAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation|Input")
	TObjectPtr<UInputAction> UnreadyAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation|Input")
	TObjectPtr<UInputAction> PreviousCosmeticAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation|Input")
	TObjectPtr<UInputAction> NextCosmeticAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation|Input")
	TObjectPtr<UInputAction> NavigateCustomisationAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation|Input")
	TObjectPtr<UInputAction> RotateSpud;

	// bp event called when player is rotating their spud in cosmetic menu
	UFUNCTION(BlueprintImplementableEvent, Category = "Customisation")
	void RotatePreviewCharacter(int32 PlayerNumber, float DeltaYaw);

	// a configurable variable for amount of time the player needs to hold ready up
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Customisation|Ready", meta = (ClampMin = "0.1"))
	float RequiredReadyHoldTime = 3.0f;

private:
	// autommatically join player 1 to the build a spud lobby
	void AutoJoinPlayerOne();

	// handle ready button press and release
	void HandleReadyPressed();
	void HandleReadyReleased();

	// remove the players ready state
	void HandleUnready();

	// handle navigation through cosmetics
	void HandlePreviousCosmetic();
	void HandleNextCosmetic();
	void HandleNavigateCustomisation(const FInputActionValue& Value);

	// handle reading the ortation input and send the result to bp event
	void HandleRotateSpud(const FInputActionValue& Value);

	// method for cycling the cosmetic options
	void CycleSelectedCosmetic(int32 Direction);

	// find the player number associated with this controller
	int32 GetPlayerNumber() const;

	// acces the existing multiplayer game instance
	UMultiplayerGameInstance* GetMultiplayerGameInstance() const;

	// track the actual time the ready up button has been held
	float ReadyHoldTime = 0.0f;
};