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

/**
 * Encoder class for HLA data to be sent by this HLA Federate.
 * Takes in the name of the data type that is to be sent along with a UHLAValue that contains the data to be sent.
 * Returns the rti1516_2025::VariableLengthData to be sent out to the RTI Ambassador. The value is empty on encoding failure.
 */
class SIMBRIDGERUNTIME_API HLATypeEncoder
{
public:
	/**
	 * Locates the given data type name in the HLA Registry and encodes the provided UHLAValue using it.
	 * @param Registry A reference to the registry that stores all of the FOM types.
	 * @param DataTypeToFind The name of the data type as it appears in the FOM (Ex: "RecordSetStruct").
	 * @param Data The data that needs to be encoded.
	 * @return The encoded data. Returns an empty rti1516_2025::VariableLengthData if encode failed.
	 */
	static rti1516_2025::VariableLengthData FindAndEncodeDataType(const HLATypeRegistry& Registry, const FString& DataTypeToFind, const UHLAValue& Data);

private:
	/**
	 * Builds the RTI encoder element tree for the provided HLABaseType.
	 * @param Registry A reference to the registry that stores all of the FOM types.
	 * @param Type The HLABaseType to build the encoder element tree for.
	 * @param Data The data that needs to be encoded.
	 * @param Out The resulting encoder element tree.
	 * @return The root data element of the encoder element tree. Returns nullptr if building of the encode tree failed.
	 */
	static rti1516_2025::DataElement* BuildEncodeElement(const HLATypeRegistry& Registry, const HLABaseType& Type, const UHLAValue& Data, FHLAEncodedElement& Out);
};
