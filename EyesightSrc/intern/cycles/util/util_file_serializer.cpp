/** @file   KFileSerializer.cpp
@desc   implementation of KFileSerializer
*/


#include "util/util_file_serializer.h"
#include <stdio.h>
#include <string.h>


CCL_NAMESPACE_BEGIN



void    KFileSerializer::Swap(std::vector<uint8_t>& vecbInOut_)
{
    vecbInOut_.swap(m_vecbBuffer);
    m_mapStringOffset.clear();
}//KFileSerializer::Swap()


bool KFileSerializer::LoadFile(const char* pszInFilename_, uint32_t dwInSize_)
{
    Clear();

    assert(pszInFilename_ != nullptr && pszInFilename_[0] != 0);
    if (!(pszInFilename_ != nullptr && pszInFilename_[0] != 0))
        return false;

    FILE*     fp = fopen(pszInFilename_, "rb");
    if (fp == nullptr)
        return false;
    fseek(fp, 0L, SEEK_END);
    long dwSize = ftell(fp);
    if (dwSize <= 0 )
    {
        fclose(fp);
        return false;
    }//if
    if (dwInSize_ > 0 && dwSize > dwInSize_)
        dwSize = dwInSize_;
    AppendSpace(dwSize);
    fseek(fp, 0L, SEEK_SET);
    size_t szRead = fread(m_vecbBuffer.data(), 1, dwSize, fp);
    fclose(fp);
    return szRead == dwSize;
}//KFileSerializer::LoadFile()


bool KFileSerializer::SaveFile(const char* pszInFilename_) const
{
    assert(pszInFilename_ != nullptr && pszInFilename_[0] != 0);
    if (!(pszInFilename_ != nullptr && pszInFilename_[0] != 0))
        return false;

    uint32_t   dwSize = GetSize();
    if (dwSize == 0)
        return false;

    FILE*     fp = fopen(pszInFilename_, "wb");
    if (fp == nullptr)
        return false;

    uint32_t   dwNumWrites = 0;
    size_t szWrite = fwrite(m_vecbBuffer.data(), 1, dwSize, fp);
    fclose(fp);
    return szWrite == dwSize;
}//KFileSerializer::SaveFile()


uint32_t   KFileSerializer::AppendSpace(uint32_t dwInSize_)
{
    if (dwInSize_ == 0)
        return 0;
    uint32_t   dwSize = GetAlignedSize();
    m_vecbBuffer.resize(dwSize + dwInSize_, 0);
    return  dwSize;
}//KFileSerializer::AppendSpace()


uint32_t    KFileSerializer::EnlargeToSize(uint32_t dwInNewSize_)
{
    uint32_t   dwSize = GetSize();
    if (dwSize >= dwInNewSize_)
        return dwSize;
    m_vecbBuffer.resize(dwInNewSize_, 0);
    return dwInNewSize_;
}


uint32_t   KFileSerializer::AppendData(uint32_t dwInSize_, const void* pInData_)
{
    if (dwInSize_ == 0)
        return 0;
    assert(pInData_ != nullptr);
    uint32_t   dwSize = GetAlignedSize();
    m_vecbBuffer.resize(dwSize + dwInSize_, 0);
    memcpy(&m_vecbBuffer[dwSize], pInData_, dwInSize_);

    return  dwSize;
}//KFileSerializer::AppendData()


uint32_t   KFileSerializer::AppendString(const char* pszInChar_)
{
    if (pszInChar_ == nullptr)
        return 0;

    uint32_t   dwSize = GetAlignedSize();
    uint32_t   dwLength = (uint32_t)strlen(pszInChar_);
    std::pair<std::map<std::string, uint32_t>::iterator, bool> insertResult
        = m_mapStringOffset.insert(std::pair<const std::string, uint32_t>(pszInChar_, dwSize));
    if (!insertResult.second)
    {
        return insertResult.first->second;
    }//if
    m_vecbBuffer.resize(dwSize + _AddressSize() + dwLength, 0);
    memcpy(&m_vecbBuffer[dwSize], &dwLength, _AddressSize());
    if (dwLength != 0 )
        memcpy(&m_vecbBuffer[dwSize + _AddressSize()], pszInChar_, dwLength);
    return  dwSize;
}//KFileSerializer::AppendString()


uint32_t   KFileSerializer::AppendString(const std::string& strIn_)
{
    uint32_t   dwSize = GetAlignedSize();
    uint32_t   dwLength = (uint32_t)strIn_.size();
    std::pair<std::map<std::string, uint32_t>::iterator, bool> insertResult
        = m_mapStringOffset.insert(std::pair<const std::string, uint32_t>(strIn_, dwSize));
    if (!insertResult.second)
    {
        return insertResult.first->second;
    }//if
    m_vecbBuffer.resize(dwSize + _AddressSize() + dwLength, 0);
    memcpy(&m_vecbBuffer[dwSize], &dwLength, _AddressSize());
    if (dwLength != 0)
        memcpy(&m_vecbBuffer[dwSize + _AddressSize()], strIn_.c_str(), dwLength);
    return  dwSize;
}//KFileSerializer::AppendString()


