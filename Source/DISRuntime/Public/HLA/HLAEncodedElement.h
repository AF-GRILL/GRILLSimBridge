// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "RTI/encoding/DataElement.h"
#include "RTI/VariableLengthData.h"

class FHLAEncodedElement
{
public:
	FHLAEncodedElement() = default;

	FHLAEncodedElement(const FHLAEncodedElement&) = delete;
	FHLAEncodedElement& operator=(const FHLAEncodedElement&) = delete;

	FHLAEncodedElement(FHLAEncodedElement&&) = default;
	FHLAEncodedElement& operator=(FHLAEncodedElement&&) = default;

	rti1516_2025::DataElement* Root = nullptr;

	std::vector<std::unique_ptr<rti1516_2025::DataElement>> Owned;

	//Construct a DataElement-derived object, take ownership, return a raw pointer for immediate use.
	template<typename T, typename... TArgs>
	T* Make(TArgs&&... Args)
	{
		static_assert(std::is_base_of_v<rti1516_2025::DataElement, T>, "Make<T>() is for DataElement-derived type");
		auto Ptr = std::make_unique<T>(std::forward<TArgs>(Args)...);
		T* Raw = Ptr.get();
		Owned.push_back(std::move(Ptr));
		return Raw;
	}

	rti1516_2025::DataElement* Adopt(std::unique_ptr<rti1516_2025::DataElement> Child)
	{
		rti1516_2025::DataElement* Raw = Child.get();
		Owned.push_back(std::move(Child));
		return Raw;
	}

	//Fold a child element's ownership into this one, e.g. when composing a nested record/array field into a parent. 
	//Caller is responsible for wiring Child.Root into the parent container *before* calling Adopt — Adopt only moves ownership, it doesn't touch Root or do any wiring itself.
	void Adopt(FHLAEncodedElement&& Child)
	{
		for (auto& Piece : Child.Owned)
		{
			Owned.push_back(std::move(Piece));
		}
	}

	rti1516_2025::VariableLengthData Encode() const
	{
		check(Root != nullptr);
		return Root->encode();
	}

	void Decode(rti1516_2025::VariableLengthData Data) const
	{
		check(Root != nullptr);
		Root->decode(Data);
	}
};