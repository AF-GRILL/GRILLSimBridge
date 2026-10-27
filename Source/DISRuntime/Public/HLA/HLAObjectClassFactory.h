// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAObjectClassFactory.generated.h"

class UHLAObjectClassData;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAObjectClassFactory, Log, All);

UCLASS()
class DISRUNTIME_API UHLAObjectClassFactory : public UObject
{
	GENERATED_BODY()
public:
	static UHLAObjectClassFactory& Get();

	const TMap<FString, TSubclassOf<UHLAObjectClassData>> GetClassRegistry() const { return ClassRegistry; }

	//Generated classes register themselves here at module startup
	void RegisterClass(const FString& FOMClassName, TSubclassOf<UHLAObjectClassData> Class);
	void FlushPendingRegistrations();

	//Called by static initializers before the factory exists
	template<typename T> requires std::derived_from<T, UHLAObjectClassData>
	static void EnqueueRegistration(const FString& FOMClassName)
	{
		GetPendingRegistrations().Add({ FOMClassName, &T::StaticClass });
	}

private:
	TMap<FString, TSubclassOf<UHLAObjectClassData>> ClassRegistry;

	//Pending registrations from static initializers
	static TArray<TPair<FString, UClass* (*)()>>& GetPendingRegistrations()
	{
		static TArray<TPair<FString, UClass* (*)()>> PendingRegistrations;
		return PendingRegistrations;
	}
};