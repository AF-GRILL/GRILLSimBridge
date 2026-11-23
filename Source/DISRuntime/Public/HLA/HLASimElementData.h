// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLAEnumsAndStructs.h"
#include "HLAValue.h"

//Unreal Engine headers
#include "CoreMinimal.h"

//Generated header
#include "HLASimElementData.generated.h"

//Forward declarations
class UHLARTISubsystem;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAData, Log, All);

/**
 * Root class for all Object and Interaction data classes.
 * Holds the FOM name for the represented class and functions for placing given generic data into the class's appropriate properties.
 */
UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLASimElementData : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "GRILL DIS|HLA|HLA Sim Element Data")
	FString FomClassName;

	/**
	 * Places the given data into the class's appropriate property.
	 * @param DataToDecode An array of the data to fill the class's property with.
	 */
	void PostDecode(const TArray<FHLAPropertyData>& DataToDecode);

protected:

	UHLAValue* GetValueFromPropertyName(const FString& PropertyName);

	/**
	 * Called after a property is decoded within PostDecode. Allows for any further desired processing of the property.
	 * @param Decoded The data of the variable that was updated.
	 */
	virtual void OnPropertyDecoded(const FHLAPropertyData& Decoded) {};

	/**
	 * Gets a reference to the RTI Subsystem.
	 * @return The RTI Subsystem reference.
	 */
	UHLARTISubsystem* GetRtiSubsystem();

	TWeakObjectPtr<UHLARTISubsystem> RtiSubsystem;

private:
	/**
	 * Casts the given data to the appropriate data type that is stored within the given property and sets the property with it.
	 * @param Property The property that is to have the data placed into it.
	 * @param TargetMemory The memory of the target property.
	 * @param HLAValue The data to set the property with.
	 */
	void AssignValueToProperty(FProperty* Property, void* TargetMemory, UHLAValue* HLAValue);
	void GetPropertyAndPropertyMemory(const FString& PropertyName, FProperty*& Property, void*& PropertyMemory);
	UHLAValue* AssignPropertToValue(FProperty* Property, void* PropertyMemory);
};