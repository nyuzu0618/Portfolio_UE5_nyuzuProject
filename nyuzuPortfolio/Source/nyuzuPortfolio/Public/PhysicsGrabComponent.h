#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "PhysicsGrabComponent.generated.h"

class UPhysicsHandleComponent;
class UPrimitiveComponent;


UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class NYUZUPORTFOLIO_API UPhysicsGrabComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPhysicsGrabComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 視線の先の物を掴む。成功したら true
	UFUNCTION(BlueprintCallable, Category = "Grab")
	bool TryGrab();

	// 持っている物を離す
	UFUNCTION(BlueprintCallable, Category = "Grab")
	void Release();

	// 持っていなければ掴む、持っていれば離す
	UFUNCTION(BlueprintCallable, Category = "Grab")
	void ToggleGrab();

	UFUNCTION(BlueprintPure, Category = "Grab")
	bool IsHolding() const;

	UFUNCTION(BlueprintPure, Category = "Grab")
	UPrimitiveComponent* GetHeldComponent() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 掴める距離
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab", meta = (ClampMin = "0.0"))
	float GrabRange = 300.0f;

	// 持っている物をカメラからどれだけ離すか(掴んだときの距離をこの範囲に収める)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab", meta = (ClampMin = "0.0"))
	float MinHoldDistance = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab", meta = (ClampMin = "0.0"))
	float MaxHoldDistance = 200.0f;

	// 目標位置と実際の位置がこれ以上離れたら手を離す(壁に引っかかったとき用)。0 なら無効
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab", meta = (ClampMin = "0.0"))
	float BreakDistance = 150.0f;

	// これより重い物は掴めない(kg)。0 なら無制限
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab", meta = (ClampMin = "0.0"))
	float MaxGrabMass = 100.0f;

	// 持っている物をカメラの向きに合わせて回すか(false なら掴んだ向きのまま固定)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab")
	bool bRotateWithView = true;

	// 持っている間はプレイヤーと当たらないようにする(乗って浮く・押されてガタつくのを防ぐ)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab")
	bool bIgnorePawnWhileHeld = true;

	// AGrabbableObj 以外でも、この Tag が付いた Actor なら掴める
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab")
	FName GrabbableTag = TEXT("Grabbable");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

private:
	bool GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const;
	bool CanGrab(const AActor* Actor, const UPrimitiveComponent* Component) const;

	// 毎フレームの目標位置・回転
	FVector CalcTargetLocation(const FVector& ViewLocation, const FRotator& ViewRotation) const;
	FQuat CalcTargetRotation(const FRotator& ViewRotation) const;

	UPROPERTY(Transient)
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

	// 今掴んでいる物の持ち主(OnReleased を呼ぶため)
	UPROPERTY(Transient)
	TObjectPtr<AActor> HeldActor;

	float CurrentHoldDistance = 0.0f;

	// カメラの Yaw から見た、物の回転(掴んだときの見た目の向きを保つ)
	FQuat HeldRotationOffset = FQuat::Identity;

	// 離すときに戻すため
	TEnumAsByte<ECollisionResponse> SavedPawnResponse = ECR_Block;
};
