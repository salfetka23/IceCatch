#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "Lake.generated.h"

UCLASS()
class ALakeMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    ALakeMode();
    virtual AActor *ChoosePlayerStart_Implementation(AController *Player) override;
};
UCLASS()
class ALakeHUD : public AHUD
{
    GENERATED_BODY()
  public:
    void DrawHUD() override;
};
UCLASS()
class ULakeSave : public USaveGame
{
    GENERATED_BODY()
  public:
    UPROPERTY() int32 Money = 0;
    UPROPERTY() int32 Night = 1;
    UPROPERTY() float Time = 0;
    UPROPERTY() float HP = 100;
    UPROPERTY() float Heat = 100;
    UPROPERTY() float Power = 100;
    UPROPERTY() int32 Notes = 0;
    UPROPERTY() TArray<int32> Stock;
    UPROPERTY() TArray<int32> Species;
    UPROPERTY() TArray<float> Weight;
    UPROPERTY() TArray<float> Age;
    UPROPERTY() TArray<FVector> Holes;
    UPROPERTY() TArray<float> Options;
    UPROPERTY() TArray<FKey> Keys;
};
UCLASS()
class AFisher : public ACharacter
{
    GENERATED_BODY()
  public:
    AFisher();
    void BeginPlay() override;
    void Tick(float dt) override;
    void EndPlay(const EEndPlayReason::Type Why) override;
    UPROPERTY() ULakeSave *S;
    UPROPERTY() class UCameraComponent *Eye;
    UPROPERTY() class USpotLightComponent *Lamp;
    UPROPERTY() class UDirectionalLightComponent *Moon;
    UPROPERTY() class UExponentialHeightFogComponent *Fog;
    UPROPERTY() TArray<UStaticMesh *> Shapes;
    UPROPERTY() UMaterialInterface *Paint;
    UPROPERTY() TMap<int32, class UInstancedStaticMeshComponent *> Groups;
    UPROPERTY() TArray<USceneComponent *> Gear;
    UPROPERTY() USceneComponent *Beast;
    UPROPERTY() USceneComponent *Line;
    UPROPERTY() USceneComponent *Float;
    UPROPERTY() class UAudioComponent *Wind;
    UPROPERTY() class UAudioComponent *Drone;
    UPROPERTY() TArray<USceneComponent *> Rings;
    AActor *WorldArt = nullptr;
    APlayerController *PC = nullptr;
    TArray<FVector> Huts, Corners, Pages;
    FVector Fire = {-350, 500, 0}, Shop = {-760, -470, 0}, Target, Origin;
    int Menu = 1, Row = 0, Phase = 0, Fish = 0, Tool = 0, Bait = 0, AI = 0, Last = -1, Depth = 1;
    float Stamina = 100, Clock = 0, Timer = 0, Pull = 0, Gain = 0, Wait = 45, Threat = 0, Hit = 0, EnemyHP = 65,
          Cool = 0, MessageTime = 0, Steps = 0, Autosave = 0, Flash = 0;
    bool Light = false, Safe = false, Binding = false, Started = false, Final = false, HasSave = false;
    FString Message, Hint;
    void Scene();
    void Monster();
    void Equipment();
    void Hole(FVector P);
    void Block(FVector P, FVector Size, int Color, int Shape = 0, FRotator R = FRotator::ZeroRotator,
               bool Solid = false);
    USceneComponent *Part(USceneComponent *Parent, FVector P, FVector Size, int Color, int Shape = 0,
                          FRotator R = FRotator::ZeroRotator);
    class UPointLightComponent *Glow(FVector P, FLinearColor C, float Power, float Radius);
    void Sound(int Type, FVector Pos, float Volume = 1);
    void Tell(FString Text, float Seconds = 3);
    void Encounter(float dt);
    void Fishing(float dt);
    void Controls(float dt);
    void Save();
    void Defaults();
    int Price(int i);
    TArray<FString> Rows();
    void Select();
    UPROPERTY() class UInputMappingContext *Mapping;
    UPROPERTY() TArray<class UInputAction *> ActionsHeld;
    UPROPERTY() TArray<USceneComponent *> Tracks;
    UPROPERTY() USceneComponent *Shadow;
    int TrackIndex = 0;
    float Oddity = 24, Trail = 0, Pulse = 0;
    void MapInput();
    void SetMenu(int n);
    void Strike();
};
