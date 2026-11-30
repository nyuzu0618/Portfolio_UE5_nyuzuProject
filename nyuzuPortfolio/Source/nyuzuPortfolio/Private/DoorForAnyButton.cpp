// Fill out your copyright notice in the Description page of Project Settings.


#include "DoorForAnyButton.h"

ADoorForAnyButton::ADoorForAnyButton()
{

	// 直接は開けられない。SetCanInteract(false) は Open() まで止めてしまうので使わない
	bAllowDirectInteract = false;

}


void ADoorForAnyButton::ReceiveSignal_Implementation(AActor* Sender, AActor* InteractInstigator)
{
	// もう開いていれば何もしない(Open は開閉を切り替えるので、閉じてしまうのを防ぐ)
	if (IsOpen())
	{
		return;
	}

	// 同じボタンの連打を数えない
	if (!bAllowSameSender)
	{
		if (Senders.Contains(Sender))
		{
			return;
		}
		Senders.Add(Sender);
	}

	SignalCounter++;

	if (SignalCounter >= SignalCounterMax)
	{
		Open(Sender, InteractInstigator);
	}


}

void ADoorForAnyButton::ClearCounter()
{
	SignalCounter = 0;
	Senders.Reset();
}

void ADoorForAnyButton::SetSignalCounter(int MaxCount)
{
	SignalCounterMax = FMath::Max(1, MaxCount);
}