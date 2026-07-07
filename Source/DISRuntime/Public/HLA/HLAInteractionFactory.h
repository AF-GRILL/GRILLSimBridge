// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAInteractionFactory.generated.h"

//Forward declarations
class UHLAInteractionData;

UCLASS()
class DISRUNTIME_API UHLAInteractionFactory : public UObject
{
    GENERATED_BODY()
public:
    static UHLAInteractionFactory& Get();

    // Generated classes register themselves here at module startup
    void RegisterClass(const FString& FOMInteractionName, UClass* Class);
    void FlushPendingRegistrations();

    // Called by static initializers before the factory exists
    static void EnqueueRegistration(const FString& FOMInteractionName, UClass* Class);

private:
    TMap<FString, UClass*> InteractionRegistry;

    // Pending registrations from static initializers
    static TArray<TPair<FString, UClass*>>& GetPendingRegistrations()
    {
        // Local static — guaranteed to exist before any other static
        static TArray<TPair<FString, UClass*>> PendingRegistrations;
        return PendingRegistrations;
    }
};