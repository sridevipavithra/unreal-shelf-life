#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GameCoreEditorLibrary.generated.h"

class USkeletalMesh;

/** Editor helpers that content-pipeline Python cannot do on its own (exposed as unreal.GameCoreEditorLibrary). */
UCLASS()
class GAMECOREEDITOR_API UGameCoreEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Adds the named socket to Mesh (or updates it) at RelativeLocation from Bone, and marks the mesh dirty.
	 * Re-imports drop sockets; the pipeline calls this to restore them. True when the socket exists afterwards.
	 */
	UFUNCTION(BlueprintCallable, Category = "Game Core|Pipeline")
	static bool AddMeshSocket(USkeletalMesh* Mesh, FName Socket, FName Bone, FVector RelativeLocation);
};
