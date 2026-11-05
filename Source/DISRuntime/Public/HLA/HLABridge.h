// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Unreal Engine headers
#include "CoreMinimal.h"

//Third party headers
#include <HLAShim/HLAResult.h>
#include <RTI/TypeDefs.h>

extern "C"
{
	/// <summary>
	/// Invokes a callback inside the shim and catches any exception it throws, so no exception escapes the shim into the calling module.
	/// Recognized RTI exception types are caught individually and recorded in the result; anything else is reported as HLAExceptionType::Unknown.
	/// </summary>
	/// <param name="callback">C-compatible function pointer to invoke. Receives userData as its only argument.</param>
	/// <param name="userData">Opaque pointer passed through to callback, typically a pointer to a capturing lambda.</param>
	/// <returns>
	/// An HLAResult. On success, success is true and exceptionType is None. If the callback throws, success is false,
	/// exceptionType identifies the exception, and errorMessage holds its message (fixed-size buffer, truncated if longer).
	/// </returns>
	HLAResult HLA_SafeInvoke(void(*callback)(void*), void* userData);
	/// <summary>
	/// Runs the destructor of a std::wstring inside the shim, so the string's memory is released by the same module (and CRT/allocator) that allocated it. Does not free the object's own storage.
	/// </summary>
	/// <param name="P">Pointer to a live, in-place constructed std::wstring. Must not be used afterwards.</param>
	void HLA_DestroyWString(std::wstring* P);
	/// <summary>
	/// Runs the destructor of an rti1516_2025::DimensionHandleSet inside the shim. Does not free the object's own storage.
	/// </summary>
	/// <param name="P">Pointer to a live, in-place constructed DimensionHandleSet. Must not be used afterwards.</param>
	void HLA_DestroyDimensionHandleSet(rti1516_2025::DimensionHandleSet* P);
	/// <summary>
	/// Runs the destructor of an rti1516_2025::ConfigurationResult inside the shim. Does not free the object's own storage.
	/// </summary>
	/// <param name="P">Pointer to a live, in-place constructed ConfigurationResult. Must not be used afterwards.</param>
	void HLA_DestroyConfigurationResult(rti1516_2025::ConfigurationResult* P);
	/// <summary>
	/// Allocates an empty rti1516_2025::AttributeHandleSet inside the shim, for use as an out-parameter.
	/// </summary>
	/// <returns>A heap-allocated AttributeHandleSet. Must be released with HLA_DeleteAttributeHandleSet, never with delete.</returns>
	rti1516_2025::AttributeHandleSet* HLA_NewAttributeHandleSet();
	/// <summary>
	/// Destroys and frees an AttributeHandleSet previously created by HLA_NewAttributeHandleSet.
	/// </summary>
	/// <param name="P">Pointer returned by HLA_NewAttributeHandleSet. Must not be used afterwards.</param>
	void HLA_DeleteAttributeHandleSet(rti1516_2025::AttributeHandleSet* P);
}

/// <summary>Destroys a std::wstring via the shim.</summary>
inline void HLA_DestroyShim(std::wstring* P) { HLA_DestroyWString(P); }
/// <summary>Destroys a DimensionHandleSet via the shim.</summary>
inline void HLA_DestroyShim(rti1516_2025::DimensionHandleSet* P) { HLA_DestroyDimensionHandleSet(P); }
/// <summary>Destroys a ConfigurationResult via the shim.</summary>
inline void HLA_DestroyShim(rti1516_2025::ConfigurationResult* P) { HLA_DestroyConfigurationResult(P); }

/// <summary>
/// Owns an instance of T and allows the object's destruction to be handled by the shim. Avoids STL cross boundary issues.
/// </summary>
/// <typeparam name="T">The type of object to construct and manage.</typeparam>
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

/// <summary>
/// Safely invokes an RTI ambassador function. Avoids STL cross boundary issues.
/// </summary>
/// <typeparam name="TCallable">The type of the callable used to invoke the RTI ambassador function.</typeparam>
/// <param name="fn">The callable that invokes the RTI ambassador function.</param>
/// <returns>An HLAResult containing whether or not the function call was successful and any error messages.</returns>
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

