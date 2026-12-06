#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "PlayerCharacterBase.generated.h"

class UInputAction;
class UInputMappingContext;
class USphereComponent;
class UPrimitiveComponent;
class AItemBase;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class AWeaponBase;

UCLASS()
class GROUP2_MULTIPLAYER_API APlayerCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	// sets default values for this character's properties
	APlayerCharacterBase();

protected:
	// called when the game starts or when spawned
	virtual void BeginPlay() override;

	// drop anything we're holding if this character is removed (e.g. falls out of the arena)
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// once a player controls this character we know which player it is, so colour the ring
	virtual void PossessedBy(AController* NewController) override;



	// coloured ring projected onto the floor under the player
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player Ring")
	TObjectPtr<UDecalComponent> RingDecal;

	// name of the colour parameter inside the ring material
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player Ring")
	FName RingColourParameterName = TEXT("RingColour");

	// height above the floor (from the bottom of the capsule) at which the ring reaches its smallest size while in the air
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player Ring", meta = (ClampMin = "1.0", Units = "cm"))
	float RingFullyShrunkHeight = 150.f;

	// this is the smallest the ring gets while in the air (1 = never shrinks)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player Ring", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RingMinScale = 0.35f;

	// flat ring mesh kept on floor under the player, its material only draws it when the
	// floor ring is hidden behind scenery, so players can still see where they are
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player Ring")
	TObjectPtr<UStaticMeshComponent> GhostRingMesh;

	// how far above the floor the ghost ring sits, stops it flickering against the floor
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player Ring", meta = (ClampMin = "0.0", Units = "cm"))
	float GhostRingFloorOffset = 2.f;

	// the input mapping context assigned in the blueprint inspector panel
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	// movement input
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	// aiming input
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> FaceDirectionAction;

	// jummp input
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	// interact input, picks up the closest weapon in range (swapping it for the held one if needed)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	// drop input, drops the held weapon in front of the player
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> DropAction;

	// use item input, calls UseItem on the held item
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> UseItemAction;


	// minimum sitck magnitude required before facing input is accepeted
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Facing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FacingDeadZone = 0.20f;

	// controls how quickyl the player rotates towards desired location
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Facing", meta = (ClampMin = "0.0"))
	float FacingInterpSpeed = 12.0f;

	// how long a jump input is remembered before landing
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Jump",
		meta = (ClampMin = "0.0"))
	float JumpBufferTime = 0.12f;






	// items inside this sphere can be picked up with interact (or swapped if a weapon is already held)
	// change the radius in the BP to tune pickup range
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item Pickup")
	TObjectPtr<USphereComponent> PickupSphere;

	// socket on the character skeletal mesh that the weapon attaches to
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item Pickup")
	FName WeaponSocketName = TEXT("WeaponSocket");

	// if the mesh has no WeaponSocket (our capsule), weapon is held at this offset from the capsule
	// (X = forward, Y = right, Z = up)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item Pickup")
	FVector HeldItemFallbackOffset = FVector(50.f, 35.f, 0.f);

	// how far above the swapped weapons old position the dropped weapon is placed (to stop colliding on swap)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item Pickup", meta = (Units = "cm"))
	float DropHeightOffset = 20.f;

	// how far in front of the player a weapon lands when dropped with the drop input.
	// pulled closer automatically if a wall is in the way
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item Pickup", meta = (ClampMin = "0.0", Units = "cm"))
	float DropForwardDistance = 80.f;

	// shows the pickup/swap prompt as on screen debug text until a proper UI widget exists
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item Pickup")
	bool bShowDebugPickupPrompt = true;

	// fists used when not holding a weapon, set to BP_Unarmed in the character BP
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	TSubclassOf<AWeaponBase> UnarmedWeaponClass;

	// called when the pickup prompt should appear/disappear (or point at a different item)
	// use GetHeldItem to decide between pickup and swap
	// build the actual prompt UI in BP from this event
	UFUNCTION(BlueprintImplementableEvent, Category = "Item Pickup")
	void OnPickupPromptChanged(bool bVisible, AItemBase* PromptItem);

	// fires when this player picks up a weapon, including swaps, the fists never trigger it
	// on a swap the old weapon is dropped AFTER this fires
	UFUNCTION(BlueprintImplementableEvent, Category = "Item Pickup")
	void OnWeaponPickedUp(AItemBase* PickedUpItem);





	// handle left stick movement
	void Move(const FInputActionValue& Value);

	// handle right stick facing
	void FaceDirection(const FInputActionValue& Value);


	// covnert 2D controller stick direciton into a world space direction based of camera yaw
	FVector GetCameraRelativeDirection(const FVector2D& Input) const;

	// update the characters facing direciton each frame
	void UpdateFacing(float DeltaTime);

	// handle jump input and allow a short buffered jump window
	void HandleJumpPressed();


	// current left stick vlaue
	FVector2D MoveInput = FVector2D::ZeroVector;

	// current right stick value
	FVector2D FaceInput = FVector2D::ZeroVector;

	// remaining time for a buffered jump request
	float JumpBufferTimer = 0.0f;



