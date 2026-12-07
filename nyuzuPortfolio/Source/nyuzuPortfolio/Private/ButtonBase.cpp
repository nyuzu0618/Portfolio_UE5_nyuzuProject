
#include "ButtonBase.h"
#include "SignalReceiver.h"
#include "Components/BoxComponent.h"
#include "nyuzuPortfolio.h"

AButtonBase::AButtonBase() 
{
    switch(ButtonType)
    {
    case EButtonType::Push:
        break;
    case EButtonType::Plane:
        OverlapBox = CreateDefaultSubobject<UBoxComponent>(TEXT("OverlapBox"));
        OverlapBox->SetupAttachment(RootComponent);

        OverlapBox->SetBoxExtent(FVector(100.0f));
        break;
    }
}

void AButtonBase::OnInteract(AActor* InteractInstigator)
{
    Super::OnInteract(InteractInstigator);

    for (AActor* Target : Targets)
    {
        if (!IsValid(Target))
        {
            continue;
        }

        if (!Target->Implements<USignalReceiver>())
        {
            UE_LOG(LognyuzuPortfolio, Warning, TEXT("%s: Target %s does not implement SignalReceiver"),
                *GetName(), *Target->GetName());
            continue;
        }

        ISignalReceiver::Execute_ReceiveSignal(Target, this, InteractInstigator);
    }
}


