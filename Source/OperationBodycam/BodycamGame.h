#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "BodycamGame.generated.h"

class UCameraComponent; class UCapsuleComponent; class UFloatingPawnMovement; class UStaticMeshComponent;

UCLASS()
class ABodycamPawn : public APawn
{
	GENERATED_BODY()
public:
	ABodycamPawn();
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	float Health = 100.f; int32 Ammo = 30; int32 Reserve = 180; int32 Kills = 0;
	void TakeHit(float Dmg);
private:
	UPROPERTY() UCapsuleComponent* Capsule;
	UPROPERTY() UCameraComponent* Camera;
	UPROPERTY() UFloatingPawnMovement* Movement;
	UPROPERTY() UStaticMeshComponent* Gun;
	float Pitch = 0.f; float FireCooldown = 0.f; bool bFiring = false; float BobTime = 0.f;
	void MoveForward(float V); void MoveRight(float V); void Turn(float V); void LookUp(float V);
	void StartFire(); void StopFire(); void Reload(); void JumpPressed();
};

UCLASS()
class AEnemyPawn : public APawn
{
	GENERATED_BODY()
public:
	AEnemyPawn();
	virtual void Tick(float DeltaTime) override;
	float Health = 100.f; bool bDead = false;
	void TakeHit(float Dmg);
private:
	UPROPERTY() UCapsuleComponent* Capsule;
	UPROPERTY() UStaticMeshComponent* Body;
	float ShootTimer = 0.f; float StrafeDir = 1.f;
};

UCLASS()
class ABodycamGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ABodycamGameMode();
	virtual void BeginPlay() override;
	int32 EnemiesAlive = 0;
private:
	void SpawnBox(FVector Loc, FVector Scale, FLinearColor Color, bool bCollide = true);
	void SpawnLevel();
};

UCLASS()
class ABodycamHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
