// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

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

	uint32 GetTypeHash(const ObjectClassHandle& h);
	uint32 GetTypeHash(const ObjectInstanceHandle& h);
	uint32 GetTypeHash(const InteractionClassHandle& h);
	uint32 GetTypeHash(const AttributeHandle& h);
	uint32 GetTypeHash(const ParameterHandle& h);
	uint32 GetTypeHash(const TransportationTypeHandle& h);
	uint32 GetTypeHash(const DimensionHandle& h);
}
