// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Third party headers
#include <RTI/encoding/DataElement.h>
#include <RTI/VariableLengthData.h>

/// <summary>
/// Owns a tree of rti1516_2025::DataElements and exposes its root for encoding or decoding.
/// The RTI container elements (HLAfixedRecord, HLAfixedArray, etc.) only hold non-owning pointers to their children,
/// so this class keeps every element alive until the tree has been encoded or decoded.
/// The same type is used in both directions: encode trees are built with values, decode trees are built as
/// empty prototypes that Decode() fills in.
/// </summary>
class FHLAEncodedElement
{
public:
	FHLAEncodedElement() = default;

	// Copying is disabled: a copy would have to clone the whole tree and rewire every internal pointer.
	FHLAEncodedElement(const FHLAEncodedElement&) = delete;
	FHLAEncodedElement& operator=(const FHLAEncodedElement&) = delete;

	// Moving is safe because only the unique_ptrs change hands. The elements never move in memory, so every pointer
	// into the tree stays valid. The moved-from object shouldn't be used afterward.
	FHLAEncodedElement(FHLAEncodedElement&&) = default;
	FHLAEncodedElement& operator=(FHLAEncodedElement&&) = default;

	/// <summary>
	/// Non-owning pointer to the top element of the tree. The element itself is stored in Owned.
	/// Null until the tree has been built. Required by Encode() and Decode().
	/// </summary>
	rti1516_2025::DataElement* Root = nullptr;

	/// <summary>
	/// Owns every DataElement in the tree: Root, all nested elements, and the prototype elements passed to
	/// arrays and variant records (kept alive in case those containers reference rather than copy them).
	/// </summary>
	std::vector<std::unique_ptr<rti1516_2025::DataElement>> Owned;

	/// <summary>
	/// Constructs a DataElement-derived object, takes ownership of it, and returns a pointer for immediate use.
	/// </summary>
	/// <typeparam name="T">The DataElement-derived type to construct. Enforced at compile time.</typeparam>
	/// <typeparam name="TArgs">The constructor argument types, deduced from Args.</typeparam>
	/// <param name="Args">Arguments forwarded to T's constructor.</param>
	/// <returns>A non-owning pointer to the new element, valid for as long as this instance owns it.</returns>
	template<typename T, typename... TArgs>	
		requires std::derived_from<T, rti1516_2025::DataElement> &&	std::constructible_from<T, TArgs...>
	T* Make(TArgs&&... Args)
	{
		static_assert(std::is_base_of_v<rti1516_2025::DataElement, T>, "Make<T>() is for DataElement-derived type");
		auto Ptr = std::make_unique<T>(std::forward<TArgs>(Args)...);
		T* Raw = Ptr.get();
		Owned.push_back(std::move(Ptr));
		return Raw;
	}

	/// <summary>
	/// Takes ownership of the given child element.
	/// </summary>
	/// <param name="Child">The element to take ownership of. Pass with std::move.</param>
	/// <returns>A non-owning pointer to the adopted element (nullptr if Child was null).</returns>
	rti1516_2025::DataElement* Adopt(std::unique_ptr<rti1516_2025::DataElement> Child)
	{
		rti1516_2025::DataElement* Raw = Child.get();
		Owned.push_back(std::move(Child));
		return Raw;
	}

	/// <summary>
	/// Takes ownership of every element owned by Child, including Child's root.
	/// Child.Root still points to the same element afterward, but that element is now owned by this instance.
	/// Child no longer owns any elements and shouldn't be used afterward.
	/// </summary>
	/// <param name="Child">The tree whose elements this FHLAEncodedElement should now own. Pass with std::move.</param>
	void Adopt(FHLAEncodedElement&& Child)
	{
		for (auto& Piece : Child.Owned)
		{
			Owned.push_back(std::move(Piece));
		}
	}

	/// <summary>
	/// Serializes the tree into an rti1516_2025::VariableLengthData. The tree must have been built with values
	/// and Root must be set. May throw an RTI exception, so call it through HLASafeCall.
	/// </summary>
	/// <returns>The encoded data.</returns>
	rti1516_2025::VariableLengthData Encode() const
	{
		check(Root);
		return Root->encode();
	}

	/// <summary>
	/// Decodes the given bytes into this tree, which must have been built as empty prototypes matching the data's schema.
	/// Afterward the tree's elements hold the decoded values. May throw an RTI exception, so call it through HLASafeCall.
	/// </summary>
	/// <param name="Data">The data to decode.</param>
	void Decode(const rti1516_2025::VariableLengthData& Data)
	{
		check(Root);
		Root->decode(Data);
	}
};