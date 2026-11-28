#include "GameCoreEditorLibrary.h"

#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"

bool UGameCoreEditorLibrary::AddMeshSocket(USkeletalMesh* Mesh, FName Socket, FName Bone, FVector RelativeLocation)
{
	if (!Mesh || Socket.IsNone() || Bone.IsNone())
	{
		return false;
	}
	USkeletalMeshSocket* MeshSocket = Mesh->FindSocket(Socket);
	if (!MeshSocket)
	{
		MeshSocket = NewObject<USkeletalMeshSocket>(Mesh);
		MeshSocket->SocketName = Socket;
		Mesh->AddSocket(MeshSocket, false);
	}
	MeshSocket->BoneName = Bone;
	MeshSocket->RelativeLocation = RelativeLocation;
	Mesh->MarkPackageDirty();
	return Mesh->FindSocket(Socket) != nullptr;
}
