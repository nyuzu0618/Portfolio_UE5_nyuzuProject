#pragma once

#include "CoreMinimal.h"
#include "ObjBase.h"
#include "GrabbableObj.generated.h"

class UPrimitiveComponent;

/**
 * UPhysicsGrabComponent で持てるオブジェクトの基礎クラス
 * MeshComponent をルートにして物理シミュレーションさせる
 * (ルートが物理で動くので、GetActorLocation() も Mesh と一緒に動く)
 */
UCLASS()
class NYUZUPORTFOLIO_API AGrabbableObj : public AObjBase
{
	GENERATED_BODY()

public:
	AGrabbableObj();

	// 今掴めるか(イベント中などで止めたいときは SetCanGrab(false))
	UFUNCTION(BlueprintPure, Category = "Grab")
	bool CanBeGrabbed() const { return bCanGrab && IsObjectActive(); }

	UFUNCTION(BlueprintCallable, Category = "Grab")
	void SetCanGrab(bool bNewCanGrab) { bCanGrab = bNewCanGrab; }

	// PhysicsHandle で掴む対象のコンポーネント
	UFUNCTION(BlueprintPure, Category = "Grab")
	UPrimitiveComponent* GetGrabComponent() const;

	UFUNCTION(BlueprintPure, Category = "Grab")
	bool IsGrabbed() const { return bIsGrabbed; }

	// UPhysicsGrabComponent から呼ばれる
	void NotifyGrabbed(AActor* Grabber);
	void NotifyReleased(AActor* Grabber);

protected:
	// 掴まれた・離されたときの処理(BP 派生クラス用。音を鳴らすなど)
	UFUNCTION(BlueprintImplementableEvent, Category = "Grab", meta = (DisplayName = "On Grabbed"))
	void BP_OnGrabbed(AActor* Grabber);

	UFUNCTION(BlueprintImplementableEvent, Category = "Grab", meta = (DisplayName = "On Released"))
	void BP_OnReleased(AActor* Grabber);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab")
	bool bCanGrab = true;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grab", meta = (AllowPrivateAccess = "true"))
	bool bIsGrabbed = false;
};
