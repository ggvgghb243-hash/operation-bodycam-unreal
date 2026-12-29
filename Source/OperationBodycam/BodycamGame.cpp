#include "BodycamGame.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

static UStaticMesh* CubeMesh() { return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); }
static void SetColor(UStaticMeshComponent* C, FLinearColor Col)
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (Base) { auto* Dyn = UMaterialInstanceDynamic::Create(Base, C); Dyn->SetVectorParameterValue(TEXT("Color"), Col); C->SetMaterial(0, Dyn); }
}

// ---------- Player ----------
ABodycamPawn::ABodycamPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(34.f, 88.f); Capsule->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = Capsule;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Capsule); Camera->SetRelativeLocation(FVector(0, 0, 64.f));
	Camera->FieldOfView = 110.f; // bodycam wide lens
	Movement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("Movement"));
	Movement->MaxSpeed = 520.f;
	Gun = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gun"));
	Gun->SetupAttachment(Camera); Gun->SetStaticMesh(CubeMesh());
	Gun->SetRelativeLocation(FVector(45.f, 18.f, -16.f)); Gun->SetRelativeScale3D(FVector(0.55f, 0.07f, 0.10f));
	Gun->SetCollisionEnabled(ECollisionEnabled::NoCollision); SetColor(Gun, FLinearColor(0.05f, 0.05f, 0.06f));
	AutoPossessPlayer = EAutoReceiveInput::Player0;
}
void ABodycamPawn::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAxis("MoveForward", this, &ABodycamPawn::MoveForward);
	Input->BindAxis("MoveRight", this, &ABodycamPawn::MoveRight);
	Input->BindAxis("Turn", this, &ABodycamPawn::Turn);
	Input->BindAxis("LookUp", this, &ABodycamPawn::LookUp);
	Input->BindAction("Fire", IE_Pressed, this, &ABodycamPawn::StartFire);
	Input->BindAction("Fire", IE_Released, this, &ABodycamPawn::StopFire);
	Input->BindAction("Reload", IE_Pressed, this, &ABodycamPawn::Reload);
	Input->BindAction("Jump", IE_Pressed, this, &ABodycamPawn::JumpPressed);
}
void ABodycamPawn::MoveForward(float V) { if (V != 0.f) AddMovementInput(GetActorForwardVector(), V); }
void ABodycamPawn::MoveRight(float V) { if (V != 0.f) AddMovementInput(GetActorRightVector(), V); }
void ABodycamPawn::Turn(float V) { AddActorLocalRotation(FRotator(0, V * 2.2f, 0)); }
void ABodycamPawn::LookUp(float V) { Pitch = FMath::Clamp(Pitch - V * 2.2f, -80.f, 80.f); Camera->SetRelativeRotation(FRotator(Pitch, 0, 0)); }
void ABodycamPawn::StartFire() { bFiring = true; }
void ABodycamPawn::StopFire() { bFiring = false; }
void ABodycamPawn::JumpPressed() { Movement->Velocity.Z = 420.f; }
void ABodycamPawn::Reload() { int32 Need = 30 - Ammo; int32 Take = FMath::Min(Need, Reserve); Ammo += Take; Reserve -= Take; }
void ABodycamPawn::TakeHit(float Dmg) { Health -= Dmg; if (Health <= 0.f) { Health = 100.f; SetActorLocation(FVector(0, 0, 200.f)); } }
void ABodycamPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	// gravity for floating movement
	Movement->Velocity.Z -= 980.f * DeltaTime;
	if (GetActorLocation().Z < 110.f && Movement->Velocity.Z < 0.f) Movement->Velocity.Z = 0.f;
	// bodycam bob/sway
	BobTime += DeltaTime * (GetVelocity().Size2D() > 50.f ? 9.f : 1.5f);
	Camera->SetRelativeLocation(FVector(0, FMath::Sin(BobTime * 0.5f) * 1.2f, 64.f + FMath::Sin(BobTime) * 1.6f));
	FireCooldown -= DeltaTime;
	if (bFiring && FireCooldown <= 0.f && Ammo > 0)
	{
		FireCooldown = 0.11f; Ammo--;
		FVector Start = Camera->GetComponentLocation();
		FVector End = Start + Camera->GetForwardVector() * 8000.f;
		FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(this);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
		{
			DrawDebugLine(GetWorld(), Start + Camera->GetForwardVector() * 60.f, Hit.Location, FColor::Yellow, false, 0.05f, 0, 1.2f);
			if (auto* Enemy = Cast<AEnemyPawn>(Hit.GetActor()))
			{
				bool bHead = Hit.Location.Z > Enemy->GetActorLocation().Z + 55.f;
				Enemy->TakeHit(bHead ? 100.f : 34.f);
				if (Enemy->bDead) Kills++;
			}
		}
		Pitch = FMath::Clamp(Pitch + 0.35f, -80.f, 80.f); // recoil
	}
	if (Ammo == 0 && Reserve > 0) Reload();
}

