// Author the local Shield Link observer.
#include "LinkAuthor.h"
#include "Camera/PlayerCameraManager.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "EdGraphSchema_K2.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetInternationalizationLibrary.h"
#include "K2Node_BreakStruct.h"
#include "K2Node_CallArrayFunction.h"
#include "K2Node_CallFunction.h"
#include "K2Node_ClassDynamicCast.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_Event.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_MacroInstance.h"
#include "K2Node_Self.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetArrayLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetStringLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/KismetTextLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "KismetCompiler.h"
#include "Misc/PackageName.h"
#include <initializer_list>

#include "Engine/StaticMesh.h"
#include "Sound/SoundBase.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, FSD, "FSD");
namespace
{
#include "Graph.inl"
constexpr TCHAR Root[] = TEXT("/Game/BetterShieldLink/");
// Create or reopen an owned package by its short asset name.
UPackage* MakePackage(const TCHAR* Name)
{
    return CreatePackage(*(FString(Root) + Name));
}

// Save one asset with its runtime package identity.
bool Save(UObject* Asset)
{
    FAssetRegistryModule::AssetCreated(Asset);
    UPackage* Package = Asset->GetOutermost();
    const FString Path = FPackageName::LongPackageNameToFilename(Package->GetName(), TEXT(".uasset"));
    return UPackage::SavePackage(Package, Asset, RF_Public | RF_Standalone, *Path, GError);
}


using Actor = AActor;
using Graph = FScanGraph;
Pin* Asset(Graph& G, const TCHAR* Path, UClass* Type)
{
    auto* P = G.Value(System::StaticClass(), TEXT("MakeSoftObjectPath"), {{TEXT("PathString"),Path}});
    auto* Ref = G.Value(System::StaticClass(), TEXT("Conv_SoftObjPathToSoftObjRef"), {{TEXT("SoftObjectPath"),P}});
    return G.Cast(G.Value(System::StaticClass(), TEXT("LoadAsset_Blocking"), {{TEXT("Asset"),Ref}}),Type);
}

Pin* Component(Graph& G, Pin* Target, UClass* Type)
{
    auto* Find = G.Call(Actor::StaticClass(),TEXT("GetComponentByClass"),{},Target);
    Port(Find,TEXT("ComponentClass"))->DefaultObject = Type;
    return G.Cast(Port(Find,TEXT("ReturnValue")),Type);
}

void Every(Graph& G, Pin* Array, TFunction<void(Pin*)> Visit)
{
    auto* Library = LoadObject<UBlueprint>(nullptr, TEXT("/Engine/EditorBlueprintResources/StandardMacros.StandardMacros"));
    auto** Loop = Library->MacroGraphs.FindByPredicate([](UEdGraph* Item) { return Item->GetFName() == TEXT("ForEachLoop"); });
    check(Loop);
    auto* Node = G.Add<UK2Node_MacroInstance>();
    Node->SetMacroGraph(*Loop);
    Node->AllocateDefaultPins();
    Link(G.Exec,Port(Node,TEXT("Exec")));
    Link(Array,Port(Node,TEXT("Array")));
    G.Exec = Port(Node,TEXT("LoopBody"));
    Visit(Port(Node,TEXT("Array Element")));
    G.Exec = Port(Node,TEXT("Completed"));
}


using Outline = UOutlineComponent;
using Health = UPlayerHealthComponent;
using Dwarf = APlayerCharacter;

Pin* Contains(Graph& G, const TCHAR* Field, Pin* Item)
{
    return Port(G.Array(TEXT("Array_Contains"),Field,{{TEXT("ItemToFind"),Item}}),TEXT("ReturnValue"));
}

Pin* IsOutline(Graph& G, Pin* Item, EOutline Expected)
{
    auto* Test = G.Call(Math::StaticClass(),TEXT("EqualEqual_ByteByte"),
        {{TEXT("A"),G.Get(TEXT("CurrentOutline"),Item,Outline::StaticClass())}});
    Port(Test,TEXT("B"))->DefaultValue = FString::FromInt(int32(Expected));
    return Port(Test,TEXT("ReturnValue"));
}

void Paint(Graph& G, Pin* Item, EOutline Style)
{
    auto* Call = G.Call(Outline::StaticClass(),TEXT("SetOutline"),{},Item);
    Port(Call,TEXT("outline"))->DefaultValue = StaticEnum<EOutline>()->GetNameByValue(int64(Style)).ToString();
}

using Use = UCharacterUseComponent;
using Boost = UShieldBoostUsable;
using Perk = UShieldLinkComponent;
using Camera = APlayerCameraManager;

// Only a depleted, visible teammate in front of the camera can claim the extra radius.
void Consider(UBlueprint* BP)
{
    auto G = ScanFunction(BP,TEXT("ConsiderLink"),{{TEXT("Mate"),ScanType(K2::PC_Object,Dwarf::StaticClass())}});
    auto* Mate = Port(G.Exec->GetOwningNode(),TEXT("Mate"));
    G.If(G.Valid(G.Get(TEXT("Candidate"))),[&]{G.Return();});
    auto* Cam = G.Value(Gameplay::StaticClass(),TEXT("GetPlayerCameraManager"));
    G.If(Not(G,G.Valid(Cam)),[&]{G.Return();});
    auto* Eye = G.Value(Camera::StaticClass(),TEXT("GetCameraLocation"),{},Cam);
    auto* Rot = G.Value(Camera::StaticClass(),TEXT("GetCameraRotation"),{},Cam);
    auto* Forward = G.Value(Math::StaticClass(),TEXT("GetForwardVector"),{{TEXT("InRot"),Rot}});
    auto* Point = G.Value(Actor::StaticClass(),TEXT("K2_GetActorLocation"),{},Mate);
    auto* Delta = G.Calc(TEXT("Subtract_VectorVector"),Point,Eye);
    auto* Depth = G.Calc(TEXT("Dot_VectorVector"),Delta,Forward);
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"),Depth,TEXT("0")),[&]{G.Return();});
    auto* Miss = G.Value(Math::StaticClass(),TEXT("GetPointDistanceToLine"),
        {{TEXT("Point"),Point},{TEXT("LineOrigin"),Eye},{TEXT("LineDirection"),Forward}});
    G.If(G.Calc(TEXT("Greater_FloatFloat"),Miss,TEXT("300")),[&]{G.Return();});
    auto* PC = G.Value(Gameplay::StaticClass(),TEXT("GetPlayerController"));
    auto* Visible = G.Value(AController::StaticClass(),TEXT("LineOfSightTo"),
        {{TEXT("Other"),Mate},{TEXT("ViewPoint"),Eye}},PC);
    G.If(Visible,[&]{G.Set(TEXT("Candidate"),Component(G,Mate,Boost::StaticClass()));});
}

void Release(UBlueprint* BP)
{
    auto G = ScanFunction(BP,TEXT("ReleaseLink"));
    auto* Using = G.Get(TEXT("BoundUse"));
    auto* Active = G.Get(TEXT("SelectedBoost"));
    auto* Owner = G.Get(TEXT("BoundPerk"));
    G.If(G.Valid(Using),[&]{
        G.If(G.Valid(Active),[&]{
            G.Call(Use::StaticClass(),TEXT("RemoveCustomUsableComponent"),{{TEXT("Usable"),Active}},Using);
        });
    });
    G.If(G.Valid(Owner),[&]{
        G.Set(TEXT("LongRangeAimRadius"),G.Get(TEXT("SavedRadius")),Owner,Perk::StaticClass());
        G.Set(TEXT("LongRangeAimRadiusStat"),G.Get(TEXT("SavedStat")),Owner,Perk::StaticClass());
    });
    for(auto* Field : {TEXT("BoundUse"),TEXT("BoundPerk"),TEXT("SelectedBoost"),TEXT("SavedStat")})
        G.Set(Field,TEXT(""));
}

void SelectBoost(UBlueprint* BP)
{
    auto G = ScanFunction(BP,TEXT("ApplyLink"));
    auto* Wanted = G.Get(TEXT("Candidate"));
    auto* Me = G.Value(Gameplay::StaticClass(),TEXT("GetPlayerPawn"));
    auto* Using = Component(G,Me,Use::StaticClass());
    auto* Owner = Component(G,Me,Perk::StaticClass());
    auto Cancel = [&]{G.Local(TEXT("ReleaseLink")); G.Return();};
    G.If(Not(G,G.Valid(Wanted)),[&]{
        G.If(G.Valid(G.Get(TEXT("BoundUse"))),[&]{G.Local(TEXT("ReleaseLink"));});
        G.Return();
    });
    for(auto* Obj : {Me,Using,Owner}) G.If(Not(G,G.Valid(Obj)),Cancel);
    auto* Hover = G.Value(Use::StaticClass(),TEXT("GetHoveringUsable"),{},Using);
    auto* Current = G.Cast(Hover,Boost::StaticClass());
    // Never replace another kind of interaction or change an ongoing use.
    G.If(G.Valid(Hover),[&]{G.If(Not(G,G.Valid(Current)),Cancel);});
    G.If(G.Value(Use::StaticClass(),TEXT("GetIsUsing"),{},Using),Cancel);
    // Keep a correct native hover intact. Removing and adding that same usable
    // races the perk's own cleanup when a centered teammate loses their shield.
    G.If(Same(G,Wanted,Current),[&]{
        G.If(Not(G,G.Valid(G.Get(TEXT("BoundPerk")))),[&]{G.Return();});
        G.If(Same(G,Owner,G.Get(TEXT("BoundPerk"))),[&]{
            G.If(Same(G,Wanted,G.Get(TEXT("SelectedBoost"))),[&]{G.Return();});
        });
    });
    G.Local(TEXT("ReleaseLink"));
    G.Set(TEXT("BoundUse"),Using);
    G.Set(TEXT("BoundPerk"),Owner);
    G.Set(TEXT("SavedRadius"),G.Get(TEXT("LongRangeAimRadius"),Owner,Perk::StaticClass()));
    G.Set(TEXT("SavedStat"),G.Get(TEXT("LongRangeAimRadiusStat"),Owner,Perk::StaticClass()));
    G.Set(TEXT("LongRangeAimRadius"),TEXT("0"),Owner,Perk::StaticClass());
    G.Set(TEXT("LongRangeAimRadiusStat"),TEXT(""),Owner,Perk::StaticClass());
    G.If(G.Valid(Current),[&]{
        G.Call(Use::StaticClass(),TEXT("RemoveCustomUsableComponent"),{{TEXT("Usable"),Current}},Using);
    });
    G.Set(TEXT("SelectedBoost"),Wanted);
    G.Call(Use::StaticClass(),TEXT("AddCustomUsableComponent"),
        {{TEXT("Usable"),Wanted},{TEXT("eType"),TEXT("ClearManually")}},Using);
}

// Only acquire an idle outline. Leave existing laser and objective marks alone.
void Inspect(UBlueprint* BP)
{
    auto G = ScanFunction(BP,TEXT("InspectMate"),{{TEXT("Mate"),ScanType(K2::PC_Object,Dwarf::StaticClass())}});
    auto* Mate = Port(G.Exec->GetOwningNode(),TEXT("Mate"));
    G.If(Not(G,G.Valid(Mate)),[&]{G.Return();});
    G.If(Same(G,Mate,G.Value(Gameplay::StaticClass(),TEXT("GetPlayerPawn"))),[&]{G.Return();});
    G.If(G.Value(Dwarf::StaticClass(),TEXT("IsDown"),{},Mate),[&]{G.Return();});
    auto* HP = Component(G,Mate,Health::StaticClass());
    G.If(Not(G,G.Valid(HP)),[&]{G.Return();});
    auto* Max = G.Get(TEXT("MaxArmor"),HP,Health::StaticClass());
    auto* Damage = G.Get(TEXT("ArmorDamage"),HP,Health::StaticClass());
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"),Max,TEXT("0")), [&]{G.Return();});
    G.If(G.Calc(TEXT("Less_FloatFloat"),Damage,Max),[&]{G.Return();});
    G.Local(TEXT("ConsiderLink"),{{TEXT("Mate"),Mate}});
    auto* Item = Component(G,Mate,Outline::StaticClass());
    G.If(Not(G,G.Valid(Item)),[&]{G.Return();});
    G.If(IsOutline(G,Item,EOutline::OL_NONE),[&]{
        Paint(G,Item,EOutline::OL_FRIENDLY);
        Append(G,TEXT("Next"),Item);
    },[&]{
        G.If(Contains(G,TEXT("Owned"),Item),[&]{
            G.If(IsOutline(G,Item,EOutline::OL_FRIENDLY),[&]{Append(G,TEXT("Next"),Item);});
        });
    });
}

void Collect(UBlueprint* BP)
{
    auto G = ScanFunction(BP,TEXT("CollectMates"));
    auto* Me = G.Cast(G.Value(Gameplay::StaticClass(),TEXT("GetPlayerPawn")),Dwarf::StaticClass());
    auto* PC = G.Value(Gameplay::StaticClass(),TEXT("GetPlayerController"));
    auto* State = G.Cast(G.Value(Gameplay::StaticClass(),TEXT("GetGameState")),AFSDGameState::StaticClass());
    for(auto* Obj : {Me,PC,State,G.Get(TEXT("LinkPerk"))})
        G.If(Not(G,G.Valid(Obj)),[&]{G.Return();});
    G.If(Not(G,G.Valid(Component(G,Me,UShieldLinkComponent::StaticClass()))),[&]{G.Return();});
    G.If(G.Value(Dwarf::StaticClass(),TEXT("IsDown"),{},Me),[&]{G.Return();});
    auto* Ready = G.Value(UPerkAsset::StaticClass(),TEXT("CanUseCharge"),
        {{TEXT("PlayerController"),PC}},G.Get(TEXT("LinkPerk")));
    G.If(Not(G,Ready),[&]{G.Return();});
    Every(G,G.Get(TEXT("ActivePlayerCharacters"),State,AFSDGameState::StaticClass()),
        [&](Pin* Mate){G.Local(TEXT("InspectMate"),{{TEXT("Mate"),Mate}});});
}

UBlueprint* Observer()
{
    auto* BP = FKismetEditorUtilities::CreateBlueprint(Actor::StaticClass(),MakePackage(TEXT("InitCave")),TEXT("InitCave"),
        BPTYPE_Normal,UBlueprint::StaticClass(),UBlueprintGeneratedClass::StaticClass());
    for(auto* Name : {TEXT("Owned"),TEXT("Next")})
        check(FBlueprintEditorUtils::AddMemberVariable(BP,Name,ScanType(K2::PC_Object,Outline::StaticClass(),true)));
    check(FBlueprintEditorUtils::AddMemberVariable(BP,TEXT("LinkPerk"),ScanType(K2::PC_Object,UPerkAsset::StaticClass())));
    CompileScan(BP);
    auto ObjectField = [&](const TCHAR* Name,UClass* Type){
        check(FBlueprintEditorUtils::AddMemberVariable(BP,Name,ScanType(K2::PC_Object,Type)));
    };
    ObjectField(TEXT("Candidate"),Boost::StaticClass());
    ObjectField(TEXT("SelectedBoost"),Boost::StaticClass());
    ObjectField(TEXT("BoundUse"),Use::StaticClass());
    ObjectField(TEXT("BoundPerk"),Perk::StaticClass());
    ObjectField(TEXT("SavedStat"),UPawnStat::StaticClass());
    check(FBlueprintEditorUtils::AddMemberVariable(BP,TEXT("SavedRadius"),ScanType(K2::PC_Float)));
    CompileScan(BP);
    Consider(BP);
    Release(BP);
    CompileScan(BP);
    SelectBoost(BP);
    CompileScan(BP);
    Inspect(BP);
    CompileScan(BP);
    Collect(BP);
    CompileScan(BP);
    // An empty collection also clears our marks when the perk goes on cooldown.
    auto G = ScanFunction(BP,TEXT("RefreshLink"));
    G.Array(TEXT("Array_Clear"),TEXT("Next"));
    G.Set(TEXT("Candidate"),TEXT(""));
    G.Local(TEXT("CollectMates"));
    G.Local(TEXT("ApplyLink"));
    Every(G,G.Get(TEXT("Owned")),[&](Pin* Item){
        G.If(G.Valid(Item),[&]{
            G.If(Not(G,Contains(G,TEXT("Next"),Item)),[&]{
                G.If(IsOutline(G,Item,EOutline::OL_FRIENDLY),[&]{Paint(G,Item,EOutline::OL_NONE);});
            });
        });
    });
    G.Set(TEXT("Owned"),G.Get(TEXT("Next")));
    CompileScan(BP);
    Graph Event{BP,BP->UbergraphPages[0],nullptr,{}};
    auto* Begin = Event.Add<UK2Node_Event>();
    Begin->EventReference.SetExternalMember(TEXT("ReceiveBeginPlay"),Actor::StaticClass());
    Begin->bOverrideFunction = true;
    Begin->AllocateDefaultPins();
    Event.Exec = Port(Begin,TEXT("then"));
    Event.Set(TEXT("LinkPerk"),Asset(Event,TEXT("/Game/GameElements/KPI/Perks/PERK_ShieldLink.PERK_ShieldLink"),UPerkAsset::StaticClass()));
    Event.Call(System::StaticClass(),TEXT("K2_SetTimer"),{{TEXT("Object"),Event.Self()},
        {TEXT("FunctionName"),TEXT("RefreshLink")},{TEXT("Time"),TEXT("0.033")},{TEXT("bLooping"),TEXT("true")}});
    CompileScan(BP);
    auto* End = Event.Add<UK2Node_Event>();
    End->EventReference.SetExternalMember(TEXT("ReceiveEndPlay"),Actor::StaticClass());
    End->bOverrideFunction = true;
    End->AllocateDefaultPins();
    Event.Exec = Port(End,TEXT("then"));
    Event.Local(TEXT("ReleaseLink"));
    CompileScan(BP);
    return BP;
}
}
int32 ULinkAuthorCommandlet::Main(const FString&)
{
    return Save(Observer()) ? 0 : 1;
}
