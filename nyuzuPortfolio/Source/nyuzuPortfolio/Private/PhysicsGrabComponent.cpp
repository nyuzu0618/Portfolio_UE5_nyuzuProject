#include "PhysicsGrabComponent.h"
#include "GrabbableObj.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"

UPhysicsGrabComponent::UPhysicsGrabComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // 持っている間だけ Tick する

	// 物理シミュレーションの前に目標位置を決めたいので PrePhysics
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UPhysicsGrabComponent::BeginPlay()
{
	Super::BeginPlay();

	PhysicsHandle = GetOwner()->FindComponentByClass<UPhysicsHandleComponent>();

	if (!PhysicsHandle)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: UPhysicsHandleComponent が見つかりません。Owner に追加してください"), *GetNameSafe(GetOwner()));
		return;
	}

	// 自分が目標位置を更新してから、PhysicsHandle がその目標へ引っ張る順番にする
	PhysicsHandle->AddTickPrerequisiteComponent(this);
}

void UPhysicsGrabComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Release();
	Super::EndPlay(EndPlayReason);
}

bool UPhysicsGrabComponent::GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const AController* Controller = OwnerPawn ? OwnerPawn->GetController() : nullptr;

	if (!Controller)
	{
		return false;
	}

	Controller->GetPlayerViewPoint(OutLocation, OutRotation);
	return true;
}

bool UPhysicsGrabComponent::CanGrab(const AActor* Actor, const UPrimitiveComponent* Component) const
{
	if (!IsValid(Actor) || !IsValid(Component))
	{
		return false;
	}

	// 「指定のオブジェクト」かどうか
	if (const AGrabbableObj* Grabbable = Cast<AGrabbableObj>(Actor))
	{
		if (!Grabbable->CanBeGrabbed())
		{
			return false;
		}
	}
	else if (GrabbableTag.IsNone() || !Actor->ActorHasTag(GrabbableTag))
	{
		return false;
	}

	// PhysicsHandle は物理シミュレーション中の物しか動かせない
	if (!Component->IsSimulatingPhysics())
	{
		return false;
	}

	if (MaxGrabMass > 0.0f && Component->GetMass() > MaxGrabMass)
	{
		return false;
	}

	return true;
}

bool UPhysicsGrabComponent::TryGrab()
{
	if (!PhysicsHandle || IsHolding())
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	if (!GetViewPoint(ViewLocation, ViewRotation))
	{
		return false;
	}

	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * GrabRange;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GrabTrace), false, GetOwner());
	FHitResult Hit;

	if (!GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, TraceChannel, QueryParams))
	{
		return false;
	}

	AActor* HitActor = Hit.GetActor();
	UPrimitiveComponent* HitComponent = Hit.GetComponent();

	// AGrabbableObj なら、当たった部位ではなく「物理で動くメッシュ」を掴む
	if (const AGrabbableObj* Grabbable = Cast<AGrabbableObj>(HitActor))
	{
		HitComponent = Grabbable->GetGrabComponent();
	}

	if (!CanGrab(HitActor, HitComponent))
	{

		return false;
	}

	// 重心を掴む(端を掴むと持ち上げたときに振り子のように揺れやすい)
	const FVector GrabLocation = HitComponent->GetCenterOfMass();
	CurrentHoldDistance = FMath::Clamp(FVector::Dist(ViewLocation, GrabLocation), MinHoldDistance, MaxHoldDistance);

	const FQuat ViewYaw = FRotator(0.0f, ViewRotation.Yaw, 0.0f).Quaternion();
	HeldRotationOffset = ViewYaw.Inverse() * HitComponent->GetComponentQuat();

	// 回転も制御するので WithRotation 版を使う
	// (GrabComponentAtLocation だと位置だけ拘束され、物は自由に回転する)
	PhysicsHandle->GrabComponentAtLocationWithRotation(HitComponent, NAME_None, GrabLocation, HitComponent->GetComponentRotation());

	if (bIgnorePawnWhileHeld)
	{
		SavedPawnResponse = HitComponent->GetCollisionResponseToChannel(ECC_Pawn);
		HitComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}

	HeldActor = HitActor;
	if (AGrabbableObj* Grabbable = Cast<AGrabbableObj>(HeldActor))
	{
		Grabbable->NotifyGrabbed(GetOwner());
	}

	// 掴んだ瞬間に目標位置へ置いておく(1フレーム目に元の位置へ引っ張られないように)
	PhysicsHandle->SetTargetLocationAndRotation(CalcTargetLocation(ViewLocation, ViewRotation), CalcTargetRotation(ViewRotation).Rotator());

	SetComponentTickEnabled(true);
	return true;
}

