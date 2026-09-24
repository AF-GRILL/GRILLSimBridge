// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HLAValue.h"
#include "HLATypeRegistryDefs.h"

#include <RTI/encoding/DataElement.h>

#include <stdexcept>
#include <string>

//Forward declarations
class FHLAEncodedElement;
class HLATypeRegistry;

DECLARE_LOG_CATEGORY_EXTERN(LogHLATypeEncoder, Log, All);

/**
 *
 */
class DISRUNTIME_API HLATypeEncoder
{
public:
	static rti1516_2025::VariableLengthData FindAndEncodeDataType(const HLATypeRegistry& Registry, const FString& DataTypeToFind, const UHLAValue& Data);

private:
	static rti1516_2025::DataElement* BuildEncodeElement(const HLATypeRegistry& Registry, const HLABaseType& Type, const UHLAValue& Data, FHLAEncodedElement& Out);
};
