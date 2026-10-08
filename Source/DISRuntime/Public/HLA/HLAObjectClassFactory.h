// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAObjectClassFactory.generated.h"

UCLASS()
class DISRUNTIME_API UHLAObjectClassFactory : public UObject
{
	GENERATED_BODY()
public:
	static UHLAObjectClassFactory& Get();

	const TMap<FString, UClass*> GetClassRegistry() const { return ClassRegistry; }

	//Generated classes register themselves here at module startup
	void RegisterClass(const FString& FOMClassName, UClass* (*GetClass)());
	void FlushPendingRegistrations();

	//Called by static initializers before the factory exists
	static void EnqueueRegistration(const FString& FOMClassName, UClass* (*GetClass)());

private:
	TMap<FString, UClass*> ClassRegistry;

	//Pending registrations from static initializers
	static TArray<TPair<FString, UClass* (*)()>>& GetPendingRegistrations()
	{
		static TArray<TPair<FString, UClass* (*)()>> PendingRegistrations;
		return PendingRegistrations;
	}
};