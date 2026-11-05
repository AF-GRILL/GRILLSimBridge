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

DECLARE_LOG_CATEGORY_EXTERN(LogHLATypeEncoder, Log, All);

/// <summary>
/// Encoder class for HLA data to be sent by this HLA Federate.
/// Takes in the name of the data type that is to be sent along with a UHLAValue that contains the data to be sent.
/// Returns the rti1516_2025::VariableLengthData to be sent out to the RTI Ambassador. The value is empty on encoding failure.
/// </summary>
class DISRUNTIME_API HLATypeEncoder
{
public:
	/// <summary>
	/// Locates the given data type name in the HLA Registry and encodes the provided UHLAValue using it.
	/// </summary>
	/// <param name="Registry">A reference to the registry that stores all of the FOM types.</param>
	/// <param name="DataTypeToFind">The name of the data type as it appears in the FOM (Ex: "RecordSetStruct").</param>
	/// <param name="Data">The data that needs to be encoded.</param>
	/// <returns>The encoded data. Returns an empty rti1516_2025::VariableLengthData if encode failed.</returns>
	static rti1516_2025::VariableLengthData FindAndEncodeDataType(const HLATypeRegistry& Registry, const FString& DataTypeToFind, const UHLAValue& Data);

private:
	/// <summary>
	/// Builds the RTI encoder element tree for the provided HLABaseType.
	/// </summary>
	/// <param name="Registry">A reference to the registry that stores all of the FOM types.</param>
	/// <param name="Type">The HLABaseType to build the encoder element tree for.</param>
	/// <param name="Data">The data that needs to be encoded.</param>
	/// <param name="Out">The resulting encoder element tree.</param>
	/// <returns>The root data element of the encoder element tree. Returns nullptr if building of the encode tree failed.</returns>
	static rti1516_2025::DataElement* BuildEncodeElement(const HLATypeRegistry& Registry, const HLABaseType& Type, const UHLAValue& Data, FHLAEncodedElement& Out);
};
