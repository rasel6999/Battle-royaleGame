#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BRTypes.h"
#include "BRItemData.generated.h"

class UStaticMesh;
class UTexture2D;

// One item's data (weapon, ammo, heal, armor).
// Right click in Content Browser -> Miscellaneous -> Data Asset -> BRItemData.
UCLASS(BlueprintType)
class BRCORE_API UBRItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Name shown in the UI
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BR|Item")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BR|Item")
	EBRItemType ItemType = EBRItemType::Other;

	// Icon for the HUD / inventory
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BR|Item")
	TObjectPtr<UTexture2D> Icon;

	// Mesh shown on the ground
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BR|Item")
	TObjectPtr<UStaticMesh> WorldMesh;

	// How many one pickup gives (ammo count, heal count, ...)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BR|Item", meta = (ClampMin = "1"))
	int32 DefaultAmount = 1;

	// Lyra item definition to give (e.g. ID_Rifle). Kept as UObject so this
	// plugin does not need Lyra code; the pickup Blueprint passes it to Lyra.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BR|Item")
	TSubclassOf<UObject> LyraItemDefinition;
};
