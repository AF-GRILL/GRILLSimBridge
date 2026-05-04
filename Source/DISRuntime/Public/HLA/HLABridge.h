// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "HLAShim/HLAResult.h"

extern "C" HLAResult HLA_SafeInvoke(void(*callback)(void*), void* userData);

//Use HLASafeCall to avoid STL return-by-value across module boundary when accessing the error message from RTI Exceptions
template<typename TCallable>
HLAResult HLASafeCall(TCallable&& fn)
{
    auto adapted = [&]() { fn(); };

    struct Thunk
    {
        decltype(adapted)* fn;
        static void call(void* userData)
        {
            (*static_cast<decltype(adapted)*>(userData))();
        }
    };

    return HLA_SafeInvoke(&Thunk::call, &adapted);
}

//Use HLASafeCall to avoid STL return-by-value across module boundary when accessing the error message from RTI Exceptions
template<typename TReturn, typename TCallable>
HLAValueResult<TReturn> HLASafeCall(TCallable&& fn)
{
    HLAValueResult<TReturn> valueResult{};
    TReturn outValue{};

    auto adapted = [&]() { outValue = fn(); };

    struct Thunk
    {
        decltype(adapted)* fn;
        static void call(void* userData)
        {
            (*static_cast<decltype(adapted)*>(userData))();
        }
    };

    valueResult.result = HLA_SafeInvoke(&Thunk::call, &adapted);
    if (valueResult.result.success)
        valueResult.value = outValue;

    return valueResult;
}