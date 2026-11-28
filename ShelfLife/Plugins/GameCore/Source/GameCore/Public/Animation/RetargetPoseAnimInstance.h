#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "AnimNodes/AnimNode_RetargetPoseFromMesh.h"
#include "RetargetPoseAnimInstance.generated.h"

class UIKRetargeter;

/** Proxy whose whole graph is a single Retarget Pose From Mesh node. */
USTRUCT()
struct FRetargetPoseAnimInstanceProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FRetargetPoseAnimInstanceProxy() = default;
	explicit FRetargetPoseAnimInstanceProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual FAnimNode_Base* GetCustomRootNode() override { return &Node; }
	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override { OutNodes.Add(&Node); }

	FAnimNode_RetargetPoseFromMesh Node;
};

/**
 * Code-only anim instance that copies the pose of its parent skeletal mesh through an IK Retargeter every frame.
 * Lets an invisible "driver" character (e.g. a motion-matched mannequin) animate a differently-proportioned visible
 * mesh with no Animation Blueprint asset. See URetargetedVisualLibrary::SetupRetargetedVisual.
 */
UCLASS(Transient, NotBlueprintable)
class GAMECORE_API URetargetPoseAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Falls back to UGameCoreSettings::DefaultRetargeter when unset. */
	UPROPERTY(EditAnywhere, Category = "Retarget")
	TSoftObjectPtr<UIKRetargeter> Retargeter;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UIKRetargeter> LoadedRetargeter;
};
