// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLATypeRegistry.h"

//Standard library headers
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

/// <summary>
/// Template for verifying that the provided value has an FString field called ParentFullName
/// </summary>
template <typename T>
concept HLARegistryTypeDeclaration = requires(const T & V)
{
	{ V.ParentFullName } -> std::convertible_to<FString>;
};

/// <summary>
/// Looks up a named member on a registry entry, walking up its parent chain until the member is found.
/// Used to resolve inherited object attributes and interaction parameters.
/// </summary>
/// <typeparam name="TEntry">The registry entry type (for example HLAObject). Must have a ParentFullName member.</typeparam>
/// <typeparam name="TMember">The member type stored in the entry's map (for example HLAObjectAttribute).</typeparam>
/// <param name="Entries">The registry map of entries, keyed by full name.</param>
/// <param name="MembersPtr">Pointer to the TEntry data member holding the entry's declared members, keyed by member name.</param>
/// <param name="EntryName">The full name of the entry to start the search from.</param>
/// <param name="MemberName">The name of the member to find.</param>
/// <returns>A pointer to the first matching member found. Returns nullptr if no entry was found or the depth limit is reached.</returns>
template <HLARegistryTypeDeclaration TEntry, typename TMember>
static const TMember* FindInheritedMember(const TMap<FString, TSharedPtr<TEntry>>& Entries, TMap<FString, TMember> TEntry::* MembersPtr, const FString& EntryName, const FString& MemberName)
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
