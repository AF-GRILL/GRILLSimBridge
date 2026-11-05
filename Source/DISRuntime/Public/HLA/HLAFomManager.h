// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLACodeGenerator.h"
#include "HLATypeRegistry.h"

//Unreal Engine headers
#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"

//Third party headers
#include <pugixml/pugixml.hpp>

//Standard library headers
#include <memory>

DECLARE_LOG_CATEGORY_EXTERN(LogFomManager, Log, All);

/**
 *
 */
class DISRUNTIME_API HLAFomManager
{
public:
	/// <summary>
	/// Default constructor. Initializes both the CodeGenerator and Registry references.
	/// </summary>
	HLAFomManager();

	/// <summary>
	/// Clears the current HLARegistry. Keeps all data types that are predefined by the IEEE 1516-2025 HLA standard.
	/// </summary>
	void ClearAllFomTypesFromRegistry();
	/// <summary>
	/// Loads the provided FOM into the HLA registry. If a FOM was already loaded, any duplicate values are overridden with the new FOM's values.
	/// </summary>
	/// <param name="FomFullFilePath">The full file path to the new FOM to load.</param>
	/// <returns>Whether or not the new FOM XML was parsed successfully. Returns false if the registry was partially populated.</returns>
	bool LoadFomXmlIntoRegistry(const FString& FomFullFilePath);
	/// <summary>
	/// Tells the CodeGenerator to generate all HLA classes, structs, and enums using the values currently stored in the Registry.
	/// </summary>
	/// <param name="FomFullFilePaths">The full file paths to all of the FOMs to generate code for.</param>
	void GenerateFomCode(const TArray<FFilePath>& FomFullFilePaths);

	/// <summary>
	/// Gets a reference to the HLA Registry.
	/// </summary>
	/// <returns>The HLA Registry reference.</returns>
	const HLATypeRegistry& GetRegistry() const { return *Registry; }

private:
	/// <summary>
	/// Populates the HLA Registry with all basic types that the HLA IEEE documentation details (IEEE 1516.2-2025 Section 4.14.3).
	/// </summary>
	void InitializeBasicDataTypes();
	/// <summary>
	/// Populates the HLA Registry with all simple types that the HLA IEEE documentation details (IEEE 1516.2-2025 Section 4.14.4).
	/// </summary>
	void InitializeSimpleDataTypes();
	/// <summary>
	/// Populates the HLA Registry with all enum types that the HLA IEEE documentation details (IEEE 1516.2-2025 Section 4.14.5).
	/// </summary>
	void InitializeEnumDataTypes();
	/// <summary>
	/// Populates the HLA Registry with all array types that the HLA IEEE documentation details (IEEE 1516.2-2025 Section 4.14.6).
	/// </summary>
	void InitializeArrayDataTypes();

	/// <summary>
	/// Iterates through the provided XML node to find and add all Object classes that are children of the node and their attributes.
	/// The StartNode should always be an XML "objectClass" tag.
	/// </summary>
	/// <param name="StartNode">The Object class to add to the registry. Should always be an XML "objectClass" tag.</param>
	/// <param name="RunningFullName">The current full name of the Object class. Should always be the full name of this object's parent. Ex: "HLAobjectRoot.BaseEntity.PhysicalEntity".</param>
	/// <returns>Whether or not the provided XML node was successfully parsed.</returns>
	bool ParseFomObjects(const pugi::xml_node& StartNode, const FString& RunningFullName);
	/// <summary>
	/// Iterates through the provided XML node to find and add all FOM data types.
	/// The StartNode should always be an XML "dataTypes" tag.
	/// </summary>
	/// <param name="StartNode">The XML "dataType" node that is the root of all data types listed in the FOM.</param>
	/// <returns>Whether or not the provided XML node was successfully parsed.</returns>
	bool ParseFomDataTypes(const pugi::xml_node& StartNode);
	/// <summary>
	/// Iterates through the provided XML node to find and add all Interaction classes that are children of the node and their attributes.
	/// The StartNode should always be an XML "interactionClass" tag.
	/// </summary>
	/// <param name="StartNode">The Interaction class to add to the registry. Should always be an XML "interactionClass" tag</param>
	/// <param name="RunningFullName">The current full name of the Interaction class. Should always be the full name of this interaction's parent. Ex: "HLAinteractionRoot.Fire.WeaponFire".</param>
	/// <returns>Whether or not the provided XML node was successfully parsed.</returns>
	bool ParseFomInteractions(const pugi::xml_node& StartNode, const FString& RunningFullName);
	/// <summary>
	/// Determines the primitive and semantic types of the provided HLABasicType.
	/// </summary>
	/// <param name="BasicDataNode">The HLABasicType to get the primitive and semantic types of.</param>
	/// <param name="PrimitiveType">The primitive type of the given basic data. Ex: uint8, int32, float, double, etc</param>
	/// <param name="SemanticType">The semantic type of the given basic data. Ex: bool, wchar, char, octet, etc</param>
	void ParseBasicDataPrimitiveAndSemanticTypes(const HLABasicType& BasicDataNode, HLAPrimitiveType& PrimitiveType, HLASemantic& SemanticType);

	/// <summary>
	/// Scans through data types that rely on other data types (Ex: Enum and Simple Type Representation field) and resolves their representation type.
	/// </summary>
	void ResolvePendingRepresentations();

	std::unique_ptr<HLACodeGenerator> CodeGenerator;
	std::unique_ptr<HLATypeRegistry> Registry;
};
