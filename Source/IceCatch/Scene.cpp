#include "Lake.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

static UMaterialInstanceDynamic *Tint(AFisher *A, int C)
{
    auto M = UMaterialInstanceDynamic::Create(A->Paint, A);
    FLinearColor T = FLinearColor::FromSRGBColor(FColor(C >> 16, C >> 8, C));
    M->SetVectorParameterValue("Color", T);
    M->SetVectorParameterValue("BaseColor", T);
    return M;
}
void AFisher::Block(FVector P, FVector Size, int C, int K, FRotator R, bool Solid)
{
    int ID = C + (K << 24) + (Solid ? 1 << 28 : 0);
    auto &M = Groups.FindOrAdd(ID);
    if (!M)
    {
        M = NewObject<UInstancedStaticMeshComponent>(WorldArt);
        M->SetStaticMesh(Shapes[K]);
        M->SetMaterial(0, Tint(this, C));
        M->SetCollisionProfileName(Solid ? TEXT("BlockAll") : TEXT("NoCollision"));
        M->SetCanEverAffectNavigation(false);
        M->RegisterComponent();
    }
    M->AddInstance(FTransform(R, P, Size / 100.), true);
}
USceneComponent *AFisher::Part(USceneComponent *Parent, FVector P, FVector Size, int C, int K, FRotator R)
{
    auto M = NewObject<UStaticMeshComponent>(Parent->GetOwner());
    M->SetStaticMesh(Shapes[K]);
    M->SetMaterial(0, Tint(this, C));
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCastShadow(false);
    M->SetupAttachment(Parent);
    M->SetRelativeTransform(FTransform(R, P, Size / 100.));
    M->RegisterComponent();
    return M;
}
UPointLightComponent *AFisher::Glow(FVector P, FLinearColor C, float Power, float Radius)
{
    auto L = NewObject<UPointLightComponent>(WorldArt);
    L->SetWorldLocation(P);
    L->SetLightColor(C);
    L->SetIntensity(Power);
    L->SetAttenuationRadius(Radius);
    L->SetCastShadows(false);
    L->RegisterComponent();
    return L;
}
void AFisher::Hole(FVector P)
{
    auto Root = NewObject<USceneComponent>(WorldArt);
    Root->RegisterComponent();
    Root->SetWorldLocation(P);
    Rings.Add(Root);
    Part(Root, {0, 0, 1}, {114, 114, 2}, 0xb6d4da, 1);
    Part(Root, {0, 0, 3}, {98, 98, 2}, 0x04111b, 1);
    for (int i = 0; i < 18; i++)
    {
        double a = i * 2.4;
        Part(Root, {54 * cos(a), 54 * sin(a), 4}, {14, 11, 6. + i % 5}, 0xd8eeff, 2);
    }
}
void AFisher::Scene()
{
    WorldArt = GetWorld()->SpawnActor<AActor>();
    Moon = NewObject<UDirectionalLightComponent>(WorldArt);
    Moon->SetWorldRotation(FRotator(-29, 55, 0));
    Moon->SetLightColor({.55f, .74f, 1});
    Moon->SetIntensity(2);
    Moon->RegisterComponent();
    Fog = NewObject<UExponentialHeightFogComponent>(WorldArt);
    Fog->SetWorldLocation({0, 0, 300});
    Fog->SetFogDensity(.047f);
    Fog->SetFogHeightFalloff(.18f);
    Fog->SetFogInscatteringColor({.19f, .32f, .46f});
    Fog->RegisterComponent();
    FRandomStream r(457);
    auto box = [this](FVector p, FVector s, int c) { Block(p, s, c, 0, FRotator::ZeroRotator, true); };
    box({2100, 0, -60}, {19000, 19000, 120}, 0x7394a1);
    const int Snow = 0xe6f1fa, Wood = 0x663e2c, Dark = 0x251d1c;
    for (int i = 0; i < 390; i++)
    {
        float a = i * 2.4f, d = r.FRandRange(3350, 7300);
        FVector p(2000 + d * cos(a) * 1.12, d * sin(a), 0);
        float h = r.FRandRange(490, 1460);
        Block(p + FVector(0, 0, h * .32), {44, 44, h * .64}, Dark, 1, {}, true);
        for (int j = 0; j < 5; j++)
        {
            double w = h * (.41 - .057 * j);
            FVector t = p + FVector(0, 0, h * (.35 + .126 * j));
            if (d < 5200)
                for (int k = 0; k < 8; k++)
                {
                    double theta = .7854 * k + 1.81 * j + i;
                    double len = w * r.FRandRange(.48f, .78f);
                    FVector dir(cos(theta), sin(theta), 0);
                    FVector mid = t + dir * len * .51 - FVector(0, 0, h * .108 + r.FRandRange(0, 32));
                    FRotator tilt(-r.FRandRange(9, 27), theta * 57.2958, 0);
                    Block(mid, {len, w * .32, h * .052}, 0x192f35, 2, tilt);
                    Block(mid + FVector(0, 0, 14), {len * .94, w * .28, h * .046}, Snow, 2, tilt);
                }
            Block(t, {w, w, h * .36}, 0x173438, 3);
            Block(t + FVector(0, 0, h * .04), {w * .97, w * .97, h * .32}, Snow, 3);
        }
        Block(p - FVector(0, 0, 60), {1200, 1000, 360}, Snow, 2);
        if (i < 65)
            Block(p * 1.6 - FVector(0, 0, 400), {3800, 4200, r.FRandRange(2000, 5300)}, 0x899ca8, 3);
    }
    for (int i = 0; i < 160; i++)
    {
        FVector p(r.FRandRange(-2450, -450), r.FRandRange(-3100, 3100), -35);
        Block(p, {630, 480, 86}, Snow, 2);
    }
    for (int i = 0; i < 90; i++)
    {
        FVector p(r.FRandRange(250, 5000), r.FRandRange(-2650, 2650), .35);
        float a = r.FRandRange(-180, 180);
        for (int j = 0; j < 6; j++)
        {
            FRotator rot(0, a, 0);
            FVector v = rot.Vector() * r.FRandRange(30, 120);
            Block(p + v * .5, {v.Size(), 1.7, .3}, 0x375364, 0, rot);
            p += v;
            a += r.FRandRange(-42, 42);
        }
    }
    Huts = {{-1190, -470, 0}, {-1060, 1250, 0}, {-880, -1940, 0}, {3500, 2180, 0}, {4490, -1420, 0}};
    for (auto p : Huts)
    {
        auto wall = [&](FVector q, FVector s) { box(p + q, s, Wood); };
        wall({-340, 0, 150}, {24, 800, 300});
        wall({340, 0, 266}, {24, 800, 68});
        for (int sign : {-1, 1})
        {
            wall({0, sign * 394., 150}, {704, 22, 300});
            wall({340, sign * 242., 120}, {24, 314, 240});
            for (int i = 0; i < 14; i++)
            {
                Block(p + FVector(0, sign * 402, 12 + i * 22), {760, 24, 24}, i % 2 ? Wood : 0x54352b, 1, {90, 0, 0});
                for (int j : {-1, 1})
                    Block(p + FVector(j * 350, sign * 247, 12 + i * 22), {25, 25, 332}, i % 2 ? Wood : 0x54352b, 1,
                          {90, 90, 0});
            }
            for (int j = 0; j < 2; j++)
                Block(p + FVector(0, sign * 226, 410 + j * 19), {820, 522, 24}, j ? Snow : Dark, 0,
                      {0, 0, sign * 26.});
            Block(p + FVector(368, sign * 220, 158), {9, 140, 109}, Dark);
            for (int a : {-1, 1})
                for (int b : {-1, 1})
                    Block(p + FVector(375, sign * 220 + a * 32, 158 + b * 25), {7, 57, 43}, 0xffd08b);
            Glow(p + FVector(416, sign * 220, 157), {1, .38f, .085f}, 650, 420);
        }
        for (int j = 0; j < 10; j++)
            Block(p + FVector(0, 0, 309 + j * 21), {703, 800. - j * 79, 22}, Wood);
        Block(p + FVector(-130, 215, 477), {78, 78, 260}, Dark);
        Glow(p + FVector(0, 0, 183), {1, .47f, .19f}, 2200, 514);
        box(p + FVector(-185, 190, 49), {135, 118, 98}, Dark);
        Pages.Add(p + FVector(-185, 190, 105));
        Block(Pages.Last(), {44, 33, 1}, 0xffe6ae);
        for (int a : {-1, 1})
            Corners.Add(p + FVector(310, a * 505, 0));
    }
    for (int j = 0; j < 10; j++)
    {
        float a = j * .628f;
        Block(Fire + FVector(74 * cos(a), 74 * sin(a), 11), {56, 48, 35}, 0x424044, 2);
        Block(Fire + FVector(25 * cos(a), 25 * sin(a), 40), {34, 36, 64. + j * 4}, 0xff8331, 3, {12, a * 57., 0});
    }
    Glow(Fire + FVector(0, 0, 110), {1, .26f, .045f}, 5100, 950);
    for (auto p : S->Holes)
        Hole(p);
    Monster();
    Equipment();
}

