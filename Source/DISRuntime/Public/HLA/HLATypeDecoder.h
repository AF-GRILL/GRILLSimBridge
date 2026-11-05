// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLATypeRegistryDefs.h"
#include "HLAValue.h"

//Unreal Engine headers
#include "CoreMinimal.h"

//Third party headers
#include <RTI/encoding/DataElement.h>

//Forward declarations
class FHLAEncodedElement;
class HLATypeRegistry;

DECLARE_LOG_CATEGORY_EXTERN(LogHLATypeDecoder, Log, All);

/// <summary>
/// Decoder class for HLA data received by this HLA Federate.
/// Takes in the name of the data type that was received along with its associated data that needs decoded.
/// Returns a generic UHLAValue that contains the decoded data in an Unreal Engine friendly format. The value is a nullptr on decoding failure.
/// </summary>
class DISRUNTIME_API HLATypeDecoder
{
public:
	/// <summary>
	/// Locates the given data type name in the HLA Registry and decodes the provided rti1516_2025::VariableLengthData using it.
	/// </summary>
	/// <param name="Registry">A reference to the registry that stores all of the FOM types.</param>
	/// <param name="DataTypeToFind">The name of the data type as it appears in the FOM (Ex: "RecordSetStruct").</param>
	/// <param name="Data">The data that needs to be decoded.</param>
	/// <returns>The UHLAValue representation of the HLABaseType that contains the decoded data. Returns nullptr if decode failed.</returns>
	static UHLAValue* FindAndDecodeDataType(const HLATypeRegistry& Registry, const FString& DataTypeToFind, const rti1516_2025::VariableLengthData& Data);

private:
	friend class HLATypeEncoder;

	/// <summary>
	/// Builds the RTI decoder element tree for the provided HLABaseType.
	/// </summary>
	/// <param name="Registry">A reference to the registry that stores all of the FOM types.</param>
	/// <param name="Type">The HLABaseType to build the decoder element tree for.</param>
	/// <param name="Out">The resulting decoder element tree.</param>
	/// <returns>The root data element of the decoder element tree. Returns nullptr if building of the decode tree failed.</returns>
	static rti1516_2025::DataElement* BuildDecodeElement(const HLATypeRegistry& Registry, const HLABaseType& Type, FHLAEncodedElement& Out);
	/// <summary>
	/// Builds a UHLAValue representation of the given HLABaseType that contains the data held in the given rti1516_2025::DataElement.
	/// </summary>
	/// <param name="Registry">A reference to the registry that stores all of the FOM types.</param>
	/// <param name="Type">The HLABaseType to convert into a UHLAValue.</param>
	/// <param name="Element">The RTI decoder element tree for the provided HLABaseType.</param>
	/// <returns>The UHLAValue representation of the HLABaseType that contains the extracted data. Returns nullptr if extract failed.</returns>
	static UHLAValue* ExtractUHLAValue(const HLATypeRegistry& Registry, const HLABaseType& Type, const rti1516_2025::DataElement& Element);
};
