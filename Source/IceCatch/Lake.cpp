#include "Lake.h"
#include "EnhancedPlayerInput.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "Sound/SoundWaveProcedural.h"

ALakeMode::ALakeMode()
{
    DefaultPawnClass = AFisher::StaticClass();
    HUDClass = ALakeHUD::StaticClass();
}
AActor *ALakeMode::ChoosePlayerStart_Implementation(AController *Player)
{
    return GetWorld()->SpawnActor<APlayerStart>(FVector(0, 0, 125), FRotator(0, 0, 0));
}
AFisher::AFisher()
{
    PrimaryActorTick.bCanEverTick = true;
    Eye = CreateDefaultSubobject<UCameraComponent>("Eye");
    Eye->SetupAttachment(GetRootComponent());
    Eye->SetRelativeLocation({0, 0, 66});
    Eye->bUsePawnControlRotation = true;
    Eye->FieldOfView = 87;
    Lamp = CreateDefaultSubobject<USpotLightComponent>("Lamp");
    Lamp->SetupAttachment(Eye);
    Lamp->SetIntensity(45000);
    Lamp->SetAttenuationRadius(2600);
    Lamp->SetOuterConeAngle(28);
    Lamp->SetInnerConeAngle(15);
    Lamp->SetVisibility(false);
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
    for (FString N : {TEXT("Cube"), TEXT("Cylinder"), TEXT("Sphere"), TEXT("Cone")})
    {
        Shapes.Add(LoadObject<UStaticMesh>(nullptr, *(TEXT("/Engine/BasicShapes/") + N + TEXT(".") + N)));
    }
    Paint =
        LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}
static const TCHAR *LakeSlot = TEXT("Winter03");
static const TCHAR *Names[] = {TEXT("Окунь"), TEXT("Плотва"), TEXT("Щука"), TEXT("Судак"),
                               TEXT("Налим"), TEXT("Лещ"),    TEXT("Сом"),  TEXT("Ледяная тень")};
static const TCHAR *Goods[] = {TEXT("Ракетница"),   TEXT("Ружьё"),     TEXT("Багор"),   TEXT("Сигналы × 5"),
                               TEXT("Патроны × 5"), TEXT("Аптечка"),   TEXT("Фонарь"),  TEXT("Батарея"),
                               TEXT("Леска"),       TEXT("Дальность"), TEXT("Катушка"), TEXT("Сигнал клёва"),
                               TEXT("Мотыль"),      TEXT("Блесна")};
static int Cost[] = {65, 180, 45, 20, 30, 25, 40, 12, 30, 25, 35, 20, 20, 35};
static int Cap[] = {1, 1, 1, 30, 30, 5, 1, 5, 3, 3, 3, 3, 3, 3};
static const TCHAR *Actions[] = {TEXT("Вперёд"), TEXT("Назад"),    TEXT("Влево"),    TEXT("Вправо"),
                                 TEXT("Бег"),    TEXT("Присесть"), TEXT("Действие"), TEXT("Фонарь"),
                                 TEXT("Бур"),    TEXT("Рюкзак"),   TEXT("Аптечка"),  TEXT("Батарея")};