public:	

	// called every frame
	virtual void Tick(float DeltaTime) override;

	// called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintPure, Category = "Item Pickup")
	AItemBase* GetHeldItem() const { return HeldItem; }

	UFUNCTION(BlueprintPure, Category = "Item Pickup")
	bool IsHoldingItem() const { return HeldItem != nullptr; }

	// held weapon if there is one, otherwise the fists. the combat BP should always attack with this
	UFUNCTION(BlueprintPure, Category = "Combat")
	AWeaponBase* GetActiveWeapon() const;

	// false while holding an item that isnt a weapon, true when empty handed or holding a weapon
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool CanUseCombat() const;

	// destroys the held item and equips NewItem in its place
	UFUNCTION(BlueprintCallable, Category = "Item Pickup")
	bool ReplaceHeldItem(AItemBase* NewItem);

	// set the ring to any colour (for the preview in customization screen)
	UFUNCTION(BlueprintCallable, Category = "Player Ring")
	void SetRingColour(FLinearColor NewColour);

	UFUNCTION(BlueprintPure, Category = "Player Ring")
	FLinearColor GetRingColour() const { return RingColour; }

	// look up this players chosen colour in the game instance and apply it
	// called automatically on possess
	UFUNCTION(BlueprintCallable, Category = "Player Ring")
	void ApplyRingColourFromSession();

	// stops this player's ring painting on their body, cosmetics and attached actors
	// BlueprintCallable so customisation can call it again if cosmetics are added later
	UFUNCTION(BlueprintCallable, Category = "Player Ring")
	void DisableDecalsOnCharacter();

private:
	// these must be UFUNCTIONs so they can be bound with AddDynamic
	UFUNCTION()
	void OnPickupSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnPickupSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// interact pressed, pick up the closest weapon in range (swapping if one is already held)
	void HandleInteractPressed();

	// drop pressed, drop the held weapon in front of the player
	void HandleDropPressed();

	// use item pressed, tell the held item it was used
	void HandleUseItemPressed();

	// attach item to this character. This does NOT check HeldItem because callers decide when it is allowed
	bool EquipItem(AItemBase* Item);

	// equip new item and drop the current weapon where new item was
	void SwapToItem(AItemBase* NewItem);

	// every tick, keep the pickup prompt pointing at the closest weapon in range
	void UpdateNearbyItems();

	// closest valid item in range. remove any destroyed/held items from NearbyItems
	AItemBase* FindClosestNearbyItem();

	// only fires the prompt event when the prompted item or the held item actually changes
	void SetPromptedItem(AItemBase* Item);

	// every tick, shrink the ring decal with height and keep the ghost ring on the floor at the same size
	// I added a check in this function to not update when we are standing still using KINDA_SMALL_NUMBER
	void UpdateRings();

	// the weapon in this players hand (only 1 at a time)
	UPROPERTY(Transient)
	TObjectPtr<AItemBase> HeldItem;

	// spawns this players fists and attaches them, called from BeginPlay
	void SpawnUnarmedWeapon();

	// this players fists, always attached, never stored in HeldItem
	UPROPERTY(Transient)
	TObjectPtr<AWeaponBase> UnarmedWeapon;

	// items currently overlapping the pickup sphere.
	// weak pointer because they may be destroyed or picked up by someone else
	TArray<TWeakObjectPtr<AItemBase>> NearbyItems;

	// item that the pickup prompt is currently showing, null means no prompt showing
	TWeakObjectPtr<AItemBase> PromptedItem;

	// what we were holding when the prompt last updated, so pick up / swap wording stays correct
	TWeakObjectPtr<AItemBase> PromptedHeldItem;

	// a copy of the ring material for each character
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RingMaterialInstance;

	// a copy of the ghost ring material for each character, so it matches this players colour
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GhostRingMaterialInstance;

	FLinearColor RingColour = FLinearColor::White;
};
