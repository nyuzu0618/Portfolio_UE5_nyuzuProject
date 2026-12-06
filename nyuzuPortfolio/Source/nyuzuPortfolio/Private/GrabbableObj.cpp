#include "GrabbableObj.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"

AGrabbableObj::AGrabbableObj()
	: Super(true) // Mesh をルートにする
{
	if (UStaticMeshComponent* Mesh = GetMeshComponent())
	{
		// PhysicsHandle は物理シミュレーション中のコンポーネントしか動かせない
		Mesh->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
		Mesh->SetSimulatePhysics(true);
	}
}

UPrimitiveComponent* AGrabbableObj::GetGrabComponent() const
{
	return GetMeshComponent();
}

void AGrabbableObj::NotifyGrabbed(AActor* Grabber)
{
	bIsGrabbed = true;
	BP_OnGrabbed(Grabber);
}

void AGrabbableObj::NotifyReleased(AActor* Grabber)
{
	bIsGrabbed = false;
	BP_OnReleased(Grabber);
}
