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

/**
 * Template for verifying that the provided value has an FString field called ParentFullName
 */
template <typename T>
concept HLARegistryTypeDeclaration = requires(const T & V)
{
	{ V.ParentFullName } -> std::convertible_to<FString>;
};

/**
 * Looks up a named member on a registry entry, walking up its parent chain until the member is found.
 * Used to resolve inherited object attributes and interaction parameters.
 * @tparam TEntry The registry entry type (for example HLAObject). Must have a ParentFullName member.
 * @tparam TMember The member type stored in the entry's map (for example HLAObjectAttribute).
 * @param Entries The registry map of entries, keyed by full name.
 * @param MembersPtr Pointer to the TEntry data member holding the entry's declared members, keyed by member name.
 * @param EntryName The full name of the entry to start the search from.
 * @param MemberName The name of the member to find.
 * @return A pointer to the first matching member found. Returns nullptr if no entry was found or the depth limit is reached.
 */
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

/**
 * Collects every member on a registry entry, walking up its parent chain and gathering the declared members at each level.
 * Used to resolve all inherited object attributes and interaction parameters.
 * If a parent declares a member with the same name as one already collected from a more derived entry, the derived one wins.
 * @tparam TEntry The registry entry type (for example HLAObject). Must have a ParentFullName member.
 * @tparam TMember The member type stored in the entry's map (for example HLAObjectAttribute).
 * @param Entries The registry map of entries, keyed by full name.
 * @param MembersPtr Pointer to the TEntry data member holding the entry's declared members, keyed by member name.
 * @param EntryName The full name of the entry to start from.
 * @param OutMembers Filled with pointers to all members found. Ordered most-derived entry first. Cleared before use.
 * @return True if the starting entry was found. False if it was not found. A true return with an empty array means the chain has no members.
 */
template <HLARegistryTypeDeclaration TEntry, typename TMember>
static bool GetAllInheritedMembers(const TMap<FString, TSharedPtr<TEntry>>& Entries, TMap<FString, TMember> TEntry::* MembersPtr, const FString& EntryName, TArray<const TMember*>& OutMembers)
{
	OutMembers.Reset();

	if (!Entries.Contains(EntryName))
	{
		return false;
	}

	TSet<FString> SeenMemberNames;
	const FString* Current = &EntryName;
	//Cap at a depth of 64 in case of cyclic registry lookups
	for (int32 Depth = 0; Depth < 64; ++Depth)
	{
		const TSharedPtr<TEntry>* Entry = Entries.Find(*Current);
		if (!Entry || !Entry->IsValid())
		{
			break; //Reached the root (parent not in registry)
		}

		for (const TPair<FString, TMember>& Pair : ((*Entry).Get()->*MembersPtr))
		{
			bool bAlreadyInSet = false;
			SeenMemberNames.Add(Pair.Key, &bAlreadyInSet);
			if (!bAlreadyInSet)
			{
				OutMembers.Add(&Pair.Value);
			}
		}

		Current = &(*Entry)->ParentFullName;
	}
	return true;
}

bool HLATypeRegistry::GetAllObjectAttributes(const FString& ObjectName, TArray<const HLAObjectAttribute*>& OutAttributes) const
{
	return GetAllInheritedMembers(Objects, &HLAObject::DeclaredAttributes, ObjectName, OutAttributes);
}

bool HLATypeRegistry::GetAllInteractionParameters(const FString& InteractionName, TArray<const HLAInteractionParameter*>& OutParameters) const
{
	return GetAllInheritedMembers(Interactions, &HLAInteraction::DeclaredParameters, InteractionName, OutParameters);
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
