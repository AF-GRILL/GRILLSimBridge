// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAStructFactory.generated.h"

//Forward declarations
class UHLAValue;
class FHLAEncodedElement;
namespace rti1516_2025
{
	class VariableLengthData;
}

struct FHLAStructTypeInfo
{
	UScriptStruct* (*GetScriptStruct)() = nullptr;
	void (*AssignFromValue)(void* StructInstance, const UHLAValue* Value) = nullptr;
	UHLAValue* (*ToHLAValue)(const void* StructInstance) = nullptr;
	FHLAEncodedElement(*FormEncodedElement)(const void* StructInstance) = nullptr;
	rti1516_2025::VariableLengthData(*Encode)(const void* StructInstance) = nullptr;
};

UCLASS()
class DISRUNTIME_API UHLAStructFactory : public UObject
{
	GENERATED_BODY()

public:
	static UHLAStructFactory& Get();

	const TMap<FString, FHLAStructTypeInfo>& GetStructNameRegistry() const { return HLAStructNameRegistry; };
	const TMap<UScriptStruct*, FHLAStructTypeInfo>& GetStructScriptRegistry() const { return HLAStructScriptRegistry; };

	//Generated structs register themselves here at module startup
	void RegisterStruct(const FString& StructFOMName, FHLAStructTypeInfo StructInfo);
	void FlushPendingRegistrations();

	//Called by static initializers before the factory exists
	static void EnqueueRegistration(const FString& StructFOMName, FHLAStructTypeInfo StructInfo);

private:
	TMap<FString, FHLAStructTypeInfo> HLAStructNameRegistry;
	TMap<UScriptStruct*, FHLAStructTypeInfo> HLAStructScriptRegistry;

	//Pending registrations from static initializers
	static TArray<TPair<FString, FHLAStructTypeInfo>>& GetPendingStructRegistrations()
	{
		static TArray<TPair<FString, FHLAStructTypeInfo>> PendingStructRegistrations;
		return PendingStructRegistrations;
	}
};