void AFisher::Defaults()
{
    S = NewObject<ULakeSave>(this);
    S->Stock.Init(0, 14);
    S->Options = {.65, .85, 1, 1, 2};
    S->Keys = {EKeys::W, EKeys::S, EKeys::A, EKeys::D,   EKeys::LeftShift, EKeys::LeftControl,
               EKeys::E, EKeys::F, EKeys::R, EKeys::Tab, EKeys::H,         EKeys::B};
    S->Holes = {{490, 0, 0}, {1300, 520, 0}, {2230, -760, 0}, {3200, 1200, 0}, {3750, -70, 0}};
}
void AFisher::BeginPlay()
{
    Super::BeginPlay();
    if (FParse::Param(FCommandLine::Get(), TEXT("IceQA")))
        LakeSlot = TEXT("AutomationLake");
    Defaults();
    if (UGameplayStatics::DoesSaveGameExist(LakeSlot, 0))
        if (auto L = Cast<ULakeSave>(UGameplayStatics::LoadGameFromSlot(LakeSlot, 0)))
        {
            if (L->Stock.Num() == 14 && L->Keys.Num() == 12 && L->Options.Num() == 5 && L->Species.Num() <= 8 &&
                L->Weight.Num() == L->Species.Num() && L->Age.Num() == L->Species.Num() && L->Holes.Num() <= 10 &&
                L->Night >= 1 && L->Night <= 5 &&
                !L->Species.ContainsByPredicate([](int v) { return v < 0 || v > 7; }))
            {
                S = L;
                HasSave = true;
            }
        }
    Scene();
    Sound(0, {});
    Sound(1, {});
    UE_LOG(LogTemp, Display, TEXT("Lake ready: %d groups, %d huts"), Groups.Num(), Huts.Num());
}
void AFisher::EndPlay(const EEndPlayReason::Type Why)
{
    if (Started)
        Save();
    Super::EndPlay(Why);
}
void AFisher::Save()
{
    HasSave = UGameplayStatics::SaveGameToSlot(S, LakeSlot, 0);
    Autosave = 0;
}
void AFisher::Tell(FString T, float Duration)
{
    Message = T;
    MessageTime = Duration;
}
int AFisher::Price(int i)
{
    static int Base[] = {24, 28, 32, 49, 46, 22, 32, 115};
    return FMath::Max(5,
                      FMath::RoundToInt(Base[S->Species[i]] * S->Weight[i] * FMath::Max(.45f, 1 - S->Age[i] / 900)));
}
void AFisher::SetMenu(int n)
{
    Menu = n;
    Row = 0;
    Binding = false;
}
TArray<FString> AFisher::Rows()
{
    TArray<FString> a;
    if (Menu == 1)
        return {TEXT("Новая игра"), HasSave ? TEXT("Продолжить") : TEXT("Нет сохранения"), TEXT("Настройки"),
                TEXT("Выход")};
    if (Menu == 2)
        return {TEXT("Продолжить"), TEXT("Настройки"), TEXT("Сохранить и выйти")};
    if (Menu == 3)
    {
        a.Add(FString::Printf(TEXT("Продать улов   /   %d руб."), [&]() {
            int v = 0;
            for (int i = 0; i < S->Species.Num(); i++)
                v += Price(i);
            return v;
        }()));
        for (int i = 0; i < 14; i++)
            a.Add(FString::Printf(TEXT("%s    [%d]    %d руб."), Goods[i], S->Stock[i], Cost[i]));
    }
    if (Menu == 4)
    {
        const TCHAR *labels[] = {TEXT("Музыка"), TEXT("Звуки"), TEXT("Чувствительность"), TEXT("Яркость"),
                                 TEXT("Графика")};
        for (int i = 0; i < 5; i++)
            a.Add(FString::Printf(TEXT("%s     %.1f"), labels[i], S->Options[i]));
        for (int i = 0; i < 12; i++)
            a.Add(FString(Actions[i]) + TEXT("   /   ") + S->Keys[i].ToString());
    }
    if (Menu == 5)
    {
        for (int i = 0; i < S->Species.Num(); i++)
            a.Add(FString::Printf(TEXT("%s   %.2f кг     %d руб."), Names[S->Species[i]], S->Weight[i], Price(i)));
        for (int i = 0; i < 14; i++)
            if (S->Stock[i])
                a.Add(FString::Printf(TEXT("%s    × %d"), Goods[i], S->Stock[i]));
        if (!a.Num())
            a.Add(TEXT("Рюкзак пуст"));
    }
    if (Menu == 6)
        a.Add(TEXT("Вернуться к костру"));
    if (Menu == 7)
        a.Add(TEXT("В главное меню"));
    if (Menu == 8)
        return {TEXT("Отмена"), TEXT("Начать заново")};
    return a;
}
void AFisher::Select()
{
    auto &I = S->Stock;
    if (Menu == 8)
    {
        if (!Row)
        {
            SetMenu(1);
            return;
        }
        HasSave = false;
        Menu = 1;
        Row = 0;
    }
    if (Menu == 1 || Menu == 2)
    {
        if (Menu == 1 && Row == 0 && HasSave)
        {
            SetMenu(8);
            return;
        }
        if ((Menu == 1 && Row == 2) || (Menu == 2 && Row == 1))
        {
            SetMenu(4);
            return;
        }
        if ((Menu == 1 && Row == 3) || (Menu == 2 && Row == 2))
        {
            if (Started)
                Save();
            PC->ConsoleCommand(TEXT("quit"));
            return;
        }
        if (Menu == 1)
        {
            if (Row && !HasSave)
                return;
            if (!Row)
            {
                auto Opt = S->Options;
                auto Keys = S->Keys;
                Defaults();
                S->Options = Opt;
                S->Keys = Keys;
                for (int i = 5; i < Rings.Num(); i++)
                    Rings[i]->SetVisibility(false, true);
                Rings.SetNum(5);
                AI = Tool = Bait = Phase = 0;
                Final = Light = false;
                Wait = 55;
                Beast->SetVisibility(false, true);
                SetActorLocation({0, 0, 120});
                PC->SetControlRotation({-14, 0, 0});
            }
            if (Row)
                PC->SetControlRotation({-14, 0, 0});
            Started = true;
            Save();
            Tell(TEXT("Лунка впереди. Зажмите ЛКМ и отпустите в зелёной зоне."), 8);
        }
        SetMenu(0);
        return;
    }
    if (Menu == 4)
    {
        if (Row >= 5)
            Binding = true;
        return;
    }
    if (Menu == 6)
    {
        SetMenu(0);
        Save();
        return;
    }
    if (Menu == 7)
    {
        AI = 0;
        Beast->SetVisibility(false, true);
        Started = false;
        SetMenu(1);
        return;
    }
    if (Menu != 3)
        return;
    if (!Row)
    {
        for (int i = 0; i < S->Species.Num(); i++)
            S->Money += Price(i);
        S->Age.Reset();
        S->Species.Reset();
        S->Weight.Reset();
    }
    else
    {
        int i = Row - 1, k = i == 3 || i == 4 ? 5 : 1;
        if (I[i] + k > Cap[i])
            return Tell(TEXT("Нет места или достигнут предел"));
        if (S->Money < Cost[i])
            return Tell(TEXT("Недостаточно денег"));
        S->Money -= Cost[i];
        I[i] += k;
        if (i < 2)
            I[i + 3] = FMath::Min(30, I[i + 3] + 5);
        if (i == 6)
            Light = true;
        if (i >= 12)
            Bait = i - 11;
    }
    Save();
    Sound(3, GetActorLocation());
}

