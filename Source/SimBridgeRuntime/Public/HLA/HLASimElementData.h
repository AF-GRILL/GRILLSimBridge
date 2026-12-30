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
class SIMBRIDGERUNTIME_API UHLASimElementData : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "GRILL SimBridge|HLA|HLA Sim Element Data")
	FString FomClassName;

	/**
	 * Places the given data into the class's appropriate property.
	 * @param DataToDecode An array of the data to fill the class's property with.
	 */
	void PostDecode(const TArray<FHLAPropertyData>& DataToDecode);

protected:

	/**
	 * Retrieves the value associated with the given class property name as an HLAValue.
	 * @param PropertyName The name of the class property.
	 * @return The HLAValue representation of the given property name.
	 */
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
	/**
	 * Retrieves the property and property memory for the given class property name.
	 * @param PropertyName The name of a class property to get the property and memory for.
	 * @param Property The property of the given name.
	 * @param PropertyMemory The memory of the property.
	 */
	void GetPropertyAndPropertyMemory(const FString& PropertyName, FProperty*& Property, void*& PropertyMemory);
	/**
	 * Converts the given property to an HLAValue.
	 * @param Property The property to convert to an HLAValue.
	 * @param PropertyMemory The memory of the property to convert to an HLAValue.
	 * @return The HLAValue representation of the given property.
	 */
	UHLAValue* AssignPropertyToValue(FProperty* Property, void* PropertyMemory);
};