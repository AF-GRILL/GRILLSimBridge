// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include "RTI/encoding/DataElement.h"
#include "RTI/VariableLengthData.h"

extern "C" __declspec(dllimport) void HLA_SafeVectorAppend(std::vector<rti1516_2025::Octet>* TargetVector, const rti1516_2025::Octet* Data, size_t DataSize);

class CustomDataElementExtension : public rti1516_2025::DataElement
{
public:
	virtual ~CustomDataElementExtension() = default;
	virtual uint64_t getAsUInt64() const = 0;
	virtual int64_t getAsInt64() const = 0;
};

template<size_t ByteCount, bool BigEndian, bool IsSigned>
class THLACustomBasicData : public CustomDataElementExtension
{
	static_assert(ByteCount >= 1 && ByteCount <= 8, "ByteCount must be 1-8");
public:
	using StorageType = std::conditional_t<IsSigned, int64_t, uint64_t>;

	explicit THLACustomBasicData(StorageType InValue = 0) : Value(InValue) {}

	virtual ~THLACustomBasicData() override = default;

	std::unique_ptr<rti1516_2025::DataElement> clone() const override
	{
		return std::make_unique<THLACustomBasicData>(Value);
	}

	void encodeInto(std::vector<rti1516_2025::Octet>& Buffer) const override
	{
		rti1516_2025::Octet TempBuffer[8];
		FillRawBytes(TempBuffer);

		//Hand the buffer to the HLA Shim to avoid cross boundary heap corruption issues
		HLA_SafeVectorAppend(&Buffer, TempBuffer, ByteCount);
	}

	rti1516_2025::VariableLengthData encode() const override
	{
		rti1516_2025::Octet TempBuffer[8];
		FillRawBytes(TempBuffer);

		//Let the RTI DLL handle copying this buffer to avoid cross boundary issues
		return rti1516_2025::VariableLengthData(TempBuffer, ByteCount);
	}

	void encode(rti1516_2025::VariableLengthData& OutData) const override { OutData = encode(); }

	size_t decodeFrom(std::vector<rti1516_2025::Octet> const& Buffer, size_t Index) override
	{
		if (Index + ByteCount > Buffer.size())
		{
			return Index;
		}

		uint64_t Bits = 0;
		if constexpr (BigEndian)
		{
			for (size_t i = 0; i < ByteCount; ++i)
				Bits = (Bits << 8) | Buffer[Index + i];
		}
		else
		{
			for (size_t i = 0; i < ByteCount; ++i)
				Bits |= (static_cast<uint64_t>(Buffer[Index + i]) << (i * 8));
		}

		if constexpr (IsSigned)
		{
			if constexpr (ByteCount < 8)
			{
				constexpr uint64_t SignBit = uint64_t(1) << (ByteCount * 8 - 1);
				if (Bits & SignBit)
					Bits |= (~uint64_t(0) << (ByteCount * 8));
			}
			//ByteCount == 8: the 64-bit value already fully occupies Bits, nothing to sign-extend
		}

		Value = static_cast<StorageType>(Bits);
		return Index + ByteCount;
	}

	DataElement& decode(rti1516_2025::VariableLengthData const& InData) override
	{
		const auto* Bytes = static_cast<const rti1516_2025::Octet*>(InData.data());
		std::vector<rti1516_2025::Octet> Buffer(Bytes, Bytes + InData.size());
		decodeFrom(Buffer, 0);
		return *this;
	}

	size_t getEncodedLength() const override { return ByteCount; }
	unsigned int getOctetBoundary() const override { return static_cast<unsigned int>(std::min(ByteCount, size_t(8))); }

	rti1516_2025::Integer64 hash() const override
	{
		return static_cast<rti1516_2025::Integer64>(Value);
	}

	StorageType get() const { return Value; }
	void set(StorageType InValue) { Value = InValue; }

	uint64_t getAsUInt64() const override { return static_cast<uint64_t>(Value); }
	int64_t getAsInt64() const override { return static_cast<int64_t>(Value); }

private:
	StorageType Value;

	void FillRawBytes(rti1516_2025::Octet* OutBuffer) const
	{
		size_t Index = 0;
		uint64_t Bits = static_cast<uint64_t>(Value);

		//Build the buffer locally
		if constexpr (BigEndian)
		{
			for (int i = static_cast<int>(ByteCount) - 1; i >= 0; --i)
			{
				OutBuffer[Index++] = static_cast<rti1516_2025::Octet>((Bits >> (i * 8)) & 0xFF);
			}
		}
		else
		{
			for (size_t i = 0; i < ByteCount; ++i)
			{
				OutBuffer[Index++] = static_cast<rti1516_2025::Octet>((Bits >> (i * 8)) & 0xFF);
			}
		}
	}
};

// Runtime-dispatch counterpart to the template above, for cases where ByteCount/BigEndian/IsSigned aren't known until runtime (e.g. the decoder's registry-fallback path)
std::unique_ptr<rti1516_2025::DataElement> MakeCustomBasicDataRuntime(size_t ByteCount, bool BigEndian, bool IsSigned, uint64_t Value = 0);