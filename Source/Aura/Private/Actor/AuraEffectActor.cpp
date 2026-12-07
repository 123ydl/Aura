

#include "Actor/AuraEffectActor.h"

#include "AbilitySystemComponent.h"
#include "Components/SphereComponent.h"


AAuraEffectActor::AAuraEffectActor()
{

	PrimaryActorTick.bCanEverTick = false;
	
	Sphere=CreateDefaultSubobject<USphereComponent>("Sphere");
	Mesh=CreateDefaultSubobject<UStaticMeshComponent>("Mesh");
	SetRootComponent(Mesh);
	Sphere->SetupAttachment(GetRootComponent());


}


void AAuraEffectActor::OnOverlapDelegate(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	/*IAbilitySystemInterface* ASCInterface=Cast<IAbilitySystemInterface>(OtherActor);
	if (ASCInterface)
	{
		const UAuraAttributeSet* AuraAttributeSet=Cast<UAuraAttributeSet>(ASCInterface->GetAbilitySystemComponent()->GetAttributeSet(UAuraAttributeSet::StaticClass()));
		UAuraAttributeSet* MutableAuraAttributeSet=const_cast<UAuraAttributeSet*>(AuraAttributeSet);
		MutableAuraAttributeSet->SetHealth(AuraAttributeSet->GetHealth()+25.f);
		MutableAuraAttributeSet->SetMana(AuraAttributeSet->GetMana()-25.f);
		Destroy();
	}*/
	if (InstantEffectApplicationPolicy==EEffectApplicationPolicy::ApplyOnBeginOverlap)
	{
		ApplyEffectToTarget(OtherActor,InstantGameplayEffectClass);
		Destroy();
	}
	if (DurationEffectApplicationPolicy==EEffectApplicationPolicy::ApplyOnBeginOverlap)
	{
		ApplyEffectToTarget(OtherActor,DurationGameplayEffectClass);
		Destroy();
	}
	if (InfiniteEffectApplicationPolicy==EEffectApplicationPolicy::ApplyOnBeginOverlap)
	{
		ApplyEffectToTarget(OtherActor,InfiniteGameplayEffectClass);
	}
}

void AAuraEffectActor::EndOverlapDelegate(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (InstantEffectApplicationPolicy==EEffectApplicationPolicy::ApplyOnEndOverlap)
	{
		ApplyEffectToTarget(OtherActor,InstantGameplayEffectClass);

	}
	if (DurationEffectApplicationPolicy==EEffectApplicationPolicy::ApplyOnEndOverlap)
	{
		ApplyEffectToTarget(OtherActor,DurationGameplayEffectClass);

	}
	if (InfiniteEffectApplicationPolicy==EEffectApplicationPolicy::ApplyOnEndOverlap)
	{
		ApplyEffectToTarget(OtherActor,InfiniteGameplayEffectClass);
	}
	if (InfiniteEffectRemovePolicy==EEffectRemovenPolicy::RemoveOnEndOverlap)
	{
		UAbilitySystemComponent* TargetASC=UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OtherActor);
		if (!IsValid(TargetASC))
			return;
		TArray<FActiveGameplayEffectHandle> HandlesToRemove;
		for (TTuple<FActiveGameplayEffectHandle, UAbilitySystemComponent*> HandlePair:ActiveEffectHanddles)
		{
			if (TargetASC==HandlePair.Value)
			{
				TargetASC->RemoveActiveGameplayEffect(HandlePair.Key,1);
				HandlesToRemove.Add(HandlePair.Key);
			}
		}
		for (FActiveGameplayEffectHandle& Handle:HandlesToRemove)
		{
			ActiveEffectHanddles.FindAndRemoveChecked(Handle);
		}
	}
}



void AAuraEffectActor::BeginPlay()
{
	Super::BeginPlay();
	Sphere->OnComponentBeginOverlap.AddDynamic(this,&ThisClass::OnOverlapDelegate);
	Sphere->OnComponentEndOverlap.AddDynamic(this,&ThisClass::EndOverlapDelegate);
}

void AAuraEffectActor::ApplyEffectToTarget(AActor* TargetActor, TSubclassOf<UGameplayEffect> GameplayEffectClass)
{
	UAbilitySystemComponent* TargetASC=UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	if (TargetASC==nullptr)
		return;
	check(GameplayEffectClass);
	FGameplayEffectContextHandle EffectContextHandle=TargetASC->MakeEffectContext();
	EffectContextHandle.AddSourceObject(this);
	FGameplayEffectSpecHandle EffectSpecHandle=TargetASC->MakeOutgoingSpec(GameplayEffectClass,ActorLevel,EffectContextHandle);
	FActiveGameplayEffectHandle ActiveEffectHandle=TargetASC->ApplyGameplayEffectSpecToSelf(*EffectSpecHandle.Data.Get()); 
	
	const bool bIsInfinite=EffectSpecHandle.Data.Get()->Def.Get()->DurationPolicy==EGameplayEffectDurationType::Infinite;
	if (bIsInfinite&&InfiniteEffectRemovePolicy==EEffectRemovenPolicy::RemoveOnEndOverlap)
	{
		ActiveEffectHanddles.Add(ActiveEffectHandle,TargetASC);
	}

}


