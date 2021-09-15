/** @file   KFileSerializer.h
@desc   interface of KFileSerializer
@author robobeg@kogstudios.com
*/
#ifndef __UTIL_FILE_SERIALIZER_H__
#define __UTIL_FILE_SERIALIZER_H__

#include "util_types.h"
#include <vector>
#include <string>
#include <map>

CCL_NAMESPACE_BEGIN


class KFileSerializer
{
public:

    /*CONSTRUCTOR*/     KFileSerializer() : m_b16BitMode(false) {}
    void                Clear()         { m_vecbBuffer.clear(); m_mapStringOffset.clear(); m_b16BitMode = false; }
    uint32_t            GetSize() const { return (uint32_t)m_vecbBuffer.size(); }
    uint32_t            GetAlignedSize() const { return align_up(GetSize(), _AddressSize()); }
    void                Swap(std::vector<uint8_t>& vecbInOut_);

    bool                LoadFile(const char* pszInFilename_, uint32_t dwInSize_ = 0);
    bool                SaveFile(const char* pszInFilename_) const;

    uint32_t            EnlargeToSize(uint32_t dwInNewSize_);
    uint32_t            AppendSpace(uint32_t dwInSize_);
    uint32_t            AppendData(uint32_t dwInSize_, const void* pInData_);
    uint32_t            AppendString(const char* pszInChar_);
    uint32_t            AppendString(const std::string& strIn_);
    void*               AccessData(uint32_t dwInOffset_, uint32_t dwInSize_);
    const void*         AccessData(uint32_t dwInOffset_, uint32_t dwInSize_) const;
    bool                RetrieveData(void* pOutData_, uint32_t dwInOffset_, uint32_t dwInSize_) const;

    bool                CopyData(uint32_t dwInOffset_, uint32_t dwInSize_, const void* pInData_);
    void                Set16bitMode(bool b16Bit) { m_b16BitMode = b16Bit; }

private:
    uint32_t            _AddressSize() const { return (m_b16BitMode) ? sizeof(uint16_t) : sizeof(uint32_t); }

private:

    std::vector<uint8_t>   m_vecbBuffer;
    std::map<std::string, uint32_t>
                        m_mapStringOffset;
    bool                m_b16BitMode;
};//class KFileSerializer

class KMemoryDeserializer
{
public:

    /*CONSTRUCTOR*/         KMemoryDeserializer(uint32_t dwInSize_, const void* pInData_)
        : m_dwSize(dwInSize_)
        , m_pData(pInData_)
    {
        assert(dwInSize_ == 0 || pInData_ != NULL);
    }//KMemoryDeserializer()
    const void*         GetData() const { return m_pData; }
    uint32_t            GetSize() const { return m_dwSize; }
    bool                CheckRange(uint32_t dwInOffset_, uint32_t dwInSize_) const { return dwInOffset_ + dwInSize_ <= m_dwSize; }
    bool                RetrieveData(void* pOutData_, uint32_t dwInOffset_, uint32_t dwInSize_) const;
    std::pair<const char*, unsigned>
                        RetrieveStringDataAndSize(uint32_t dwInOffset_) const;
    const std::string&  RetrieveStdString(uint32_t dwInOffset_, std::string& strBuffer_) const;
    bool                RetrieveString(std::string& strOut_, uint32_t dwInOffset_) const;
    const void*         AccessData(uint32_t dwInOffset_, uint32_t dwInSize_) const;
    void                Set16bitMode(bool b16Bit) { m_b16bitMode = b16Bit; }

private:
    uint32_t            _AddressSize() const { return (m_b16bitMode) ? sizeof(uint16_t) : sizeof(uint32_t); }

private:

    const void*         m_pData;
    uint32_t            m_dwSize;
    bool                m_b16bitMode;
};//class KMemoryDeserializer

CCL_NAMESPACE_END

#endif // #ifndef __UTIL_FILE_SERIALIZER_H__
