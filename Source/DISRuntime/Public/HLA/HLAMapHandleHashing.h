// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine includes
#include "CoreMinimal.h"

namespace rti1516_2025
{
	//Forward declarations
	class ObjectClassHandle;
	class ObjectInstanceHandle;
	class InteractionClassHandle;
	class AttributeHandle;
	class ParameterHandle;
	class TransportationTypeHandle;
	class DimensionHandle;

	//Type hashes for all rti1516_2025 class handles that are to be used as TMap keys.
	uint32 GetTypeHash(const ObjectClassHandle& h);
	uint32 GetTypeHash(const ObjectInstanceHandle& h);
	uint32 GetTypeHash(const InteractionClassHandle& h);
	uint32 GetTypeHash(const AttributeHandle& h);
	uint32 GetTypeHash(const ParameterHandle& h);
	uint32 GetTypeHash(const TransportationTypeHandle& h);
	uint32 GetTypeHash(const DimensionHandle& h);
}
