// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAInteractionFactory.generated.h"

class UHLAInteractionClassData;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAInteractionClassFactory, Log, All);

UCLASS()
class DISRUNTIME_API UHLAInteractionFactory : public UObject
{
	GENERATED_BODY()
public:
	static UHLAInteractionFactory& Get();

	const TMap<FString, TSubclassOf<UHLAInteractionClassData>> GetClassRegistry() const { return InteractionRegistry; }

	//Generated classes register themselves here at module startup
	void RegisterClass(const FString& FOMInteractionName, TSubclassOf<UHLAInteractionClassData> Class);
	void FlushPendingRegistrations();

	//Called by static initializers before the factory exists
	template<typename T> requires std::derived_from<T, UHLAInteractionClassData>
	static void EnqueueRegistration(const FString& FOMInteractionName)
	{
		GetPendingRegistrations().Add({ FOMInteractionName, &T::StaticClass });
	}

private:
	TMap<FString, TSubclassOf<UHLAInteractionClassData>> InteractionRegistry;

	//Pending registrations from static initializers
	static TArray<TPair<FString, UClass* (*)()>>& GetPendingRegistrations()
	{
		static TArray<TPair<FString, UClass* (*)()>> PendingRegistrations;
		return PendingRegistrations;
	}
};