void AFisher::MapInput()
{
    auto Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
    if (!Sub)
        return;
    if (Mapping)
        Sub->RemoveMappingContext(Mapping);
    Mapping = NewObject<UInputMappingContext>(this);
    ActionsHeld.Reset();
    for (int i = 0; i < 6; i++)
    {
        auto Action = NewObject<UInputAction>(this);
        Action->ValueType = EInputActionValueType::Boolean;
        ActionsHeld.Add(Action);
        Mapping->MapKey(Action, S->Keys[i]);
    }
    Sub->AddMappingContext(Mapping, 0);
}
void AFisher::Controls(float d)
{
    auto key = [&](FKey k) { return PC->WasInputKeyJustPressed(k); };
    auto down = [&](FKey k) { return PC->IsInputKeyDown(k); };
    auto &K = S->Keys;
    auto &I = S->Stock;
    if (Menu)
    {
        if (Binding)
        {
            if (key(EKeys::Escape))
            {
                Binding = false;
                return;
            }
            TArray<FKey> keys;
            EKeys::GetAllKeys(keys);
            for (auto k : keys)
                if (key(k) && !k.IsMouseButton() && !k.IsGamepadKey() && k != EKeys::Enter && !K.Contains(k))
                {
                    K[Row - 5] = k;
                    MapInput();
                    Binding = false;
                    break;
                }
            return;
        }
        if (key(EKeys::Escape) || key(K[9]))
        {
            if (Menu == 8)
                SetMenu(1);
            else if (Menu == 4)
            {
                if (Started || HasSave)
                    Save();
                SetMenu(Started ? 2 : 1);
            }
            else if (Menu >= 2 && Menu <= 5)
                SetMenu(0);
            return;
        }
        int n = Rows().Num();
        if (key(EKeys::Up) || key(EKeys::W))
            Row = (Row + n - 1) % n;
        if (key(EKeys::Down) || key(EKeys::S))
            Row = (Row + 1) % n;
        if (Menu == 4 && Row < 5)
        {
            int dir = key(EKeys::Right) - key(EKeys::Left);
            if (dir)
            {
                auto &v = S->Options[Row];
                v = FMath::Clamp(v + dir * (Row == 4 ? 1.f : .1f), Row < 2 || Row == 4 ? 0.f : .3f,
                                 Row < 2    ? 1.f
                                 : Row == 4 ? 3.f
                                            : 2.f);
                if (Row == 4)
                {
                    auto U = GEngine->GetGameUserSettings();
                    U->SetOverallScalabilityLevel(v);
                    U->ApplyNonResolutionSettings();
                }
            }
        }
        if (key(EKeys::Enter) || key(EKeys::SpaceBar))
            Select();
        return;
    }
    if (key(EKeys::Escape))
    {
        SetMenu(2);
        return;
    }
    if (key(K[9]))
    {
        SetMenu(5);
        return;
    }
    float x, y;
    PC->GetInputMouseDelta(x, y);
    PC->AddYawInput(x * .095f * S->Options[2]);
    PC->AddPitchInput(-y * .095f * S->Options[2]);
    auto Input = Cast<UEnhancedPlayerInput>(PC->PlayerInput);
    auto active = [&](int i) {
        return (Input && ActionsHeld.IsValidIndex(i)) ? Input->GetActionValue(ActionsHeld[i]).Get<bool>()
                                                      : down(K[i]);
    };
    bool Run = active(4) && Stamina > 1;
    if (active(5))
        Crouch();
    else
        UnCrouch();
    GetCharacterMovement()->MaxWalkSpeed = Run ? 610 : 310;
    FVector f = FRotator(0, PC->GetControlRotation().Yaw, 0).Vector();
    AddMovementInput(f, active(0) - active(1));
    AddMovementInput(FVector::CrossProduct(FVector::UpVector, f), active(3) - active(2));
    bool Move = GetVelocity().Size2D() > 50;
    Stamina = FMath::Clamp(Stamina + d * (Run && Move                         ? -14
                                          : down(K[4]) && Move && Stamina > 1 ? 0
                                                                              : 10),
                           0.f, 100.f);
    if (Move && (Steps -= d) < 0)
    {
        Steps = Run ? .31 : .51;
        Sound(2, GetActorLocation(), .34);
    }
    Eye->SetRelativeLocation({0, 0, (bIsCrouched ? 32. : 66.) + (Move ? sin(Clock * 12) * 1.5 : 0)});
    if (key(K[7]))
    {
        if (I[6])
            Light = !Light;
        else
            Tell(TEXT("Купите фонарь в лавке"));
    }
    if (key(K[10]) && I[5] && S->HP < 100)
    {
        I[5]--;
        S->HP = FMath::Min(100.f, S->HP + 50);
    }
    if (key(K[11]) && I[7] && S->Power < 100)
    {
        I[7]--;
        S->Power = 100;
    }
    FVector p = GetActorLocation();
    p.Z = 0;
    Safe = false;
    Hint = TEXT("ЛКМ  заброс    •    R  бур    •    Tab  улов");
    for (auto h : Huts)
        if (abs(p.X - h.X) < 315 && abs(p.Y - h.Y) < 370)
        {
            Safe = true;
            Hint = TEXT("В укрытии");
        }
    if ((p - Fire).Size() < 300)
        Hint = TEXT("Костёр  /  здесь можно согреться");
    if ((p - Shop).Size() < 255)
        Hint = TEXT("E   Открыть лавку");
    for (auto q : Pages)
        if ((p - q).Size2D() < 160)
            Hint = TEXT("E   Прочитать листок");
    if (key(K[6]))
    {
        if ((p - Shop).Size() < 255)
        {
            Phase = 0;
            SetMenu(3);
            return;
        }
        for (int j = 0; j < Pages.Num(); j++)
            if ((p - Pages[j]).Size2D() < 160)
            {
                const TCHAR *notes[] = {TEXT("День 1. Вчера я пробурил пять лунок. Сегодня их шесть."),
                                        TEXT("Если хруст повторяет твои шаги, остановись. Услышишь ещё один."),
                                        TEXT("У него голос брата. Брат утонул в мае."),
                                        TEXT("Свет в дальнем доме горит уже девять лет. Провода сняли летом."),
                                        TEXT("Мы оставили имена на обороте. Теперь ты сможешь нас забрать.")};
                S->Notes |= 1 << j;
                Tell(notes[j], 7);
            }
    }
    if (key(K[8]))
    {
        FVector q = p + f * 145;
        if (q.X < 120 || (q - FVector(2000, 0, 0)).Size() > 2900 || Safe ||
            S->Holes.ContainsByPredicate([q](FVector a) { return (a - q).Size() < 220; }))
            Tell(TEXT("Здесь бурить нельзя"));
        else if (S->Holes.Num() >= 10)
            Tell(TEXT("Бур затупился"));
        else
        {
            Hole(q);
            S->Holes.Add(q);
            Sound(4, q);
            Wait = FMath::Min(Wait, 19.f);
        }
    }
    if (key(EKeys::Q))
        Depth = Depth % 3 + 1;
    if (key(EKeys::T))
        for (int j = 0; j < 3; j++)
        {
            Bait = (Bait + 1) % 3;
            if (!Bait || I[Bait + 11])
                break;
        }
    FKey nums[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
    for (int j = 0; j < 4; j++)
        if (key(nums[j]) && (!j || I[j - 1]))
        {
            Tool = j;
            Phase = 0;
        }
    if (key(EKeys::RightMouseButton))
        Phase = 0;
    if (Tool && key(EKeys::LeftMouseButton))
        Strike();
}
void AFisher::Fishing(float d)
{
    FVector p = GetActorLocation();
    p.Z = 0;
    auto &I = S->Stock;
    bool held = PC->IsInputKeyDown(EKeys::LeftMouseButton);
    if (!Phase)
    {
        Line->SetVisibility(false);
        Float->SetVisibility(false);
    }
    if (!Tool && !Phase && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        if (S->Species.Num() >= 8)
            return Tell(TEXT("Рюкзак полон"));
        Phase = 1;
        Timer = 0;
    }
    Timer += d;
    if (Phase == 1)
    {
        Pull = FMath::Min(1.f, Timer / 1.45f);
        FVector aim = p + FRotator(0, PC->GetControlRotation().Yaw, 0).Vector() * (90 + Pull * (910 + I[9] * 310));
        double best = 1e8;
        for (auto q : S->Holes)
            if ((q - aim).Size() < best)
            {
                Target = q;
                best = (q - aim).Size();
            }
        Gain = best < 120;
        if (!held)
        {
            if (!Gain)
            {
                Phase = 0;
                return Tell(TEXT("Мимо. Направьте взгляд к лунке и отпустите на зелёном."));
            }
            Phase = 2;
            Timer = FMath::RandRange(4.f, 10.f) /
                    (1 + .23f * (Bait ? I[11 + Bait] : 0) + .16f * (Target.X > 2000) + .15f * (S->Time > 160));
            Origin = p;
            Sound(3, Target);
        }
    }
    else if (Phase)
    {
        if ((Origin - p).Size() > 140)
        {
            Phase = 0;
            return;
        }
        if (Phase == 2)
        {
            Timer -= 2 * d;
            if (Timer <= 0)
            {
                Phase = 3;
                Timer = 0;
                Sound(3, Target, 2);
                Fish = FMath::RandRange(0, 5);
                if (Bait == 1 && FMath::FRand() < .55)
                    Fish = 5;
                if (Bait == 2 && FMath::FRand() < .55)
                    Fish = 3;
                if (Depth == 3 && FMath::FRand() < .27)
                    Fish = 6;
                if (FMath::FRand() < (S->Time > 160 ? .09 : .015))
                    Fish = 7;
            }
        }
        else if (Phase == 3)
        {
            if (held)
            {
                Phase = 4;
                Pull = .5;
                Gain = 0;
                Timer = 0;
            }
            else if (Timer > 2 + I[11] * .5)
            {
                Phase = 0;
                Tell(TEXT("Поклёвка упущена"));
            }
        }
        else
        {
            Pull += d * ((held ? .58 : -.42) + sin(Timer * 4) * (.16 + .03 * Fish)) / (1 + .22 * I[8]);
            if (Pull <= 0 || Pull >= 1)
            {
                Phase = 0;
                return Tell(Pull <= 0 ? TEXT("Рыба сорвалась") : TEXT("Леска оборвалась"));
            }
            if (Pull > .24 && Pull < .76)
                Gain += d * (1 + .25 * I[10]) / (3 + .48 * Fish);
            if (Gain >= 1)
            {
                float w = FMath::RandRange(.48f, 1.52f) * (1 + Fish * .26);
                S->Species.Add(Fish);
                S->Age.Add(0);
                S->Weight.Add(w);
                Tell(FString::Printf(TEXT("%s   %.2f кг   /   лавка у двух окон за спиной"), Names[Fish], w), 5);
                Phase = 0;
                Sound(3, p);
            }
        }
    }
    Line->SetVisibility(Phase >= 2);
    Float->SetVisibility(Phase >= 2);
    if (Phase >= 2)
    {
        FVector a = Eye->GetComponentTransform().TransformPosition({117, 10, 3});
        FVector b = Target + FVector(0, 0, 11 + sin(Clock * 11) * (Phase == 3 ? 10 : 2));
        Float->SetWorldLocation(b);
        Line->SetWorldLocation((a + b) * .5);
        Line->SetWorldRotation(FRotationMatrix::MakeFromZ(b - a).Rotator());
        Line->SetWorldScale3D({.005, .005, (a - b).Size() / 100});
    }
}

void AFisher::Strike()
{
    if (Cool > 0)
        return;
    if (Tool != 3 && S->Stock[Tool + 2] <= 0)
        return Tell(TEXT("Нет боеприпасов"));
    if (Tool != 3)
        S->Stock[Tool + 2]--;
    Cool = Tool == 1 ? .7 : Tool == 2 ? 1.2 : .49;
    Flash = .18;
    Sound(4, GetActorLocation(), 1.6);
    FVector v = Beast->GetComponentLocation() + FVector(0, 0, 155) - Eye->GetComponentLocation();
    if (AI < 2 || AI > 3 ||
        v.Size() > (Tool == 3   ? 264
                    : Tool == 1 ? 1900
                                : 2900) ||
        FVector::DotProduct(v.GetSafeNormal(), Eye->GetForwardVector()) < (Tool == 3 ? .5 : .956))
        return;
    Hit = 1.25;
    EnemyHP -= Tool == 1 ? 35 : Tool == 2 ? 68 : 22;
    if (EnemyHP <= 0)
    {
        AI = 4;
        Threat = 2;
        if (Final)
        {
            SetMenu(7);
            Final = false;
            Save();
        }
    }
}
void AFisher::Encounter(float d)
{
    FVector p = GetActorLocation();
    p.Z = 0;
    FVector q = Beast->GetComponentLocation();
    auto hide = [&]() {
        Beast->SetVisibility(false, true);
        AI = 0;
        Wait = Final ? 12 : FMath::RandRange(45.f, 88.f) - S->Night * 4;
    };
    if (Shadow->IsVisible())
    {
        Shadow->AddWorldOffset(Shadow->GetForwardVector() * d * 405);
        if ((Shadow->GetComponentLocation() - p).Size() > 850 || AI || Safe)
            Shadow->SetVisibility(false);
    }
    if (Safe)
    {
        if (AI)
            hide();
        return;
    }
    if (!AI)
    {
        if ((Oddity -= d) < 0)
        {
            Oddity = FMath::RandRange(25.f, 62.f);
            FVector behind = p - Eye->GetForwardVector() * 420;
            Sound(5, behind, .36);
            Sound(2, behind, .94);
            Shadow->SetWorldLocation(p + Eye->GetForwardVector().GetSafeNormal2D() * 490 + FVector(0, 0, .8));
            Shadow->SetWorldRotation(FRotator(0, PC->GetControlRotation().Yaw + 92, 0));
            Shadow->SetVisibility(true);
        }
        Wait -= d * (S->Time > 160 ? 1.35 : 1) * (Phase ? .98 : 1);
        if (Wait > 0)
            return;
        TArray<FVector> spots = Corners;
        spots.Append(S->Holes);
        float best = -1e9;
        int id = -1;
        for (int i = 0; i < spots.Num(); i++)
        {
            FVector v = spots[i] - p;
            if (i == Last || v.Size() < 240)
                continue;
            float score = -abs(v.Size() - 830) -
                          FVector::DotProduct(Eye->GetForwardVector(), v.GetSafeNormal()) * 410 +
                          FMath::FRand() * 380;
            if (score > best)
            {
                best = score;
                id = i;
            }
        }
        if (id < 0)
            return;
        Last = id;
        Beast->SetWorldLocation(spots[id]);
        Sound(5, spots[id]);
        AI = 1;
        Threat = Final ? 4 : 7;
        EnemyHP = Final ? 185 : 63;
        Hit = 0;
        return;
    }
    Threat -= d;
    Hit -= d;
    FVector v = (p - q).GetSafeNormal2D();
    Beast->SetWorldRotation(v.Rotation());
    if (AI == 1)
    {
        if (Threat <= 0)
        {
            AI = 2;
            Threat = 4;
            Beast->SetVisibility(true, true);
            Sound(4, q);
        }
        return;
    }
    if (AI == 4)
    {
        Beast->AddWorldOffset(-v * d * 590);
        if (Threat <= 0)
            hide();
        return;
    }
    if (Hit > 0)
        return;
    if (AI == 2 && Threat <= 0)
    {
        AI = 3;
        Threat = 24;
    }
    if (AI == 3 && Threat <= 0 && !Final)
    {
        AI = 4;
        Threat = 2;
        return;
    }
    if ((p - q).Size2D() < 135)
    {
        S->HP -= 24;
        Flash = .45;
        Sound(4, p);
        Hit = 1.65;
    }
    else
    {
        q += v * d * (AI == 2 ? 116 : 330 + S->Night * 40);
        q.Z = sin(Clock * 12) * 5;
        if (AI == 2)
            q.Z -= FMath::Max(0.f, Threat - 3) * 245;
        Beast->SetWorldLocation(q);
        if ((Trail -= d) < 0)
        {
            Trail = AI == 2 ? .59 : .26;
            USceneComponent *foot = Tracks[TrackIndex++ % Tracks.Num()];
            FVector location = q + Beast->GetRightVector() * (TrackIndex % 2 ? 17 : -17);
            location.Z = .85;
            foot->SetWorldLocationAndRotation(location, v.Rotation());
            foot->SetVisibility(true);
            Sound(2, q, .72);
        }
    }
}
void AFisher::Tick(float d)
{
    Super::Tick(d);
    PC = Cast<APlayerController>(GetController());
    if (!PC || !S)
        return;
    if (!Mapping)
        MapInput();
    d = FMath::Min(d, .1f);
    Clock += d;
    MessageTime -= d;
    if (FParse::Param(FCommandLine::Get(), TEXT("IceQA")))
    {
        auto send = [&](FKey k, bool on) {
            PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), k,
                                            on ? IE_Pressed : IE_Released, on ? 1.f : 0.f, false,
                                            FPlatformTime::Cycles64()));
        };
        auto at = [&](float t) { return Clock >= t && Clock - d < t; };
        if (at(.4))
        {
            HasSave = false;
            send(EKeys::Enter, true);
        }
        if (at(.6))
            send(EKeys::Enter, false);
        if (at(.63))
            send(EKeys::A, true);
        if (at(.8))
            send(EKeys::A, false);
        if (at(.95))
        {
            UE_LOG(LogTemp, Display, TEXT("QA movement y=%.2f"), GetActorLocation().Y);
            SetActorLocation({0, 0, 95});
            GetCharacterMovement()->StopMovementImmediately();
        }
        if (at(1))
            send(EKeys::LeftMouseButton, true);
        if (at(1.64))
            send(EKeys::LeftMouseButton, false);
        if (at(2))
            UE_LOG(LogTemp, Display, TEXT("QA cast phase=%d menu=%d"), Phase, Menu);
        if (Phase == 3 || Phase == 4)
        {
            bool want = Phase == 3 || Pull < .5;
            if (want != PC->IsInputKeyDown(EKeys::LeftMouseButton))
                send(EKeys::LeftMouseButton, want);
        }
        if (S->Age.Num() && Menu == 0 && S->Money == 0)
        {
            send(EKeys::LeftMouseButton, false);
            UE_LOG(LogTemp, Display, TEXT("QA catch fish=%d price=%d"), S->Species[0], Price(0));
            SetActorLocation(Shop + FVector(0, 0, 110));
            send(EKeys::E, true);
        }
        if (Menu == 3 && S->Age.Num())
        {
            send(EKeys::E, false);
            send(EKeys::Enter, true);
        }
        if (Menu == 3 && S->Money > 0)
        {
            auto Check = Cast<ULakeSave>(UGameplayStatics::LoadGameFromSlot(LakeSlot, 0));
            UE_LOG(LogTemp, Display, TEXT("QA sale=%d reload=%d"), S->Money, Check ? Check->Money : -1);
            SetMenu(0);
            Wait = 0;
            S->Time = 250;
            SetActorLocation({0, 0, 110});
        }
        if (AI == 1)
        {
            Threat = .001f;
            PC->SetControlRotation(
                (Beast->GetComponentLocation() + FVector(0, 0, 156) - Eye->GetComponentLocation()).Rotation());
        }
        if (Menu == 0 && AI == 2 && Threat < 2)
        {
            UE_LOG(LogTemp, Display, TEXT("QA encounter=%d pos=%s"), AI, *Beast->GetComponentLocation().ToString());
            FScreenshotRequest::RequestScreenshot(TEXT("Visitor.png"), false, false);
            SetMenu(2);
        }
        if (Clock > 25 || (Menu == 2 && AI == 2 && Threat < 2 && MessageTime < 0))
            PC->ConsoleCommand(TEXT("quit"));
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("IceSmoke")))
    {
        if (Clock > 2 && Clock - d <= 2)
            FScreenshotRequest::RequestScreenshot(TEXT("Menu.png"), false, false);
        if (Clock > 3 && Clock - d <= 3)
        {
            SetMenu(0);
            PC->SetControlRotation({-12, 0, 0});
        }
        if (Clock > 5 && Clock - d <= 5)
            FScreenshotRequest::RequestScreenshot(TEXT("Lake.png"), false, false);
        if (Clock > 6 && Clock - d <= 6)
            PC->SetControlRotation({-6, 184, 0});
        if (Clock > 7 && Clock - d <= 7)
            FScreenshotRequest::RequestScreenshot(TEXT("Village.png"), false, false);
        if (Clock > 8)
            PC->ConsoleCommand(TEXT("quit"));
    }
    Controls(d);
    float sun = 1 - FMath::SmoothStep(85.f, 184.f, S->Time) + FMath::SmoothStep(445.f, 480.f, S->Time);
    Moon->SetIntensity((.28 + sun * 2.9) * S->Options[3]);
    Fog->SetFogInscatteringColor(FLinearColor(.21, .32, .45) * (.095 + sun) * S->Options[3]);
    if (Wind)
        Wind->SetVolumeMultiplier(S->Options[1] * (AI == 1 ? 1.7 : .6));
    if (Drone)
        Drone->SetVolumeMultiplier(S->Options[0] * (AI ? 1 : .09));
    if (Wind &&
        (!Wind->IsPlaying() || CastChecked<USoundWaveProcedural>(Wind->Sound)->GetAvailableAudioByteCount() < 2200))
    {
        Wind->Stop();
        Wind->DestroyComponent();
        Sound(0, {});
    }
    if (Drone &&
        (!Drone->IsPlaying() || CastChecked<USoundWaveProcedural>(Drone->Sound)->GetAvailableAudioByteCount() < 2200))
    {
        Drone->Stop();
        Drone->DestroyComponent();
        Sound(1, {});
    }
    if (Menu == 1)
    {
        PC->SetControlRotation({-5, 165 + sin(Clock * .16) * 10, 0});
        for (auto G : Gear)
            G->SetVisibility(false, true);
        Moon->SetIntensity(.6);
        Fog->SetFogInscatteringColor({.04f, .074f, .125f});
    }
    if (Menu)
        return;
    Cool -= d;
    Flash -= d;
    auto p = GetActorLocation();
    if ((p - FVector(2000, 0, 0)).Size2D() > 3680 || p.Z < 0)
    {
        SetActorLocation({0, 0, 117});
        Tell(TEXT("В метели вы потеряли дорогу и вернулись к берегу"));
    }
    for (int j = 0; j < 4; j++)
        Gear[j]->SetVisibility(Tool == j, true);
    Gear[Tool]->SetRelativeLocation(
        {-FMath::Max(0.f, Flash) * 14, 0, sin(Clock * 2) * .24 + (Phase == 4 ? sin(Clock * 6) * 1.4 : 0)});
    S->Heat = FMath::Clamp(S->Heat + d * ((p - Fire).Size2D() < 300 ? 12
                                          : Safe                    ? 3
                                          : S->Time > 160           ? -.44
                                                                    : -.17),
                           0.f, 100.f);
    if (S->Heat < 28 && !Safe)
        Hint = TEXT("Замерзаете! К костру у лавки");
    if (S->Heat <= 0)
        S->HP -= d * 1.1;
    if ((AI || Stamina < 29 || S->Heat < 30) && (Pulse -= d) < 0)
    {
        Pulse = AI >= 2 ? .51 : .87;
        Sound(6, p);
        if (Stamina < 29 || S->Heat < 30)
            Sound(7, p, .68);
    }
    if (Light)
        S->Power = FMath::Max(0.f, S->Power - d * .47f);
    Lamp->SetVisibility(Light && S->Power > 0);
    for (auto &age : S->Age)
        age += d;
    S->Time += d;
    if (S->Time >= 480)
    {
        if (S->Night < 5)
        {
            S->Night++;
            S->Time = 0;
            Tell(TEXT("Рассвет. Лёд снова затих."));
            Save();
        }
        else if (S->Money >= 1500 && S->Stock[0] + S->Stock[1] + S->Stock[2] > 0)
        {
            S->Time = 480;
            if (!Final)
            {
                AI = 0;
                Beast->SetVisibility(false, true);
                Wait = 2;
                Final = true;
                Tell(TEXT("Последний долг. Выйдите на лёд и прогоните Смотрителя."), 10);
            }
        }
        else
        {
            S->Time = 479;
            Hint = TEXT("Нужно 1500 руб. и средство защиты");
        }
    }
    Fishing(d);
    Encounter(d);
    if (S->HP <= 0)
    {
        int n = S->Age.Num() / 2;
        S->Age.SetNum(n);
        S->Weight.SetNum(n);
        S->Species.SetNum(n);
        S->HP = S->Heat = 100;
        Phase = AI = 0;
        Wait = 50;
        Beast->SetVisibility(false, true);
        SetActorLocation({-220, 410, 110});
        SetMenu(6);
        Save();
    }
    if ((Autosave += d) > 25)
        Save();
}
void AFisher::Sound(int kind, FVector pos, float volume)
{
    auto W = NewObject<USoundWaveProcedural>(this);
    constexpr int rate = 22050;
    float duration = kind < 2 ? 60 : kind == 2 ? .24 : kind == 5 ? 4.5 : 1.1;
    W->SetSampleRate(rate);
    W->NumChannels = 1;
    W->Duration = duration;
    TArray<int16> data;
    data.SetNumUninitialized(rate * duration);
    float noise = 0, slow = 0;
    for (int i = 0; i < data.Num(); i++)
    {
        double t = double(i) / rate;
        noise = .91 * noise + .09 * FMath::FRandRange(-1.f, 1.f);
        slow = .986 * slow + .014 * noise;
        double sig = 0;
        switch (kind)
        {
        case 0:
            sig = (slow * 1.2 + noise * .12 + .008 * sin(1320 * t + 8 * sin(t))) *
                  (.52 + .28 * sin(.71 * t) + .18 * sin(.34 * t));
            break;
        case 1:
            sig = .063 * (sin(270 * t) + sin(274 * t) + sin(404 * t) + sin(541 * t) * .3);
            break;
        case 2:
            sig = (noise + slow * 4) * exp(-17 * t);
            break;
        case 3:
            sig = (noise + .21 * sin(4100 * t + 48 * sin(45 * t))) * exp(-5 * t);
            break;
        case 6:
            sig = .36 * sin(366 * t) * (exp(-25 * t) + (t > .19 ? .7 * exp(-31 * (t - .19)) : 0));
            break;
        case 7:
            sig = noise * .56 * sin(2.85 * t) * exp(-1.3 * t);
            break;
        case 4:
            sig = (slow * 6 + noise + .32 * sin(305 * t + 44 * sin(9 * t))) * exp(-5 * t);
            break;
        default:
            sig = (.12 * sin(510 * t + 56 * sin(6 * t)) + .24 * sin(196 * t) + noise * .3) *
                  sin(3.14159 * t / duration);
        }
        data[i] = FMath::Clamp(sig, -1., 1.) * 31000;
    }
    W->QueueAudio((uint8 *)data.GetData(), data.Num() * 2);
    if (kind < 2)
    {
        auto A = UGameplayStatics::SpawnSound2D(this, W, .1);
        if (kind)
            Drone = A;
        else
            Wind = A;
        if (A)
            A->bAutoDestroy = false;
    }
    else
    {
        FSoundAttenuationSettings Att;
        Att.AttenuationShapeExtents.X = 600;
        Att.FalloffDistance = 3500;
        auto A = UGameplayStatics::SpawnSoundAtLocation(this, W, pos, {}, volume * S->Options[1]);
        if (A)
        {
            A->AdjustAttenuation(Att);
            A->FadeOut(duration, 0.f, EAudioFaderCurve::Linear);
        }
    }
}

