// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLATypeRegistryDefs.h"

//Unreal Engine headers
#include "CoreMinimal.h"

/**
 * Registry for all objects, interactions, and data types that are stored in the known HLA FOMs.
 * Contains separate maps for all types:
 *   - Objects map keyed by FOM object full name (Ex: "HLAobjectRoot.BaseEntity.PhysicalEntity.Lifeform.Human").
 *   - Interactions map keyed by FOM interaction full name (Ex: "HLAinteractionRoot.ActionRequestToObject.ActionRequestToObjectR").
 *   - Map for each data type keyed by data type name (Ex: "RecordSetStruct").
 *	    - Basic Types
 *     - Simple Types
 *     - Enum Types
 *     - Array Types
 *     - Fixed Types
 *     - Variant Types
 */
class SIMBRIDGERUNTIME_API HLATypeRegistry
{
public:
	HLATypeRegistry();
	~HLATypeRegistry();

	/**
	 * Finds the HLABaseType associated with the provided data type name. Only scans through the maps for HLA data types. Does not look up objects or interactions.
	 * @param DataTypeToFind The name of the data type as listed in the FOM (Ex: "RecordSetStruct").
	 * @return The found HLABaseType.
	 * @throw std::runtime_error Thrown if no matching type was found in the maps.</exception>
	 */
	const HLABaseType& FindDataType(const FString& DataTypeToFind) const;
	/**
	 * Finds the HLAObjectAttribute data of the requested attribute within the provided object.
	 * @param ObjectName The full name of the Object that owns the attribute as listed in the FOM (Ex: "HLAobjectRoot.BaseEntity.PhysicalEntity.Lifeform.Human").
	 * @param AttributeName The name of the attribute as listed in the FOM (Ex: "Health").
	 * @return The located object attribute data. Returns nullptr if no attribute was found.
	 */
	const HLAObjectAttribute* FindObjectAttribute(const FString& ObjectName, const FString& AttributeName) const;
	/**
	 * Finds the HLAInteractionParameter data of the requested parameter within the provided interaction.
	 * @param InteractionName The full name of the Interaction that owns the interaction as listed in the FOM (Ex: "HLAinteractionRoot.ActionRequestToObject.ActionRequestToObjectR").
	 * @param ParameterName The name of the parameter as listed in the FOM (Ex: "AcknowledgementProtocol").
	 * @return The located interaction parameter data. Returns nullptr if no parameter was found.
	 */
	const HLAInteractionParameter* FindInteractionParameter(const FString& InteractionName, const FString& ParameterName) const;
	/**
	 * Gets every HLAObjectAttribute available on the provided object, including attributes inherited from all of its parent objects.
	 * @param ObjectName The full name of the Object as listed in the FOM (Ex: "HLAobjectRoot.BaseEntity.PhysicalEntity.Lifeform.Human").
	 * @param OutAttributes Filled with pointers to the attributes. Ordered most-derived object first, ending at the root object.
	 * @return True if the object was found in the registry (even if it has no attributes). False if the object was not found.
	 */
	bool GetAllObjectAttributes(const FString& ObjectName, TArray<const HLAObjectAttribute*>& OutAttributes) const;
	/**
	 * Gets every HLAInteractionParameter available on the provided interaction, including parameters inherited from all of its parent interactions.
	 * @param InteractionName The full name of the Interaction as listed in the FOM (Ex: "HLAinteractionRoot.ActionRequestToObject.ActionRequestToObjectR").
	 * @param OutParameters Filled with pointers to the parameters. Ordered most-derived interaction first, ending at the root interaction.
	 * @return True if the interaction was found in the registry (even if it has no parameters). False if the interaction was not found.
	 */
	bool GetAllInteractionParameters(const FString& InteractionName, TArray<const HLAInteractionParameter*>& OutParameters) const;
	/**
	 * Empties all maps.
	 */
	void ClearAllTypes();

	TMap<FString, TSharedPtr<HLAObject>> Objects;
	TMap<FString, TSharedPtr<HLAInteraction>> Interactions;
	TMap<FString, TSharedPtr<HLABasicType>> BasicTypes;
	TMap<FString, TSharedPtr<HLASimpleType>> SimpleTypes;
	TMap<FString, TSharedPtr<HLAEnumType>> EnumTypes;
	TMap<FString, TSharedPtr<HLAArrayType>> ArrayTypes;
	TMap<FString, TSharedPtr<HLAFixedType>> FixedTypes;
	TMap<FString, TSharedPtr<HLAVariantType>> VariantTypes;
};
