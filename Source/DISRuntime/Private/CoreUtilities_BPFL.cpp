// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "CoreUtilities_BPFL.h"

DEFINE_LOG_CATEGORY(LogCoreUtilities_BPFL);

TArray<uint8> UCoreUtilities_BPFL::MakeByteArrayFromString(const FString StringToConvert)
{
	TArray<uint8> ByteArray;

	FTCHARToUTF8 Converter(*StringToConvert);
	ByteArray.Append(reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length());

	return ByteArray;
}

FString UCoreUtilities_BPFL::MakeStringFromByteArray(const TArray<uint8> ByteArray)
{ 
	FUTF8ToTCHAR converter(reinterpret_cast<const ANSICHAR*>(ByteArray.GetData()), ByteArray.Num());
	return FString(converter.Length(), converter.Get());
}