// ---------- Enemy ----------
AEnemyPawn::AEnemyPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(34.f, 88.f); Capsule->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = Capsule;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Capsule); Body->SetStaticMesh(CubeMesh());
	Body->SetRelativeScale3D(FVector(0.55f, 0.45f, 1.7f)); SetColor(Body, FLinearColor(0.12f, 0.14f, 0.10f));
}
void AEnemyPawn::TakeHit(float Dmg)
{
	if (bDead) return; Health -= Dmg;
	if (Health <= 0.f) { bDead = true; SetActorRotation(FRotator(90.f, GetActorRotation().Yaw, 0)); SetActorLocation(GetActorLocation() + FVector(0, 0, -70.f)); Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
}
void AEnemyPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDead) return;
	APawn* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!Player) return;
	FVector ToPlayer = Player->GetActorLocation() - GetActorLocation(); ToPlayer.Z = 0;
	float Dist = ToPlayer.Size();
	SetActorRotation(ToPlayer.Rotation());
	if (Dist > 700.f && Dist < 4500.f) AddActorWorldOffset(ToPlayer.GetSafeNormal() * 260.f * DeltaTime, true);
	else if (Dist <= 700.f) AddActorWorldOffset(GetActorRightVector() * StrafeDir * 140.f * DeltaTime, true);
	if (FMath::FRand() < DeltaTime * 0.3f) StrafeDir *= -1.f;
	ShootTimer -= DeltaTime;
	if (Dist < 2600.f && ShootTimer <= 0.f)
	{
		ShootTimer = FMath::FRandRange(0.7f, 1.4f);
		FVector Start = GetActorLocation() + FVector(0, 0, 50.f);
		FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(this);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Start, Player->GetActorLocation() + FVector(0, 0, 40.f), ECC_Visibility, Params))
		{
			DrawDebugLine(GetWorld(), Start, Hit.Location, FColor::Red, false, 0.06f, 0, 1.f);
			if (auto* P = Cast<ABodycamPawn>(Hit.GetActor())) P->TakeHit(FMath::FRandRange(4.f, 9.f));
		}
	}
}

