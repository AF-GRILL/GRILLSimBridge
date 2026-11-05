// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project includes
#include "HLATypeRegistryDefs.h"

//Unreal Engine includes
#include "CoreMinimal.h"

/// <summary>
/// Registry for all objects, interactions, and data types that are stored in the known HLA FOMs.
/// Contains separate maps for all types:
///   - Objects map keyed by FOM object full name (Ex: "HLAobjectRoot.BaseEntity.PhysicalEntity.Lifeform.Human").
///   - Interactions map keyed by FOM interaction full name (Ex: "HLAinteractionRoot.ActionRequestToObject.ActionRequestToObjectR").
///   - Map for each data type keyed by data type name (Ex: "RecordSetStruct").
///	    - Basic Types
///     - Simple Types
///     - Enum Types
///     - Array Types
///     - Fixed Types
///     - Variant Types
/// </summary>
class DISRUNTIME_API HLATypeRegistry
{
public:
	HLATypeRegistry();
	~HLATypeRegistry();

	/// <summary>
	/// Finds the HLABaseType associated with the provided data type name. Only scans through the maps for HLA data types. Does not look up objects or interactions.
	/// </summary>
	/// <param name="DataTypeToFind">The name of the data type as listed in the FOM (Ex: "RecordSetStruct").</param>
	/// <returns>The found HLABaseType.</returns>
	/// <exception cref="std::runtime_error">Thrown if no matching type was found in the maps.</exception>
	const HLABaseType& FindDataType(const FString& DataTypeToFind) const;
	/// <summary>
	/// Finds the HLAObjectAttribute data of the requested attribute within the provided object.
	/// </summary>
	/// <param name="ObjectName">The full name of the Object that owns the attribute as listed in the FOM (Ex: "HLAobjectRoot.BaseEntity.PhysicalEntity.Lifeform.Human").</param>
	/// <param name="AttributeName">The name of the attribute as listed in the FOM (Ex: "Health").</param>
	/// <returns>The located object attribute data. Returns nullptr if no attribute was found.</returns>
	const HLAObjectAttribute* FindObjectAttribute(const FString& ObjectName, const FString& AttributeName) const;
	/// <summary>
	/// Finds the HLAInteractionParameter data of the requested parameter within the provided interaction.
	/// </summary>
	/// <param name="InteractionName">The full name of the Interaction that owns the interaction as listed in the FOM (Ex: "HLAinteractionRoot.ActionRequestToObject.ActionRequestToObjectR").</param>
	/// <param name="ParameterName">The name of the parameter as listed in the FOM (Ex: "AcknowledgementProtocol").</param>
	/// <returns>The located interaction parameter data. Returns nullptr if no parameter was found.</returns>
	const HLAInteractionParameter* FindInteractionParameter(const FString& InteractionName, const FString& ParameterName) const;
	/// <summary>
	/// Empties all maps.
	/// </summary>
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