void AFisher::Monster()
{
    Beast = NewObject<USceneComponent>(WorldArt);
    Beast->RegisterComponent();
    int Fur = 0x203630, Bone = 0xb3b49a;
    Part(Beast, {0, 0, 157}, {69, 92, 139}, Fur, 2, {-19, 0, 0});
    Part(Beast, {31, 0, 219}, {62, 58, 77}, Bone, 2, {-24, 0, 0});
    Part(Beast, {58, 0, 205}, {15, 39, 32}, 0x100c10, 2);
    for (int i = -4; i <= 4; i++)
        Part(Beast, {66, i * 4., 213. - abs(i)}, {4, 3, 11}, Bone, 3, {180, 0, 0});
    for (int j : {-1, 1})
    {
        Part(Beast, {57, 14. * j, 231}, {14, 17, 14}, 0x111016, 2);
        Part(Beast, {64, 14. * j, 231}, {4, 6, 6}, 0xffeb89, 2);
        Part(Beast, {14, 36. * j, 257}, {13, 16, 96}, 0x362d28, 3, {-35, 0, 21. * j});
        Part(Beast, {0, 22. * j, 61}, {28, 23, 126}, Fur, 2);
        Part(Beast, {9, 52. * j, 124}, {24, 24, 182}, Fur, 2, {12, 0, -6. * j});
        for (int k = 0; k < 4; k++)
            Part(Beast, {32. + k * 4, 61. * j, 39}, {6, 5, 50. - k * 5}, Bone, 3, {155, 0, 0});
        for (int k = 0; k < 10; k++)
            Part(Beast, {-13. + k * 4, 40. * j, 181. - k * 4}, {20, 16, 79}, Fur, 3, {202, 0, 7. * j});
    }
    Beast->SetVisibility(false, true);
}
void AFisher::Equipment()
{
    for (int i = 0; i < 4; i++)
    {
        auto G = NewObject<USceneComponent>(this);
        G->SetupAttachment(Eye);
        G->RegisterComponent();
        Gear.Add(G);
        Part(G, {17, 20, -21}, {40, 12, 12}, 0x364238, 1, {22, -5, 0});
        Part(G, {34, 18, -15}, {17, 11, 12}, 0x322522, 2);
        Part(G, {32, 14, -12}, {9, 5, 5}, 0x473633, 2);
        if (!i)
        {
            Part(G, {51, 16, -11}, {48, 3, 3}, 0x986237, 1, {14, -6, 0});
            Part(G, {93, 12, -2}, {51, 1, 1}, 0x201e1c, 1, {11, -6, 0});
            Part(G, {42, 17, -16}, {9, 9, 5}, 0x9f873b, 1, {90, 90, 0});
        }
        else if (i == 3)
            Part(G, {53, 19, 0}, {4, 4, 99}, 0x93603c, 1, {55, 0, 0});
        else
        {
            Part(G, {39, 18, -12}, {25, 7, 9}, 0x553320);
            Part(G, {52, 18, -8}, {5, 5, i == 1 ? 23. : 54.}, i == 1 ? 0xb6421c : 0x202129, 1, {90, 0, 0});
        }
        G->SetVisibility(i == 0, true);
    }
    auto Root = NewObject<USceneComponent>(WorldArt);
    Root->RegisterComponent();
    Shadow = Part(Root, {0, 0, -12}, {248, 46, 1}, 0x243d46, 2);
    Shadow->SetVisibility(false);
    for (int j = 0; j < 44; j++)
        Tracks.Add(Part(Root, {0, 0, -10}, {39, 15, 1}, 0x34494f, 2));
    Line = Part(Root, {0, 0, 0}, {1, 1, 1}, 0xe4f0ef, 1);
    Float = Part(Root, {0, 0, 0}, {6, 6, 15}, 0xff4422, 2);
}