// ---------- GameMode / Level ----------
ABodycamGameMode::ABodycamGameMode()
{
	DefaultPawnClass = ABodycamPawn::StaticClass();
	HUDClass = ABodycamHUD::StaticClass();
}
void ABodycamGameMode::SpawnBox(FVector Loc, FVector Scale, FLinearColor Color, bool bCollide)
{
	AActor* A = GetWorld()->SpawnActor<AActor>(Loc, FRotator::ZeroRotator);
	auto* Mesh = NewObject<UStaticMeshComponent>(A);
	Mesh->SetStaticMesh(CubeMesh()); Mesh->SetRelativeScale3D(Scale);
	Mesh->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	A->SetRootComponent(Mesh); Mesh->RegisterComponent(); SetColor(Mesh, Color);
}
void ABodycamGameMode::BeginPlay()
{
	Super::BeginPlay();
	SpawnLevel();
	if (auto* PC = GetWorld()->GetFirstPlayerController()) { PC->bShowMouseCursor = false; PC->SetInputMode(FInputModeGameOnly()); }
	if (APawn* P = UGameplayStatics::GetPlayerPawn(GetWorld(), 0)) P->SetActorLocation(FVector(0, 0, 200.f));
}
void ABodycamGameMode::SpawnLevel()
{
	// ground + perimeter
	SpawnBox(FVector(0, 0, -50), FVector(80, 80, 1), FLinearColor(0.16f, 0.16f, 0.17f));
	SpawnBox(FVector(0, 4000, 300), FVector(80, 1, 6), FLinearColor(0.35f, 0.33f, 0.30f));
	SpawnBox(FVector(0, -4000, 300), FVector(80, 1, 6), FLinearColor(0.35f, 0.33f, 0.30f));
	SpawnBox(FVector(4000, 0, 300), FVector(1, 80, 6), FLinearColor(0.35f, 0.33f, 0.30f));
	SpawnBox(FVector(-4000, 0, 300), FVector(1, 80, 6), FLinearColor(0.35f, 0.33f, 0.30f));
	// abandoned buildings (enterable shells: walls with door gaps)
	const FVector Houses[] = { FVector(1500, 1200, 0), FVector(-1600, 1400, 0), FVector(1700, -1500, 0), FVector(-1500, -1600, 0), FVector(0, 2600, 0) };
	const FLinearColor WallCols[] = { FLinearColor(0.55f,0.48f,0.40f), FLinearColor(0.45f,0.38f,0.34f), FLinearColor(0.50f,0.44f,0.38f), FLinearColor(0.40f,0.40f,0.42f), FLinearColor(0.52f,0.42f,0.36f) };
	for (int32 i = 0; i < 5; i++)
	{
		FVector H = Houses[i]; FLinearColor C = WallCols[i];
		SpawnBox(H + FVector(0, 500, 300), FVector(10, 0.4f, 6), C);
		SpawnBox(H + FVector(-350, -500, 300), FVector(3, 0.4f, 6), C);
		SpawnBox(H + FVector(350, -500, 300), FVector(3, 0.4f, 6), C);
		SpawnBox(H + FVector(0, -500, 520), FVector(4, 0.4f, 1.6f), C); // lintel over door
		SpawnBox(H + FVector(-500, 0, 300), FVector(0.4f, 10, 6), C);
		SpawnBox(H + FVector(500, 0, 300), FVector(0.4f, 10, 6), C);
		SpawnBox(H + FVector(0, 0, 630), FVector(10.6f, 10.6f, 0.4f), FLinearColor(0.25f, 0.16f, 0.13f)); // roof
		SpawnBox(H + FVector(-200, 100, 60), FVector(2, 1, 1.2f), FLinearColor(0.30f, 0.24f, 0.18f)); // furniture/crate
		SpawnBox(H + FVector(220, -150, 60), FVector(1.6f, 1.6f, 1.2f), FLinearColor(0.28f, 0.28f, 0.30f));
	}
	// street cover: containers, crates, wrecked cars (body+cabin)
	for (int32 i = 0; i < 8; i++)
	{
		float X = -2800.f + i * 800.f;
		SpawnBox(FVector(X, (i % 2 ? 700.f : -700.f), 130), FVector(6, 2.4f, 2.6f), FLinearColor(0.20f, 0.28f, 0.36f));
		SpawnBox(FVector(X + 300, (i % 2 ? -300.f : 300.f), 60), FVector(1.2f, 1.2f, 1.2f), FLinearColor(0.42f, 0.34f, 0.24f));
	}
	for (int32 i = 0; i < 3; i++)
	{
		FVector Car(-1800.f + i * 1800.f, (i % 2 ? 250.f : -250.f), 0);
		SpawnBox(Car + FVector(0, 0, 55), FVector(4.4f, 1.9f, 0.8f), FLinearColor(0.35f, 0.12f, 0.10f));
		SpawnBox(Car + FVector(-20, 0, 125), FVector(2.2f, 1.7f, 0.7f), FLinearColor(0.10f, 0.12f, 0.16f));
	}
	// enemies
	const FVector Spawns[] = { FVector(1200, 600, 150), FVector(-1200, 900, 150), FVector(1800, -900, 150), FVector(-1800, -1000, 150), FVector(600, 2200, 150), FVector(-600, -2200, 150), FVector(2400, 1800, 150), FVector(-2400, 200, 150), FVector(0, -1400, 150) };
	for (auto& S : Spawns) { GetWorld()->SpawnActor<AEnemyPawn>(S, FRotator::ZeroRotator); EnemiesAlive++; }
	// sun + sky
	AActor* Sun = GetWorld()->SpawnActor<AActor>(FVector(0, 0, 3000), FRotator(-50.f, 40.f, 0));
	auto* Light = NewObject<UDirectionalLightComponent>(Sun);
	Sun->SetRootComponent(Light); Light->RegisterComponent(); Light->SetIntensity(3.f);
}

// ---------- HUD ----------
void ABodycamHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;
	float W = Canvas->SizeX, H = Canvas->SizeY;
	// crosshair
	DrawLine(W/2 - 10, H/2, W/2 + 10, H/2, FLinearColor::White, 1.5f);
	DrawLine(W/2, H/2 - 10, W/2, H/2 + 10, FLinearColor::White, 1.5f);
	// vignette bars (bodycam)
	DrawRect(FLinearColor(0,0,0,0.55f), 0, 0, W, 26); DrawRect(FLinearColor(0,0,0,0.55f), 0, H - 26, W, 26);
	UFont* Font = GEngine->GetSmallFont();
	DrawText(TEXT("● REC  BODYCAM 01"), FLinearColor::Red, 24, 34, Font, 1.4f);
	if (auto* P = Cast<ABodycamPawn>(GetOwningPawn()))
	{
		DrawText(FString::Printf(TEXT("HP %d"), FMath::RoundToInt(P->Health)), FLinearColor::White, 24, H - 70, Font, 1.6f);
		DrawText(FString::Printf(TEXT("%d / %d"), P->Ammo, P->Reserve), FLinearColor::White, W - 150, H - 70, Font, 1.8f);
		DrawText(FString::Printf(TEXT("KILLS %d / 9  -  CLEAR THE AREA"), P->Kills), FLinearColor::White, 24, 62, Font, 1.3f);
		if (P->Kills >= 9) DrawText(TEXT("AREA CLEARED"), FLinearColor::Green, W/2 - 90, H/2 - 80, Font, 2.5f);
	}
}
