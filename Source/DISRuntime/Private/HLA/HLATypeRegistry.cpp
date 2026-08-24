// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLATypeRegistry.h"
#include <stdexcept>

HLATypeRegistry::HLATypeRegistry()
{
}

HLATypeRegistry::~HLATypeRegistry()
{
}

const HLABaseType& HLATypeRegistry::FindDataType(const FString& DataTypeToFind) const
{
	if (const auto& basicTypeRegistryEntry = BasicTypes.Find(DataTypeToFind); basicTypeRegistryEntry)
	{
		return *basicTypeRegistryEntry->Get();
	}
	else if (const auto& simpleTypeRegistryEntry = SimpleTypes.Find(DataTypeToFind); simpleTypeRegistryEntry)
	{
		return *simpleTypeRegistryEntry->Get();
	}
	else if (const auto& enumTypeRegistryEntry = EnumTypes.Find(DataTypeToFind); enumTypeRegistryEntry)
	{
		return *enumTypeRegistryEntry->Get();
	}
	else if (const auto& arrayTypeRegistryEntry = ArrayTypes.Find(DataTypeToFind); arrayTypeRegistryEntry)
	{
		return *arrayTypeRegistryEntry->Get();
	}
	else if (const auto& fixedTypeRegistryEntry = FixedTypes.Find(DataTypeToFind); fixedTypeRegistryEntry)
	{
		return *fixedTypeRegistryEntry->Get();
	}
	else if (const auto& variantTypeRegistryEntry = VariantTypes.Find(DataTypeToFind); variantTypeRegistryEntry)
	{
		return *variantTypeRegistryEntry->Get();
	}
	else
	{
		throw std::runtime_error("Given data type was not contained in any of the given FOM XMLs. Unknown data type: " + std::string(TCHAR_TO_UTF8(*DataTypeToFind)));
	}
}

void HLATypeRegistry::ClearAllTypes()
{
	Objects.Empty();
	Interactions.Empty();
	BasicTypes.Empty();
	SimpleTypes.Empty();
	EnumTypes.Empty();
	ArrayTypes.Empty();
	FixedTypes.Empty();
	VariantTypes.Empty();
}
