// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLATypeRegistry.h"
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

	bool LoadFomXmlIntoRegistry(FString XmlSourcePath);
	void GenerateFomDataTypes(FString FomFullFilePath);

	std::unique_ptr<HLATypeRegistry> Registry;

private:
	void InitializeBasicDataTypes();
	void InitializeSimpleDataTypes();
	void InitializeEnumDataTypes();
	void InitializeArrayDataTypes();

	bool ParseFomObjects(pugi::xml_node StartNode);
	bool ParseFomDataTypes(pugi::xml_node StartNode);
	bool ParseFomInteractions(pugi::xml_node StartNode);
	HLAPrimitiveType ParseBasicDataPrimitiveType(HLABasicType BasicDataNode);
};
