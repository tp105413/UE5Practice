// Fill out your copyright notice in the Description page of Project Settings.


#include "AnimNotify_AttackHit.h"
#include "HeroCharacter.h"


void UAnimNotify_AttackHit::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// In the montage editor the owner is a preview actor, so the cast fails and nothing happens.
	if (AHeroCharacter* Hero = Cast<AHeroCharacter>(MeshComp->GetOwner()))
	{
		Hero->AttackHit();
	}
}