/// <summary>
/// Safely invokes an RTI ambassador function that has a return value. Only safe for trivially copyable or non-STL return types.
/// </summary>
/// <typeparam name="TReturn">The type that will be returned by the RTI ambassador function.</typeparam>
/// <typeparam name="TCallable">The type of the callable used to invoke the RTI ambassador function.</typeparam>
/// <param name="fn">The callable that invokes the RTI ambassador function.</param>
/// <returns>An HLAValueResult containing whether or not the function call was successful, any error messages, and the result value.</returns>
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

/// <summary>
/// Safely invokes an RTI ambassador function that has a return value. Avoids STL cross boundary issues.
/// </summary>
/// <typeparam name="TRti">The RTI result type produced by the callable.</typeparam>
/// <typeparam name="TReturn">The plain, shim-independent type produced by convert and stored in the result.</typeparam>
/// <typeparam name="TCallable">The type of the callable used to invoke the RTI ambassador function.</typeparam>
/// <typeparam name="TConvert">The type of callable that converts the RTI result into TReturn.</typeparam>
/// <param name="fn">The callable that invokes the RTI ambassador function.</param>
/// <param name="convert">A callable that converts the RTI result into a value of type TReturn.</param>
/// <returns>An HLAValueResult containing whether or not the function call was successful, any error messages, and the result value.</returns>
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

/// <summary>
/// Safely invokes an RTI ambassador function that returns a string and converts it into an HLAValueResult. Avoids STL cross boundary issues.
/// </summary>
/// <typeparam name="TCallable">The type of the callable used to invoke the RTI ambassador function.</typeparam>
/// <param name="fn">The callable that invokes the RTI ambassador function.</param>
/// <returns>HLAValueResult<FString> representation of the returned string.</returns>
template<typename TCallable>
HLAValueResult<FString> HLASafeCallString(TCallable&& fn)
{
	return HLASafeCall<std::wstring, FString>(fn, [](const std::wstring& S)
		{
			return FString(S.c_str());
		});
}

/// <summary>
/// Safely invokes an RTI ambassador function that returns an rti1516_2025::DimensionHandleSet and copies the result into an HLAValueResult. Avoids STL cross boundary issues.
/// </summary>
/// <typeparam name="TCallable">The type of the callable used to invoke the RTI ambassador function.</typeparam>
/// <param name="fn">The callable that invokes the RTI ambassador function.</param>
/// <returns>An HLAValueResult<rti1516_2025::DimensionHandleSet> containing the dimension handle set info.</returns>
template<typename TCallable>
HLAValueResult<rti1516_2025::DimensionHandleSet> HLASafeCallDimensionSet(TCallable&& fn)
{
	using TSet = rti1516_2025::DimensionHandleSet;
	return HLASafeCall<TSet, TSet>(fn, [](const TSet& S) { return TSet(S); });
}

//STL-free copy of ConfigurationResult
struct FHLAConnectInfo
{
	bool bConfigurationUsed = false;
	bool bAddressUsed = false;
	FString Message;
	rti1516_2025::AdditionalSettingsResultCode SettingsResult{};
};

/// <summary>
/// Safely invokes an RTI ambassador function that returns an rti1516_2025::ConfigurationResult and converts the result into an HLAValueResult. Avoids STL cross boundary issues.
/// </summary>
/// <typeparam name="TCallable">The type of the callable used to invoke the RTI ambassador function.</typeparam>
/// <param name="fn">The callable that invokes the RTI ambassador function.</param>
/// <returns>An HLAValueResult<FHLAConnectInfo> containing the connection information.</returns>
template<typename TCallable>
HLAValueResult<FHLAConnectInfo> HLASafeCallConnect(TCallable&& fn)
{
	using TCfg = rti1516_2025::ConfigurationResult;
	return HLASafeCall<TCfg, FHLAConnectInfo>(fn, [](const TCfg& R)
		{
			return FHLAConnectInfo{ R.configurationUsed, R.addressUsed, FString(R.message.c_str()), R.additionalSettingsResult };
		});
}

//RAII wrapper around a shim-allocated AttributeHandleSet*, for use as an out-parameter
struct FShimAttributeHandleSet
{
	rti1516_2025::AttributeHandleSet* Ptr = HLA_NewAttributeHandleSet();

	~FShimAttributeHandleSet() { HLA_DeleteAttributeHandleSet(Ptr); }
	FShimAttributeHandleSet() = default;
	FShimAttributeHandleSet(const FShimAttributeHandleSet&) = delete;
	FShimAttributeHandleSet& operator=(const FShimAttributeHandleSet&) = delete;
};