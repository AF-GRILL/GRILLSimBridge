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
 * Manager for loading, storing, and generating information associated with HLA FOMs.
 * 
 * Parses given FOM XMLs, stores them in the HLA Registry, and notifies the Code Generator to create HLA classes for all needed info. 
 */
class SIMBRIDGERUNTIME_API HLAFomManager
{
public:
	/**
	 * Default constructor. Initializes both the CodeGenerator and Registry references.
	 */
	HLAFomManager();

	/**
	 * Clears the current HLARegistry. Keeps all data types that are predefined by the IEEE 1516-2025 HLA standard.
	 */
	void ClearAllFomTypesFromRegistry();
	/**
	 * Loads the provided FOM into the HLA registry. If a FOM was already loaded, any duplicate values are overridden with the new FOM's values.
	 * @param FomFullFilePath The full file path to the new FOM to load.
	 * @return Whether or not the new FOM XML was parsed successfully. Returns false if the registry was partially populated.
	 */
	bool LoadFomXmlIntoRegistry(const FString& FomFullFilePath);
	/**
	 * Tells the CodeGenerator to generate all HLA classes, structs, and enums using the values currently stored in the Registry.
	 * @param FomFullFilePaths The full file paths to all of the FOMs to generate code for.
	 */
	void GenerateFomCode(const TArray<FFilePath>& FomFullFilePaths);

	/**
	 * Gets a reference to the HLA Registry.
	 * @return The HLA Registry reference.
	 */
	const HLATypeRegistry& GetRegistry() const { return *Registry; }

private:
	/**
	 * Populates the HLA Registry with all basic types that the HLA IEEE documentation details (IEEE 1516.2-2025 Section 4.14.3).
	 */
	void InitializeBasicDataTypes();
	/**
	 * Populates the HLA Registry with all simple types that the HLA IEEE documentation details (IEEE 1516.2-2025 Section 4.14.4).
	 */
	void InitializeSimpleDataTypes();
	/**
	 * Populates the HLA Registry with all enum types that the HLA IEEE documentation details (IEEE 1516.2-2025 Section 4.14.5).
	 */
	void InitializeEnumDataTypes();
	/**
	 * Populates the HLA Registry with all array types that the HLA IEEE documentation details (IEEE 1516.2-2025 Section 4.14.6).
	 */
	void InitializeArrayDataTypes();

	/**
	 * Iterates through the provided XML node to find and add all Object classes that are children of the node and their attributes.
	 * The StartNode should always be an XML "objectClass" tag.
	 * @param StartNode The Object class to add to the registry. Should always be an XML "objectClass" tag.
	 * @param RunningFullName The current full name of the Object class. Should always be the full name of this object's parent. Ex: "HLAobjectRoot.BaseEntity.PhysicalEntity".
	 * @return Whether or not the provided XML node was successfully parsed.
	 */
	bool ParseFomObjects(const pugi::xml_node& StartNode, const FString& RunningFullName);
	/**
	 * Iterates through the provided XML node to find and add all FOM data types.
	 * The StartNode should always be an XML "dataTypes" tag.
	 * @param StartNode The XML "dataType" node that is the root of all data types listed in the FOM.
	 * @return Whether or not the provided XML node was successfully parsed.
	 */
	bool ParseFomDataTypes(const pugi::xml_node& StartNode);
	/**
	 * Iterates through the provided XML node to find and add all Interaction classes that are children of the node and their attributes.
	 * The StartNode should always be an XML "interactionClass" tag.
	 * @param StartNode The Interaction class to add to the registry. Should always be an XML "interactionClass" tag
	 * @param RunningFullName The current full name of the Interaction class. Should always be the full name of this interaction's parent. Ex: "HLAinteractionRoot.Fire.WeaponFire".
	 * @return Whether or not the provided XML node was successfully parsed.
	 */
	bool ParseFomInteractions(const pugi::xml_node& StartNode, const FString& RunningFullName);
	/**
	 * Determines the primitive and semantic types of the provided HLABasicType.
	 * @param BasicDataNode The HLABasicType to get the primitive and semantic types of.
	 * @param PrimitiveType The primitive type of the given basic data. Ex: uint8, int32, float, double, etc
	 * @param SemanticType The semantic type of the given basic data. Ex: bool, wchar, char, octet, etc
	 */
	void ParseBasicDataPrimitiveAndSemanticTypes(const HLABasicType& BasicDataNode, HLAPrimitiveType& PrimitiveType, HLASemantic& SemanticType);

	/**
	 * Scans through data types that rely on other data types (Ex: Enum and Simple Type Representation field) and resolves their representation type.
	 */
	void ResolvePendingRepresentations();

	std::unique_ptr<HLACodeGenerator> CodeGenerator;
	std::unique_ptr<HLATypeRegistry> Registry;
};
