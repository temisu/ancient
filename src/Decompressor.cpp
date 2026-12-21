/* Copyright (C) Teemu Suutari */

#include "Decompressor.hpp"

#include <memory>
#include <vector>
#include <tuple>

#include "ByteKillerDecompressor.hpp"
#include "BZIP2Decompressor.hpp"
#include "CompactDecompressor.hpp"
#include "CompressDecompressor.hpp"
#include "CRMDecompressor.hpp"
#include "DEFLATEDecompressor.hpp"
#include "DMSDecompressor.hpp"
#include "FreezeDecompressor.hpp"
#include "GRNDDecompressor.hpp"
#include "IceDecompressor.hpp"
#include "IMPDecompressor.hpp"
#include "JAMPackerDecompressor.hpp"
#include "LOBDecompressor.hpp"
#include "MMCMPDecompressor.hpp"
#include "PackDecompressor.hpp"
#include "PMCDecompressor.hpp"
#include "PPDecompressor.hpp"
#include "RNCDecompressor.hpp"
#include "SCOCompressDecompressor.hpp"
#include "StoneCrackerDecompressor.hpp"
#include "TPWMDecompressor.hpp"
#include "VicXDecompressor.hpp"
#include "XPKMain.hpp"

namespace ancient::internal
{

// ---

static std::vector<std::tuple<bool(*)(uint32_t,uint32_t),std::shared_ptr<Decompressor>(*)(const Buffer&,bool,bool),bool>> decompressors={
	{BZIP2Decompressor::detectHeader,BZIP2Decompressor::create,true},
	{CompactDecompressor::detectHeader,CompactDecompressor::create,false},
	{CompressDecompressor::detectHeader,CompressDecompressor::create,false},
	{CRMDecompressor::detectHeader,CRMDecompressor::create,true},
	{DEFLATEDecompressor::detectHeader,DEFLATEDecompressor::create,false},
	{DMSDecompressor::detectHeader,DMSDecompressor::create,true},
	{FreezeDecompressor::detectHeader,FreezeDecompressor::create,false},
	{GRNDDecompressor::detectHeader,GRNDDecompressor::create,true},
	{IceDecompressor::detectHeader,IceDecompressor::create,true},
	{IMPDecompressor::detectHeader,IMPDecompressor::create,true},
	{JAMPackerDecompressor::detectHeader,JAMPackerDecompressor::create,true},
	{LOBDecompressor::detectHeader,LOBDecompressor::create,true},
	{MMCMPDecompressor::detectHeader,MMCMPDecompressor::create,true},
	{PackDecompressor::detectHeader,PackDecompressor::create,false},
	{PMCDecompressor::detectHeader,PMCDecompressor::create,true},
	{PPDecompressor::detectHeader,PPDecompressor::create,true},
	{RNCDecompressor::detectHeader,RNCDecompressor::create,true},
	{SCOCompressDecompressor::detectHeader,SCOCompressDecompressor::create,false},
	{TPWMDecompressor::detectHeader,TPWMDecompressor::create,true},
	{VicXDecompressor::detectHeader,VicXDecompressor::create,true},
	{XPKMain::detectHeader,XPKMain::create,true},
	// Formats with missing id / uncertain detection - they are last
	{StoneCrackerDecompressor::detectHeader,StoneCrackerDecompressor::create,true},
	{ByteKillerDecompressor::detectHeader,ByteKillerDecompressor::create,true}};

std::shared_ptr<Decompressor> Decompressor::createInternal(const Buffer &packedData,bool exactSizeKnown,bool verify,bool scanOnly)
{
	try
	{
		uint32_t hdr{(packedData.size()>=4)?packedData.readBE32(0):(uint32_t(packedData.readBE16(0))<<16)};
		uint32_t footer{(exactSizeKnown&&packedData.size()>=4)?packedData.readBE32(packedData.size()-4):0};
		for (auto &it : decompressors)
		{
			if (scanOnly && !std::get<2>(it))
				continue;

			try
			{
				if (std::get<0>(it)(hdr,footer)) return std::get<1>(it)(packedData,exactSizeKnown,verify);
			} catch (const Error&) {
				// try next on the list
			}
		}
		throw InvalidFormatError();
	} catch (const Buffer::Error&) {
		throw InvalidFormatError();
	}
}

std::shared_ptr<Decompressor> Decompressor::create(const Buffer &packedData,bool exactSizeKnown,bool verify)
{
	return createInternal(packedData,exactSizeKnown,verify,false);
}

bool Decompressor::detect(const Buffer &packedData,bool exactSizeKnown,bool scanOnly) noexcept
{
	if (packedData.size()<2) return false;
	// need to create the decompressor in order to work with bad detectors.
	try
	{
		return bool(createInternal(packedData,exactSizeKnown,true,scanOnly));
	} catch (const Error&) {
		return false;
	}
}

void Decompressor::decompress(Buffer &rawData,bool verify)
{
	// Simplifying the implementation of sub-decompressors. Just let the buffer-exception pass here,
	// and that will get translated into Decompressor exceptions
	try
	{
		decompressImpl(rawData,verify);
	} catch (const Buffer::Error&) {
		throw DecompressionError();
	}
}

size_t Decompressor::getImageSize() const noexcept
{
	return 0;
}

size_t Decompressor::getImageOffset() const noexcept
{
	return 0;
}

// 128M should be enough for everyone (this is retro!)
size_t Decompressor::getMaxPackedSize() noexcept
{
	return 0x800'0000U;
}

size_t Decompressor::getMaxRawSize() noexcept
{
	return 0x800'0000U;
}

}
