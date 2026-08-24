// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLA_BPFL.h"
#include "HLA/HLAValue.h"
#include "HLA/HLAStructFactory.h"

DEFINE_LOG_CATEGORY(LogHLA_BPFL);

FInstancedStruct UHLA_BPFL::ConvertHLAValueToStruct(const FString& FOMTypeName, UHLAValue* Value)
{
	const FHLAStructTypeInfo* TypeInfo = UHLAStructFactory::Get().GetStructNameRegistry().Find(FOMTypeName);
	if (!TypeInfo)
	{
		UE_LOG(LogHLA_BPFL, Error, TEXT("No registered struct for FOM type '%s'"), *FOMTypeName);
		return FInstancedStruct();
	}

	FInstancedStruct Result;
	Result.InitializeAs(TypeInfo->GetScriptStruct());
	TypeInfo->AssignFromValue(Result.GetMutableMemory(), Value);
	return Result;
}

UHLAValue* UHLA_BPFL::ConvertStructToHLAValue(const FInstancedStruct& Instance)
{
	if (!Instance.IsValid()) { return nullptr; }

	const FHLAStructTypeInfo* TypeInfo = UHLAStructFactory::Get().GetStructScriptRegistry().Find(Instance.GetScriptStruct());
	if (!TypeInfo)
	{
		UE_LOG(LogHLA_BPFL, Error, TEXT("No registered conversion for struct type '%s'"), *Instance.GetScriptStruct()->GetName());
		return nullptr;
	}

	return TypeInfo->ToHLAValue(Instance.GetMemory());
}

UHLAValue* UHLA_BPFL::ConvertDoubleToHLAValue(const double& DoubleVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromDouble(DoubleVal);
	return newObj;
}

UHLAValue* UHLA_BPFL::ConvertInt64ToHLAValue(const int64& IntVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromInt64(IntVal);
	return newObj;
}

UHLAValue* UHLA_BPFL::ConvertStringToHLAValue(const FString& StringVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromString(StringVal);
	return newObj;
}

UHLAValue* UHLA_BPFL::ConvertBoolToHLAValue(const bool& BoolVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromBool(BoolVal);
	return newObj;
}

UHLAValue* UHLA_BPFL::ConvertUInt64ToHLAValue(const uint64& UIntVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromUInt64(UIntVal);
	return newObj;
}
