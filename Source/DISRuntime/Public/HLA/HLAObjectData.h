// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLAEnumsAndStructs.h"
#include "HLAInteractionData.h"
#include "HLAMapHandleHashing.h"
#include "HLASimElementData.h"
#include "HLATypeRegistryDefs.h"

//Unreal Engine headers
#include "CoreMinimal.h"

//Third party headers
#include <RTI/TypeDefs.h>

//Generated header
#include "HLAObjectData.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogHLAObjectData, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHLAObjectRemoved);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHLAAttributeChanged);

/**
 * Keeps track of a specific Object.
 * This is the root class for all CodeGenerator generated Object classes.
 * Holds the FOM name for the Object, the Object Class Handle and Object Interaction Handle, the attributes that are to be handled by this obect, 
 * and functions for communicating attribute updates to the RTI.
 */
UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLAObjectData : public UHLASimElementData
{
	GENERATED_BODY()

public:
	/**
	 * Called when this object class is removed from tracking maps in the Federate Ambassador and should be removed from the sim.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|Object Data|Event")
	FHLAObjectRemoved OnObjectRemoved;

	void HandleDirectedInteractionReceived(UHLAInteractionData* ReceivedDirectedInteraction)
	{
		DirectedDispatcher.Dispatch(ReceivedDirectedInteraction);
	}

	/**
	 * Provides the most recent attribute values to the RTI for the requested attributes.
	 * @param AttributesToUpdate The attributes whose most recent values are being requested.
	 */
	void ProvideAttributeValueUpdates(const rti1516_2025::AttributeHandleSet& AttributesToUpdate);
	/**
	 * Sends the values associated with the given attributes to the RTI.
	 * @param AttributesToUpdate The attributes to send new values for.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Object Data")
	void UpdateAttributeValues(const TArray<FString>& AttributesToUpdate);
	/**
	 * Sends the values for all attributes this object is set to publish to the RTI.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Object Data")
	void UpdateAllAttributesBeingPublished();

	void AddNewHandledAttribute(const rti1516_2025::AttributeHandle& Handle, const HLAObjectAttribute& Data);

	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Object Data")
	void BindToDirectedInteraction(TSubclassOf<UHLAInteractionData> InteractionClass, const FHLAInteractionHandler& Handler)
	{
		DirectedDispatcher.Bind(InteractionClass, Handler);
	}

	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Object Data")
	void UnbindFromDirectedInteraction(TSubclassOf<UHLAInteractionData> InteractionClass, const FHLAInteractionHandler& Handler)
	{
		DirectedDispatcher.Unbind(InteractionClass, Handler);
	}

	TUniquePtr<rti1516_2025::ObjectClassHandle> HlaObjectClassHandle;
	TUniquePtr<rti1516_2025::ObjectInstanceHandle> HlaObjectInstanceHandle;

	UPROPERTY(BlueprintReadOnly, Category = "GRILL DIS|HLA|Object Data")
	FString ObjectInstanceName;

	bool LocallyOwned = false;

protected:
	void OnPropertyDecoded(const FHLAPropertyData& Decoded) override;

private:
	FHLAInteractionDispatcher DirectedDispatcher;

	TMap<FString, rti1516_2025::AttributeHandle> AttributeNameToHandleMap;
	TMap<FString, HLAObjectAttribute> AttributeNameToDataMap;
	TMap<rti1516_2025::AttributeHandle, rti1516_2025::VariableLengthData> MostRecentAttributeValues;
};