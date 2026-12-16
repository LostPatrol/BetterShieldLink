// Author the local Shield Link observer.
#include "LinkAuthor.h"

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
    Inspect(BP);
    CompileScan(BP);
    Collect(BP);
    CompileScan(BP);
    // An empty collection also clears our marks when the perk goes on cooldown.
    auto G = ScanFunction(BP,TEXT("RefreshLink"));
    G.Array(TEXT("Array_Clear"),TEXT("Next"));
    G.Local(TEXT("CollectMates"));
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
        {TEXT("FunctionName"),TEXT("RefreshLink")},{TEXT("Time"),TEXT("0.1")},{TEXT("bLooping"),TEXT("true")}});
    CompileScan(BP);
    return BP;
}
}
int32 ULinkAuthorCommandlet::Main(const FString&)
{
    return Save(Observer()) ? 0 : 1;
}
