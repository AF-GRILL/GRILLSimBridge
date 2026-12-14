// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLASimElementData.h"
#include "HLATypeRegistryDefs.h"
#include "HLAValue.h"

//Unreal Engine headers
#include "CoreMinimal.h"

//Third party headers
#include <RTI/TypeDefs.h>

//Generated header
#include "HLAInteractionData.generated.h"

//Forward declarations
class UHLAObjectData;
class HLATypeRegistry;
class HLAFomManager;

DECLARE_LOG_CATEGORY_EXTERN(LogHLAInteractionData, Log, All);

DECLARE_DYNAMIC_DELEGATE_OneParam(FHLAInteractionHandler, UHLAInteractionData*, Interaction);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHLAInteractionMulticast, UHLAInteractionData*, Interaction);

namespace rti1516_2025
{
	class InteractionClassHandle;
}

/**
 * Keeps track of a specific Interaction.
 * This is the root class for all CodeGenerator generated Interaction classes.
 * Holds the FOM name for the Interaction, the Interaction Class Handle, and functions to send the Interaction and to encode it for sending.
 */
UCLASS(BlueprintType, Abstract)
class SIMBRIDGERUNTIME_API UHLAInteractionData : public UHLASimElementData
{
	GENERATED_BODY()

public:
	/**
	 * Sends the Interaction to the RTI. Verifies the RTI knows this federate is publishing Interactions of this type prior to sending.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|HLA|Interaction Data")
	void Send();
	/**
	 * Sends a directed Interaction to the RTI. Verifies the RTI knows this federate is publishing directed Interactions of this type prior to sending.
	 * @param Target The target Object of the directed Interaction.
	 */
	UFUNCTION(BlueprintCallable, Category = "GRILL SimBridge|HLA|Interaction Data")
	void SendDirected(const UHLAObjectData* Target);

	TUniquePtr<rti1516_2025::InteractionClassHandle> HlaInteractionClassHandle;

protected:
	/**
	 * Encodes all parameters of this Interaction class.
	 * @return A map containing all of the encoded parameters.
	 */
	virtual rti1516_2025::ParameterHandleValueMap EncodeParameters() { return rti1516_2025::ParameterHandleValueMap(); };
	/**
	 * Encodes the given parameter and places it into the given parameter value map.
	 * @param ParameterName The name of the parameter to encode.
	 * @param ParameterData The value of the parameter to encode.
	 * @param ParameterMap The map to place the encoded parameter in.
	 */
	void EncodeParameterIntoValueMap(const FString& ParameterName, const UHLAValue* ParameterData, rti1516_2025::ParameterHandleValueMap& ParameterMap);

private:
	/**
	 * Retrieves the data of the given parameter name from the HLA Registry.
	 * @param Registry A reference to the registry that stores all of the FOM types.
	 * @param ParameterName The parameter name to retrieve the data of.
	 * @return The data that was stored in the HLA Registry for the Interaction.
	 */
	const HLAInteractionParameter* GetParameterData(const HLATypeRegistry& Registry, const FString& ParameterName);

	HLAFomManager* FomManager;
	TMap<FString, HLAInteractionParameter> KnownParameterData;
};

struct FHLAInteractionDispatcher
{
	void Bind(UClass* Class, const FHLAInteractionHandler& Handler)
	{
		if (Class)
		{
			Handlers.FindOrAdd(Class).AddUnique(Handler);
		}
	}

	void Unbind(UClass* Class, const FHLAInteractionHandler& Handler)
	{
		if (FHLAInteractionMulticast* foundInteractionHandler = Handlers.Find(Class))
		{
			foundInteractionHandler->Remove(Handler);
		}
	}

	void Dispatch(UHLAInteractionData* ClassToDispatch)
	{
		if (ClassToDispatch)
		{
			if (FHLAInteractionMulticast* foundInteractionHandler = Handlers.Find(ClassToDispatch->GetClass()))
			{
				foundInteractionHandler->Broadcast(ClassToDispatch);
			}
		}
	}

private:
	TMap<TWeakObjectPtr<UClass>, FHLAInteractionMulticast> Handlers;
};