// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Third party headers
#include <RTI/encoding/DataElement.h>
#include <RTI/VariableLengthData.h>

extern "C" __declspec(dllimport) void HLA_SafeVectorAppend(std::vector<rti1516_2025::Octet>* TargetVector, const rti1516_2025::Octet* Data, size_t DataSize);

/// <summary>
/// Class extension for the rti1516_2025::DataElement that provides functions to get the value stored in it as uint64 or int64.
/// </summary>
class CustomDataElementExtension : public rti1516_2025::DataElement
{
public:
	virtual ~CustomDataElementExtension() = default;
	virtual uint64_t getAsUInt64() const = 0;
	virtual int64_t getAsInt64() const = 0;
};

/// <summary>
/// Template class used to create custom basic data types of the rti1516_2025::DataElement class.
/// </summary>
/// <typeparam name="ByteCount">The size in bytes of the custom basic data type.</typeparam>
/// <typeparam name="BigEndian">Whether or not the custom basic data type is big endian.</typeparam>
/// <typeparam name="IsSigned">Whether or not the custom basic data type is signed.</typeparam>
template<size_t ByteCount, bool BigEndian, bool IsSigned>
class THLACustomBasicData : public CustomDataElementExtension
{
	static_assert(ByteCount >= 1 && ByteCount <= 8, "ByteCount must be 1-8");
public:
	using StorageType = std::conditional_t<IsSigned, int64_t, uint64_t>;

	explicit THLACustomBasicData(StorageType InValue = 0) : Value(InValue) {}

	virtual ~THLACustomBasicData() override = default;

	/// <summary>
	/// Creates a copy of the current value of this THLACustomBasicData into a new std::unique_ptr<rti1516_2025::DataElement>
	/// </summary>
	/// <returns>An std::unique_ptr<rti1516_2025::DataElement> containing the copy of this THLACustomBasicData's value.</returns>
	std::unique_ptr<rti1516_2025::DataElement> clone() const override
	{
		return std::make_unique<THLACustomBasicData>(Value);
	}

	/// <summary>
	/// Appends this THLACustomBasicData's value to the provided buffer.
	/// </summary>
	/// <param name="Buffer">A reference to the std::vector<rti1516_2025::Octet> to encode this THLACustomBasicData's value into.</param>
	void encodeInto(std::vector<rti1516_2025::Octet>& Buffer) const override
	{
		rti1516_2025::Octet TempBuffer[8];
		FillRawBytes(TempBuffer);

		//Hand the buffer to the HLA Shim to avoid cross boundary heap corruption issues
		HLA_SafeVectorAppend(&Buffer, TempBuffer, ByteCount);
	}

	/// <summary>
	/// Creates an rti1516_2025::VariableLengthData containing the THLACustomBasicData's value.
	/// </summary>
	/// <returns>The rti1516_2025::VariableLengthData.</returns>
	rti1516_2025::VariableLengthData encode() const override
	{
		rti1516_2025::Octet TempBuffer[8];
		FillRawBytes(TempBuffer);

		//Let the RTI DLL handle copying this buffer to avoid cross boundary issues
		return rti1516_2025::VariableLengthData(TempBuffer, ByteCount);
	}

	/// <summary>
	/// Encodes this THLACustomBasicData's value into an existing rti1516_2025::VariableLengthData.
	/// </summary>
	/// <param name="OutData">A reference to the rti1516_2025::VariableLengthData to encode this THLACustomBasicData's value into.</param>
	void encode(rti1516_2025::VariableLengthData& OutData) const override { OutData = encode(); }

	/// <summary>
	/// Decode the provided buffer, starting at the provided index and set this THLACustomBasicData's value.
	/// </summary>
	/// <param name="Buffer">The buffer to decode from.</param>
	/// <param name="Index">The index in the buffer to start decoding at.</param>
	/// <returns>The index of the buffer that the decode finished at.</returns>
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

	/// <summary>
	/// Decode the provided rti1516_2025::VariableLengthData and set this THLACustomBasicData's value.
	/// </summary>
	/// <param name="InData">The data to decode.</param>
	/// <returns>A reference to this DataElement after decoding.</returns>
	DataElement& decode(rti1516_2025::VariableLengthData const& InData) override
	{
		const auto* Bytes = static_cast<const rti1516_2025::Octet*>(InData.data());
		std::vector<rti1516_2025::Octet> Buffer(Bytes, Bytes + InData.size());
		decodeFrom(Buffer, 0);
		return *this;
	}

	/// <summary>
	/// Gets the byte length of this THLACustomBasicData.
	/// </summary>
	/// <returns>The byte length.</returns>
	size_t getEncodedLength() const override { return ByteCount; }
	/// <summary>
	/// Gets the octet boundary of this THLACustomBasicData. Always the minimum of either 8 or the current byte count.
	/// </summary>
	/// <returns>The octet boundary.</returns>
	unsigned int getOctetBoundary() const override { return static_cast<unsigned int>(std::min(ByteCount, size_t(8))); }

	rti1516_2025::Integer64 hash() const override
	{
		return static_cast<rti1516_2025::Integer64>(Value);
	}

	/// <summary>
	/// Get the current value of this THLACustomBasicData.
	/// </summary>
	/// <returns>The value as a StorageType (std::conditional_t<IsSigned, int64_t, uint64_t>).</returns>
	StorageType get() const { return Value; }
	/// <summary>
	/// Sets the current value of this THLACustomBasicData.
	/// </summary>
	/// <param name="InValue">The new value that this THLACustomBasicData should hold.</param>
	void set(StorageType InValue) { Value = InValue; }

	/// <summary>
	/// Gets the current value of this THLACustomBasicData as a uint64.
	/// </summary>
	/// <returns>The value as a uint64.</returns>
	uint64_t getAsUInt64() const override { return static_cast<uint64_t>(Value); }
	/// <summary>
	/// Gets the current value of this THLACustomBasicData as an int64.
	/// </summary>
	/// <returns>The value as an int64.</returns>
	int64_t getAsInt64() const override { return static_cast<int64_t>(Value); }

private:
	StorageType Value;

	/// <summary>
	/// Appends the current value held by this THLACustomBasicData to the provided buffer.
	/// </summary>
	/// <param name="OutBuffer">A pointer to the buffer to append to.</param>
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

/// <summary>
/// Runtime-dispatch counterpart to the THLACustomBasicData template. Used for cases where ByteCount/BigEndian/IsSigned aren't known until runtime.
/// Creates a THLACustomBasicData from runtime values by looking up a pre-instantiated factory. Covers 1-8 bytes x 2 endiannesses x 2 signednesses = 32 entries.
/// </summary>
/// <param name="ByteCount">The size of the data in bytes. Must be between 1 and 8.</param>
/// <param name="BigEndian">True for big-endian encoding, false for little-endian.</param>
/// <param name="IsSigned">True if the value is signed, false if unsigned.</param>
/// <param name="Value">The initial value to store in the data element.</param>
/// <returns>The newly created data element.</returns>
std::unique_ptr<rti1516_2025::DataElement> MakeCustomBasicDataRuntime(size_t ByteCount, bool BigEndian, bool IsSigned, uint64_t Value = 0);