void*   KFileSerializer::AccessData(uint32_t dwInOffset_, uint32_t dwInSize_)
{
    assert(dwInOffset_ + dwInSize_ <= GetSize());
    if (dwInOffset_ + dwInSize_ > GetSize())
        return nullptr;
    return  &m_vecbBuffer[dwInOffset_];
}//KFileSerializer::AccessData()


const void* KFileSerializer::AccessData(uint32_t dwInOffset_, uint32_t dwInSize_) const
{
    assert(dwInOffset_ + dwInSize_ <= GetSize());
    if (dwInOffset_ + dwInSize_ > GetSize())
        return nullptr;
    return  &m_vecbBuffer[dwInOffset_];
}//KFileSerializer::AccessData()


bool KFileSerializer::RetrieveData(void* pOutData_, uint32_t dwInOffset_, uint32_t dwInSize_) const
{
    const void* pData = AccessData(dwInOffset_, dwInSize_);
    if (pData == nullptr)
        return false;
    memcpy(pOutData_, pData, dwInSize_);
    return true;
}//KFileSerializer::RetrieveData()


bool KFileSerializer::CopyData(uint32_t dwInOffset_, uint32_t dwInSize_, const void* pInData_)
{
    assert(dwInOffset_ + dwInSize_ <= GetSize());
    if (dwInOffset_ + dwInSize_ > GetSize())
        return false;
    if (dwInSize_ == 0)
        return true;
    assert(pInData_ != nullptr);
    memcpy(&m_vecbBuffer[dwInOffset_], pInData_, dwInSize_);

    return true;
}//KFileSerializer::CopyData()


const void* KMemoryDeserializer::AccessData(uint32_t dwInOffset_, uint32_t dwInSize_) const
{
    if (!CheckRange(dwInOffset_, dwInSize_))
        return nullptr;
    return  &static_cast<const uint8_t*>(m_pData)[dwInOffset_];
}//KMemoryDeserializer::AccessData()


bool KMemoryDeserializer::RetrieveData(void* pOutData_, uint32_t dwInOffset_, uint32_t dwInSize_) const
{
    const void* pData = AccessData(dwInOffset_, dwInSize_);
    if (pData == nullptr)
        return false;
    memcpy(pOutData_, pData, dwInSize_);
    return true;
}//KMemoryDeserializer::RetrieveData()


bool KMemoryDeserializer::RetrieveString(std::string& strOut_, uint32_t dwInOffset_) const
{
    strOut_.resize(0);
    uint32_t   dwSize = 0;
    bool bRet = RetrieveData(&dwSize, dwInOffset_, _AddressSize());
    if (bRet == false)
        return false;
    if (dwSize == 0)
    {
        return true;
    }
    const uint8_t* pbString = (const uint8_t*)AccessData(dwInOffset_ + _AddressSize(), dwSize);
    if (pbString == nullptr)
        return false;
    strOut_.assign(&pbString[0], &pbString[dwSize]);
    return true;
}//KMemoryDeserializer::RetrieveString()


std::pair<const char*, unsigned> KMemoryDeserializer::RetrieveStringDataAndSize(uint32_t dwInOffset_) const
{
    std::pair<const char*, unsigned>  kStringSize(nullptr, 0);
    uint32_t   dwSize = 0;
    bool bRet = RetrieveData(&dwSize, dwInOffset_, _AddressSize());
    if (bRet == false)
        return kStringSize;
    if (dwSize == 0)
    {
        kStringSize.first = "";
        kStringSize.second = 0;
        return kStringSize;
    }
    const char* pString = (const char*)AccessData(dwInOffset_ + _AddressSize(), dwSize);
    if (pString == nullptr)
        return kStringSize;
    kStringSize.first = pString;
    kStringSize.second = (unsigned)dwSize;
    return kStringSize;
}//KMemoryDeserializer::RetrieveString()

const std::string&  KMemoryDeserializer::RetrieveStdString(uint32_t dwInOffset_, std::string& strBuffer_) const
{
    strBuffer_.resize(0);
    uint32_t   dwSize = 0;
    bool bRet = RetrieveData(&dwSize, dwInOffset_, _AddressSize());
    if (bRet == false)
        return strBuffer_;
    if (dwSize == 0)
    {
        return strBuffer_;
    }
    const char* pString = (const char*)AccessData(dwInOffset_ + _AddressSize(), dwSize);
    if (pString == nullptr)
    {
        return strBuffer_;
    }//if
    strBuffer_.assign(pString, dwSize);
    return  strBuffer_;
}//KMemoryDeserializer::RetrieveString()

CCL_NAMESPACE_END