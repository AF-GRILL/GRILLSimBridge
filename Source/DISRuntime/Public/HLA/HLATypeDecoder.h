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

DECLARE_LOG_CATEGORY_EXTERN(LogHLATypeDecoder, Log, All);

/**
 *
 */
class DISRUNTIME_API HLATypeDecoder
{
public:
	static UHLAValue* FindAndDecodeDataType(const HLATypeRegistry& Registry, const FString& DataTypeToFind, const rti1516_2025::VariableLengthData& Data);

private:
	friend class HLATypeEncoder;

	static rti1516_2025::DataElement* BuildDecodeElement(const HLATypeRegistry& Registry, const HLABaseType& Type, FHLAEncodedElement& Out);
	static UHLAValue* ExtractUHLAValue(const HLATypeRegistry& Registry, const HLABaseType& Type, const rti1516_2025::DataElement& Element);
};