void ALakeHUD::DrawHUD()
{
    auto A = Cast<AFisher>(GetOwningPawn());
    if (!A || !A->S)
        return;
    auto S = A->S;
    float w = Canvas->SizeX, h = Canvas->SizeY, z = FMath::Min(w / 1280, h / 720);
    FLinearColor ink(.008, .025, .038, .91), ice(.67, .87, .94), gold(1, .62, .22), red(.93, .18, .09),
        white(.93, .98, 1);
    auto rect = [&](float x, float y, float a, float b, FLinearColor c) { DrawRect(c, x * z, y * z, a * z, b * z); };
    auto txt = [&](FString t, float x, float y, float s, FLinearColor c) {
        DrawText(t, c, x * z, y * z, GEngine->GetLargeFont(), s * z * 1.25f, false);
    };
    auto num = [](int n) { return FString::FromInt(n); };
    if (!A->Safe)
        for (int j = 0; j < 390; j++)
        {
            float v = FMath::Frac(j * .755f + A->Clock * (.049f + .014f * (j % 7)));
            float u = FMath::Frac(2.f + j * .37237f + .017f * A->Clock + .021f * sin(j + A->Clock * .8f));
            rect(u * w / z, v * h / z, .9f + j % 2, 1.2f + j % 3, {.85f, .95f, 1, .13f + .05f * (j % 5)});
        }
    if (A->Menu)
    {
        int m = A->Menu;
        rect(0, 0, w / z, h / z, {.001, .008, .015, .43});
        rect(46, 45, 565, 630, ink);
        rect(46, 45, 3, 630, gold);
        const TCHAR *titles[] = {TEXT(""),
                                 TEXT("ЛЕДЯНОЙ УЛОВ"),
                                 TEXT("ПАУЗА"),
                                 TEXT("ЛАВКА"),
                                 TEXT("НАСТРОЙКИ"),
                                 TEXT("РЮКЗАК"),
                                 TEXT("ЛЁД СОМКНУЛСЯ"),
                                 TEXT("РАССВЕТ"),
                                 TEXT("СТЕРЕТЬ ПРОГРЕСС?")};
        txt(TEXT("С Е В Е Р    /    6 6 °  3 3"), 86, 77, .76, gold);
        txt(titles[m], 83, 111, 1.95, white);
        if (m == 1)
            txt(TEXT("Пять ночей  /  Соберите 1 500 руб. и переживите встречу"), 86, 177, .78, ice);
        if (m == 3 || m == 5)
            txt(num(S->Money) + TEXT(" руб.    /    ") + num(S->Species.Num()) + TEXT(" из 8 рыб"), 86, 167, .84,
                gold);
        if (m == 6)
            txt(TEXT("Часть улова осталась под водой."), 86, 180, .88, ice);
        if (m == 7)
            txt(S->Notes == 31 ? TEXT("Вы назвали их имена. Озеро отпустило всех.")
                               : TEXT("Вы выбрались. Подо льдом до сих пор стучат."),
                86, 183, .8, ice);
        auto rows = A->Rows();
        int start = FMath::Max(0, A->Row - 11);
        for (int j = start; j < FMath::Min(start + 12, rows.Num()); j++)
        {
            float y = rows.Num() > 4 ? 207 + (j - start) * 32 : 278 + j * 62;
            bool sel = j == A->Row;
            if (sel)
                rect(80, y - 3, 498, rows.Num() > 4 ? 31 : 44, {.09, .19, .24, .9});
            txt(rows[j], 96, y, rows.Num() > 4 ? .9 : 1.13, sel ? gold : white);
        }
        txt(A->Binding ? TEXT("Нажмите свободную клавишу")
            : m == 4   ? TEXT("← →   изменить     Enter   назначить     Esc   назад")
                       : TEXT("↑ ↓   выбор        Enter   принять        Esc   назад"),
            87, 628, .78, ice);
    }
    else
    {
        if (A->Flash > 0)
            rect(0, 0, w / z, h / z, {1, .15, .06, A->Flash * .7f});
        if (A->AI == 1)
            for (int j = 0; j < 13; j++)
                rect(0, FMath::FRand() * 720, 1280, 2, {.6, .8, 1, .045});
        rect(33, 30, 304, 108, ink);
        txt(TEXT("НОЧЬ  ") + num(S->Night) + TEXT(" / 5      ") + num(S->Money) + TEXT(" / 1500 руб."), 49, 40, .9,
            gold);
        float stats[] = {S->HP, A->Stamina, S->Heat};
        const TCHAR *labels[] = {TEXT("Здоровье"), TEXT("Силы"), TEXT("Тепло")};
        for (int i = 0; i < 3; i++)
        {
            txt(labels[i], 49, 69 + i * 20, .66, ice);
            rect(141, 75 + i * 20, 172, 5, {.08, .14, .16});
            rect(141, 75 + i * 20, 1.72 * stats[i], 5, i ? ice : red);
        }
        rect(941, 30, 310, 78, ink);
        txt(FString::Printf(TEXT("Улов  %d/8     Свет  %d%%    %d м"), S->Age.Num(), int(S->Power), A->Depth), 960,
            43, .83, white);
        FString equip = A->Tool   ? FString(Goods[A->Tool - 1])
                        : A->Bait ? FString(Goods[A->Bait + 11])
                                  : FString(TEXT("Удочка   /   червь"));
        if (A->Tool && A->Tool < 3)
            equip += TEXT("   ") + num(S->Stock[A->Tool + 2]);
        txt(equip, 960, 72, .84, gold);
        rect(w / z / 2 - 2, h / z / 2 - 2, 4, 4, white);
        rect(365, 640, 550, 44, ink);
        txt(A->Hint, 390, 649, .87, white);
        if (A->Phase)
        {
            const TCHAR *a[] = {TEXT(""), TEXT("Отпустите на зелёном"), TEXT("Тише. Следите за поплавком…"),
                                TEXT("КЛЮЁТ   /   ЛКМ !"), TEXT("ЛКМ   /   удерживайте натяжение")};
            txt(a[A->Phase], 460, 542, 1, gold);
            if (A->Phase == 1 || A->Phase == 4)
            {
                rect(440, 580, 400, 12, ink);
                if (A->Phase == 4)
                {
                    rect(536, 580, 208, 12, ice);
                    rect(440, 599, 400 * A->Gain, 4, gold);
                }
                else if (A->Gain)
                    rect(440, 580, 400, 12, {.2, .9, .42});
                rect(440 + 400 * A->Pull, 576, 5, 21, gold);
            }
        }
        FVector2D loc;
        if (FVector::Dist2D(A->GetActorLocation(), A->Shop) < 2500 &&
            A->PC->ProjectWorldLocationToScreen(A->Shop + FVector(0, 0, 245), loc))
            txt(TEXT("ЛАВКА"), loc.X / z - 33, loc.Y / z, .9, gold);
    }
    if (A->MessageTime > 0)
    {
        rect(165, 153, 966, 41, ink);
        txt(A->Message, 185, 160, .9, gold);
    }
}
