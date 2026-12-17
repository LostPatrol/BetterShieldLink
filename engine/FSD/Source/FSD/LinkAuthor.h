#pragma once
#include "Commandlets/Commandlet.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "LinkAuthor.generated.h"

// Editor signatures only. All types below resolve to stock /Script/FSD classes.
UCLASS(BlueprintType)
class UPerkAsset : public UObject
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure)
    bool CanUseCharge(APlayerController* PlayerController) const { return false; }
};

UCLASS(BlueprintType)
class UPawnStat : public UObject
{
    GENERATED_BODY()
};

UCLASS(BlueprintType)
class UUsableComponentBase : public UActorComponent
{
    GENERATED_BODY()
};

UCLASS(BlueprintType)
class UShieldBoostUsable : public UUsableComponentBase
{
    GENERATED_BODY()
};

UENUM(BlueprintType)
enum class ECustomUsableType : uint8 { ClearOnFrameEnd, ClearOnUseReleased, ClearManually };

UCLASS(BlueprintType)
class UCharacterUseComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure)
    UUsableComponentBase* GetHoveringUsable() const { return nullptr; }
    UFUNCTION(BlueprintPure)
    bool GetIsUsing() { return false; }
    UFUNCTION(BlueprintCallable)
    void RemoveCustomUsableComponent(UUsableComponentBase* Usable) {}
    UFUNCTION(BlueprintCallable)
    void AddCustomUsableComponent(UUsableComponentBase* Usable, ECustomUsableType eType) {}
};

UCLASS(BlueprintType)
class UShieldLinkComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadWrite)
    UPawnStat* LongRangeAimRadiusStat;
    UPROPERTY(BlueprintReadWrite)
    float LongRangeAimRadius;
};

UCLASS(BlueprintType)
class UPlayerHealthComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly)
    float MaxArmor;
    UPROPERTY(BlueprintReadOnly)
    float ArmorDamage;
};

UENUM(BlueprintType)
enum class EOutline : uint8 { OL_NONE, OL_FRIENDLY=251, OL_NEUTRAL, OL_ENEMY, OL_ITEM };

UCLASS(BlueprintType)
class UOutlineComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly)
    EOutline CurrentOutline;
    UFUNCTION(BlueprintCallable)
    void SetOutline(EOutline outline) {}
};

UCLASS(BlueprintType)
class APlayerCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure)
    bool IsDown() const { return false; }
};

UCLASS(BlueprintType)
class AFSDGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly)
    TArray<APlayerCharacter*> ActivePlayerCharacters;
};

UCLASS()
class ULinkAuthorCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    int32 Main(const FString& Params) override;
};
