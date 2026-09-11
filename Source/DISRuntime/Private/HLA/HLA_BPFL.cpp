// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLA_BPFL.h"
#include "HLA/HLAValue.h"
#include "HLA/HLAStructFactory.h"

DEFINE_LOG_CATEGORY(LogHLA_BPFL);

FInstancedStruct UHLA_BPFL::MakeStructFromHLAValue(const FString& FOMTypeName, const UHLAValue* Value)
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

UHLAValue* UHLA_BPFL::MakeHLAValueFromStruct(const FInstancedStruct& InstanceStruct)
{
	if (!InstanceStruct.IsValid()) { return nullptr; }

	const FHLAStructTypeInfo* TypeInfo = UHLAStructFactory::Get().GetStructScriptRegistry().Find(InstanceStruct.GetScriptStruct());
	if (!TypeInfo)
	{
		UE_LOG(LogHLA_BPFL, Error, TEXT("No registered conversion for struct type '%s'"), *InstanceStruct.GetScriptStruct()->GetName());
		return nullptr;
	}

	return TypeInfo->ToHLAValue(InstanceStruct.GetMemory());
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromStructArray(const TArray<FInstancedStruct>& InstanceStructArray)
{
	UHLAValue* newObj = NewObject<UHLAValue>();

	for (auto& entry : InstanceStructArray)
	{
		if (!entry.IsValid()) { continue; }

		const FHLAStructTypeInfo* TypeInfo = UHLAStructFactory::Get().GetStructScriptRegistry().Find(entry.GetScriptStruct());
		if (!TypeInfo)
		{
			UE_LOG(LogHLA_BPFL, Error, TEXT("No registered conversion for struct type '%s'"), *entry.GetScriptStruct()->GetName());
			return nullptr;
		}

		newObj->ArrayElements.Add(TypeInfo->ToHLAValue(entry.GetMemory()));
	}

	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromDouble(const double& DoubleVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromDouble(DoubleVal);
	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromDoubleArray(const TArray<double>& DoubleArray)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromDoubleArray(DoubleArray);
	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromInt64(const int64& IntVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromInt64(IntVal);
	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromIntArray(const TArray<int64>& IntArray)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromInt64Array(IntArray);
	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromString(const FString& StringVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromString(StringVal);
	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromStringArray(const TArray<FString>& StringArray)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromStringArray(StringArray);
	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromBool(const bool& BoolVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromBool(BoolVal);
	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromBoolArray(const TArray<bool>& BoolArray)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromBoolArray(BoolArray);
	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromUInt64(const uint64& UIntVal)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromUInt64(UIntVal);
	return newObj;
}

UHLAValue* UHLA_BPFL::MakeHLAValueFromUInt64Array(const TArray<uint64>& UIntArray)
{
	UHLAValue* newObj = NewObject<UHLAValue>();
	newObj->SetFromUInt64Array(UIntArray);
	return newObj;
}
