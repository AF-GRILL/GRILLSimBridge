// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include <memory>

//Forward declarations
class UHLATypeRegistry;

/**
 * 
 */
class DISRUNTIME_API UHLATypeDecoder
{
public:
	UHLATypeDecoder(UHLATypeRegistry& TypeRegistry) : Registry(TypeRegistry) {};
	~UHLATypeDecoder();

private:
	UHLATypeRegistry& Registry;
};
