#include "Animation/RetargetPoseAnimInstance.h"

#include "GameCoreLog.h"
#include "GameCoreSettings.h"
#include "Retargeter/IKRetargeter.h"

FAnimInstanceProxy* URetargetPoseAnimInstance::CreateAnimInstanceProxy()
{
	FRetargetPoseAnimInstanceProxy* Proxy = new FRetargetPoseAnimInstanceProxy(this);
	const TSoftObjectPtr<UIKRetargeter>& Asset = Retargeter.IsNull() ? UGameCoreSettings::Get().DefaultRetargeter : Retargeter;
	LoadedRetargeter = UGameCoreSettings::Load(Asset);
	Proxy->Node.IKRetargeterAsset = LoadedRetargeter;
	Proxy->Node.RetargetFrom = ERetargetSourceMode::ParentSkeletalMeshComponent;
	Proxy->Node.bSuppressWarnings = false;
	UE_CLOG(!LoadedRetargeter, LogGameCore, Warning, TEXT("GameCore: retargeter '%s' is missing (set DefaultRetargeter in Project Settings > Game Core)."), *Asset.ToString());
	return Proxy;
}

void URetargetPoseAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FRetargetPoseAnimInstanceProxy*>(InProxy);
}
