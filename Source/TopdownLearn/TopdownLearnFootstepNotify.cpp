// Copyright Epic Games, Inc. All Rights Reserved.

#include "TopdownLearnFootstepNotify.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "TopdownLearnFootstepComponent.h"

void UTopdownLearnFootstepNotify::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	if (UTopdownLearnFootstepComponent* Footsteps = Owner ? Owner->FindComponentByClass<UTopdownLearnFootstepComponent>() : nullptr)
	{
		Footsteps->HandleFootstep(MeshComp, FootBone);
	}
}
