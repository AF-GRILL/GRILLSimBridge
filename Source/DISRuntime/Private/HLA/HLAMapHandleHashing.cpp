// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLAMapHandleHashing.h"

//Third party headers
#include <RTI/TypeDefs.h>

namespace rti1516_2025
{
	uint32 GetTypeHash(const ObjectClassHandle& h)
	{
		return static_cast<uint32>(h.hash());
	}

	uint32 GetTypeHash(const ObjectInstanceHandle& h)
	{
		return static_cast<uint32>(h.hash());
	}

	uint32 GetTypeHash(const InteractionClassHandle& h)
	{
		return static_cast<uint32>(h.hash());
	}

	uint32 GetTypeHash(const AttributeHandle& h)
	{
		return static_cast<uint32>(h.hash());
	}

	uint32 GetTypeHash(const ParameterHandle& h)
	{
		return static_cast<uint32>(h.hash());
	}

	uint32 GetTypeHash(const TransportationTypeHandle& h)
	{
		return static_cast<uint32>(h.hash());
	}

	uint32 GetTypeHash(const DimensionHandle& h)
	{
		return static_cast<uint32>(h.hash());
	}
}
