// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLATypeRegistry.h"
#include "HLACodeGenerator.h"
#include "pugixml/pugixml.hpp"
#include <memory>

DECLARE_LOG_CATEGORY_EXTERN(LogFomManager, Log, All);

/**
 *
 */
class DISRUNTIME_API HLAFomManager
{
public:
	HLAFomManager();

	bool ClearAndLoadNewFomXmlIntoRegistry(const FString& FomFullFilePath);
	bool LoadFomXmlIntoRegistry(const FString& FomFullFilePath);
	void GenerateFomCode(const FString& FomFullFilePath);

	const HLATypeRegistry& GetRegistry() const { return *Registry; }

private:
	void InitializeBasicDataTypes();
	void InitializeSimpleDataTypes();
	void InitializeEnumDataTypes();
	void InitializeArrayDataTypes();

	bool ParseFomObjects(const pugi::xml_node& StartNode, const FString& RunningFullName, const TMap<FString, HLAObjectAttribute>& RunningAttributeList = TMap<FString, HLAObjectAttribute>());
	bool ParseFomDataTypes(const pugi::xml_node& StartNode);
	bool ParseFomInteractions(const pugi::xml_node& StartNode, const FString& RunningFullName);
	void ParseBasicDataPrimitiveAndSemanticTypes(const HLABasicType& BasicDataNode, HLAPrimitiveType& PrimitiveType, HLASemantic& SemanticType);

	std::unique_ptr<HLACodeGenerator> CodeGenerator;
	std::unique_ptr<HLATypeRegistry> Registry;
};
