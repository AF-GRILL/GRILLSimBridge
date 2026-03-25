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
class DISRUNTIME_API UHLAFomManager
{
public:
	UHLAFomManager();

	void LoadFomXmlIntoRegistry(std::string XmlSourcePath);

	std::unique_ptr<UHLATypeRegistry> Registry;

private:
	void InitializeBasicDataTypes();
	void InitializeSimpleDataTypes();
	void InitializeEnumDataTypes();
	void InitializeArrayDataTypes();

	void ParseFomObjects(pugi::xml_node StartNode, HLAObject* ParentObject);
	void ParseFomDataTypes(pugi::xml_node StartNode);
	void ParseFomInteractions(pugi::xml_node StartNode, HLAInteraction* ParentInteraction);
	HLAPrimitiveType ParseBasicDataPrimitiveType(HLABasicType BasicDataNode);
};