void UPhysicsGrabComponent::Release()
{
	if (!PhysicsHandle)
	{
		return;
	}

	UPrimitiveComponent* Held = PhysicsHandle->GetGrabbedComponent();

	if (Held && bIgnorePawnWhileHeld)
	{
		Held->SetCollisionResponseToChannel(ECC_Pawn, SavedPawnResponse);
	}

	// 離すだけ。持っていたときの速度はそのまま残るので、振りながら離すと少し飛ぶ
	PhysicsHandle->ReleaseComponent();

	if (AGrabbableObj* Grabbable = Cast<AGrabbableObj>(HeldActor))
	{
		Grabbable->NotifyReleased(GetOwner());
	}
	HeldActor = nullptr;

	SetComponentTickEnabled(false);
}

void UPhysicsGrabComponent::ToggleGrab()
{
	if (IsHolding())
	{
		Release();
	}
	else
	{
		TryGrab();
	}
}

bool UPhysicsGrabComponent::IsHolding() const
{
	return PhysicsHandle && PhysicsHandle->GetGrabbedComponent() != nullptr;
}

UPrimitiveComponent* UPhysicsGrabComponent::GetHeldComponent() const
{
	return PhysicsHandle ? PhysicsHandle->GetGrabbedComponent() : nullptr;
}

FVector UPhysicsGrabComponent::CalcTargetLocation(const FVector& ViewLocation, const FRotator& ViewRotation) const
{
	return ViewLocation + ViewRotation.Vector() * CurrentHoldDistance;
}

FQuat UPhysicsGrabComponent::CalcTargetRotation(const FRotator& ViewRotation) const
{
	if (!bRotateWithView)
	{
		const UPrimitiveComponent* Held = GetHeldComponent();
		return Held ? Held->GetComponentQuat() : FQuat::Identity;
	}

	// Yaw だけ追従させる(Pitch まで追従させると上下を見たときに物がひっくり返る)
	const FQuat ViewYaw = FRotator(0.0f, ViewRotation.Yaw, 0.0f).Quaternion();
	return ViewYaw * HeldRotationOffset;
}

void UPhysicsGrabComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UPrimitiveComponent* Held = GetHeldComponent();

	// 掴んでいた物が消えた・無効になった
	if (!IsValid(Held) || !Held->IsSimulatingPhysics() || (Cast<AGrabbableObj>(HeldActor) && !Cast<AGrabbableObj>(HeldActor)->CanBeGrabbed()))
	{
		Release();
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;

	if (!GetViewPoint(ViewLocation, ViewRotation))
	{
		Release();
		return;
	}

	const FVector TargetLocation = CalcTargetLocation(ViewLocation, ViewRotation);

	// 壁の向こうに目標が行って物が付いてこられないときは離す
	if (BreakDistance > 0.0f && FVector::Dist(Held->GetCenterOfMass(), TargetLocation) > BreakDistance)
	{
		Release();
		return;
	}

	// 「運ぶ」の本体: 目標を更新するだけ。実際に動かすのは PhysicsHandle(物理拘束)
	PhysicsHandle->SetTargetLocationAndRotation(TargetLocation, CalcTargetRotation(ViewRotation).Rotator());
}
