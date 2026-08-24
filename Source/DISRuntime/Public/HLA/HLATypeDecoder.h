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

/**
 *
 */
class DISRUNTIME_API HLATypeDecoder
{
public:
	HLATypeDecoder();
	~HLATypeDecoder();

	UHLAValue* FindAndDecodeDataType(const HLATypeRegistry& Registry, const FString& DataTypeToFind, const rti1516_2025::VariableLengthData& Data);

private:

	rti1516_2025::DataElement* BuildDecodeElement(const HLATypeRegistry& Registry, const HLABaseType& Type, FHLAEncodedElement& Out);
	double ExtractNumericValue(const HLABasicType& Type, const rti1516_2025::DataElement& Element);
	UHLAValue* ExtractUHLAValue(const HLATypeRegistry& Registry, const HLABaseType& Type, const rti1516_2025::DataElement& Element);
};
