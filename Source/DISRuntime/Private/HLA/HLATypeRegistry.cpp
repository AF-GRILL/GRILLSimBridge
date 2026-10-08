// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLATypeRegistry.h"
#include <stdexcept>

HLATypeRegistry::HLATypeRegistry()
{}

HLATypeRegistry::~HLATypeRegistry()
{}

const HLABaseType& HLATypeRegistry::FindDataType(const FString& DataTypeToFind) const
{
	if (const auto* basicTypeRegistryEntry = BasicTypes.Find(DataTypeToFind))
	{
		return *basicTypeRegistryEntry->Get();
	}
	else if (const auto* simpleTypeRegistryEntry = SimpleTypes.Find(DataTypeToFind))
	{
		return *simpleTypeRegistryEntry->Get();
	}
	else if (const auto* enumTypeRegistryEntry = EnumTypes.Find(DataTypeToFind))
	{
		return *enumTypeRegistryEntry->Get();
	}
	else if (const auto* arrayTypeRegistryEntry = ArrayTypes.Find(DataTypeToFind))
	{
		return *arrayTypeRegistryEntry->Get();
	}
	else if (const auto* fixedTypeRegistryEntry = FixedTypes.Find(DataTypeToFind))
	{
		return *fixedTypeRegistryEntry->Get();
	}
	else if (const auto* variantTypeRegistryEntry = VariantTypes.Find(DataTypeToFind))
	{
		return *variantTypeRegistryEntry->Get();
	}
	else
	{
		throw std::runtime_error("Given data type was not contained in any of the given FOM XMLs. Unknown data type: " + std::string(TCHAR_TO_UTF8(*DataTypeToFind)));
	}
}

template <typename TEntry, typename TMember>
static const TMember* FindInheritedMember(
	const TMap<FString, TSharedPtr<TEntry>>& Entries,
	TMap<FString, TMember> TEntry::* MembersPtr,
	const FString& EntryName,
	const FString& MemberName)
{
	const FString* Current = &EntryName;
	//Cap at a depth of 64 in case of cyclic registry lookups
	for (int32 Depth = 0; Depth < 64; ++Depth)
	{
		const TSharedPtr<TEntry>* Entry = Entries.Find(*Current);
		if (!Entry || !Entry->IsValid())
		{
			return nullptr;
		}

		if (const TMember* Found = ((*Entry).Get()->*MembersPtr).Find(MemberName))
		{
			return Found;
		}

		Current = &(*Entry)->ParentFullName;
	}
	return nullptr;
}

const HLAObjectAttribute* HLATypeRegistry::FindObjectAttribute(const FString& ObjectName, const FString& AttributeName) const
{
	return FindInheritedMember(Objects, &HLAObject::DeclaredAttributes, ObjectName, AttributeName);
}

const HLAInteractionParameter* HLATypeRegistry::FindInteractionParameter(const FString& InteractionName, const FString& ParameterName) const
{
	return FindInheritedMember(Interactions, &HLAInteraction::DeclaredParameters, InteractionName, ParameterName);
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
