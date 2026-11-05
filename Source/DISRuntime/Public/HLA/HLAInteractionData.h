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

namespace rti1516_2025
{
	class InteractionClassHandle;
}

/// <summary>
/// Keeps track of a specific Interaction.
/// This is the root class for all CodeGenerator generated Interaction classes.
/// Holds the FOM name for the Interaction, the Interaction Class Handle, and functions to send the Interaction and to encode it for sending.
/// </summary>
UCLASS(BlueprintType, Abstract)
class DISRUNTIME_API UHLAInteractionData : public UHLASimElementData
{
	GENERATED_BODY()

public:
	/// <summary>
	/// Sends the Interaction to the RTI. Verifies the RTI knows this federate is publishing Interactions of this type prior to sending.
	/// </summary>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Interaction Data")
	void Send();
	/// <summary>
	/// Sends a directed Interaction to the RTI. Verifies the RTI knows this federate is publishing directed Interactions of this type prior to sending.
	/// </summary>
	/// <param name="Target">The target Object of the directed Interaction.</param>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Interaction Data")
	void SendDirected(const UHLAObjectData* Target);

	TUniquePtr<rti1516_2025::InteractionClassHandle> HlaInteractionClassHandle;

protected:
	/// <summary>
	/// Encodes all parameters of this Interaction class.
	/// </summary>
	/// <returns>A map containing all of the encoded parameters.</returns>
	virtual rti1516_2025::ParameterHandleValueMap EncodeParameters() { return rti1516_2025::ParameterHandleValueMap(); };
	/// <summary>
	/// Encodes the given parameter and places it into the given parameter value map.
	/// </summary>
	/// <param name="ParameterName">The name of the parameter to encode.</param>
	/// <param name="ParameterData">The value of the parameter to encode.</param>
	/// <param name="ParameterMap">The map to place the encoded parameter in.</param>
	void EncodeParameterIntoValueMap(const FString& ParameterName, const UHLAValue* ParameterData, rti1516_2025::ParameterHandleValueMap& ParameterMap);

private:
	/// <summary>
	/// Retrieves the data of the given parameter name from the HLA Registry. 
	/// </summary>
	/// <param name="Registry">A reference to the registry that stores all of the FOM types.</param>
	/// <param name="ParameterName">The parameter name to retrieve the data of.</param>
	/// <returns>The data that was stored in the HLA Registry for the Interaction.</returns>
	const HLAInteractionParameter* GetParameterData(const HLATypeRegistry& Registry, const FString& ParameterName);

	HLAFomManager* FomManager;
	TMap<FString, HLAInteractionParameter> KnownParameterData;
};