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

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHLAPropertyUpdated, const FHLAPropertyDataWithDataType&, PropertyName);

/// <summary>
/// Root class for all Object and Interaction data classes.
/// Holds the FOM name for the represented class and functions for placing given generic data into the class's appropriate properties.
/// </summary>
UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLASimElementData : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Called when a property on the data class is updated.
	 * Passes the updated property data as a parameter.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|HLA Sim Element Data|Event")
	FHLAPropertyUpdated OnPropertyUpdated;

	UPROPERTY(BlueprintReadOnly, Category = "GRILL DIS|HLA|HLA Sim Element Data")
	FString FomClassName;

	/// <summary>
	/// Places the given data into the class's appropriate property.
	/// </summary>
	/// <param name="DataToDecode">An array of the data to fill the class's property with.</param>
	void PostDecode(const TArray<FHLAPropertyDataWithDataType>& DataToDecode);

protected:
	/// <summary>
	/// Casts the given data to the appropriate data type that is stored within the given property and sets the property with it.
	/// </summary>
	/// <param name="Property">The property that is to have the data placed into it.</param>
	/// <param name="TargetMemory">The memory of the target property.</param>
	/// <param name="HLAValue">The data to set the property with.</param>
	void AssignValueToProperty(FProperty* Property, void* TargetMemory, UHLAValue* HLAValue);
	/// <summary>
	/// Gets a reference to the RTI Subsystem.
	/// </summary>
	/// <returns>The RTI Subsystem reference.</returns>
	UHLARTISubsystem* GetRtiSubsystem();

	TWeakObjectPtr<UHLARTISubsystem> RtiSubsystem;
	TMap<FString, FProperty*> PropertyCache;
};