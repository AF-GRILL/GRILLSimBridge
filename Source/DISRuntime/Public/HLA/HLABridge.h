// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "HLAShim/HLAResult.h"

#include <RTI/TypeDefs.h>

extern "C"
{
	HLAResult HLA_SafeInvoke(void(*callback)(void*), void* userData);
	void HLA_DestroyWString(std::wstring* P);
	void HLA_DestroyDimensionHandleSet(rti1516_2025::DimensionHandleSet* P);
	void HLA_DestroyConfigurationResult(rti1516_2025::ConfigurationResult* P);
	rti1516_2025::AttributeHandleSet* HLA_NewAttributeHandleSet();
	void HLA_DeleteAttributeHandleSet(rti1516_2025::AttributeHandleSet* P);
}

inline void HLA_DestroyShim(std::wstring* P) { HLA_DestroyWString(P); }
inline void HLA_DestroyShim(rti1516_2025::DimensionHandleSet* P) { HLA_DestroyDimensionHandleSet(P); }
inline void HLA_DestroyShim(rti1516_2025::ConfigurationResult* P) { HLA_DestroyConfigurationResult(P); }

//Holds an RTI-returned object in raw storage.
template<typename T>
class THLAShimOwned
{
public:
	THLAShimOwned() = default;
	THLAShimOwned(const THLAShimOwned&) = delete;
	THLAShimOwned& operator=(const THLAShimOwned&) = delete;

	template<typename TFn>
	void Construct(TFn&& Fn)
	{
		::new (static_cast<void*>(Storage)) T(Fn());
		bConstructed = true;
	}

	~THLAShimOwned()
	{
		if (bConstructed) { HLA_DestroyShim(&Get()); }
	}

	T& Get() { return *reinterpret_cast<T*>(Storage); }

private:
	alignas(T) unsigned char Storage[sizeof(T)];
	bool bConstructed = false;
};

//Convenience wrappers
template<typename TCallable>
HLAValueResult<FString> HLASafeCallString(TCallable&& fn)
{
	return HLASafeCall<std::wstring, FString>(fn, [](const std::wstring& S)
		{
			return FString(S.c_str());
		});
}

template<typename TCallable>
HLAValueResult<rti1516_2025::DimensionHandleSet> HLASafeCallDimensionSet(TCallable&& fn)
{
	using TSet = rti1516_2025::DimensionHandleSet;
	return HLASafeCall<TSet, TSet>(fn, [](const TSet& S) { return TSet(S); });
}

//Plain-data copy of ConfigurationResult
struct FHLAConnectInfo
{
	bool bConfigurationUsed = false;
	bool bAddressUsed = false;
	FString Message;
	rti1516_2025::AdditionalSettingsResultCode SettingsResult{};
};

template<typename TCallable>
HLAValueResult<FHLAConnectInfo> HLASafeCallConnect(TCallable&& fn)
{
	using TCfg = rti1516_2025::ConfigurationResult;
	return HLASafeCall<TCfg, FHLAConnectInfo>(fn, [](const TCfg& R)
		{
			return FHLAConnectInfo{ R.configurationUsed, R.addressUsed, FString(R.message.c_str()), R.additionalSettingsResult };
		});
}

//Out-param container owned by the shim
struct FShimAttributeHandleSet
{
	rti1516_2025::AttributeHandleSet* Ptr = HLA_NewAttributeHandleSet();

	~FShimAttributeHandleSet() { HLA_DeleteAttributeHandleSet(Ptr); }
	FShimAttributeHandleSet() = default;
	FShimAttributeHandleSet(const FShimAttributeHandleSet&) = delete;
	FShimAttributeHandleSet& operator=(const FShimAttributeHandleSet&) = delete;
};

template<typename TCallable>
HLAResult HLASafeCall(TCallable&& fn)
{
	auto adapted = [&]() { fn(); };

	//A capture-less lambda naturally decays to a C function pointer (void(*)(void*))
	return HLA_SafeInvoke([](void* userData)
		{
			(*static_cast<decltype(adapted)*>(userData))();
		}, &adapted);
}

template<typename TReturn, typename TCallable>
HLAValueResult<TReturn> HLASafeCall(TCallable&& fn)
{
	HLAValueResult<TReturn> valueResult{};
	TOptional<TReturn> outValue;

	auto adapted = [&]() { outValue.Emplace(fn()); };

	valueResult.result = HLA_SafeInvoke([](void* userData)
		{
			(*static_cast<decltype(adapted)*>(userData))();
		}, &adapted);

	if (valueResult.result.success && outValue.IsSet())
		valueResult.value = MoveTemp(outValue.GetValue());

	return valueResult;
}

template<typename TRti, typename TReturn, typename TCallable, typename TConvert>
HLAValueResult<TReturn> HLASafeCall(TCallable&& fn, TConvert&& convert)
{
	HLAValueResult<TReturn> valueResult{};
	TOptional<TReturn> outValue;

	auto adapted = [&]()
		{
			THLAShimOwned<TRti> owned;
			owned.Construct(fn);
			outValue.Emplace(convert(owned.Get()));
		};

	valueResult.result = HLA_SafeInvoke([](void* userData)
		{
			(*static_cast<decltype(adapted)*>(userData))();
		}, &adapted);

	if (valueResult.result.success && outValue.IsSet())
		valueResult.value = MoveTemp(outValue.GetValue());

	return valueResult;
}