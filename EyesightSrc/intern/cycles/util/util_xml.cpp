#include "util/util_xml.h"
#include "util/util_types.h"

CCL_NAMESPACE_BEGIN

#define KOGXML_FORMAT_MAGIC0          'K'
#define KOGXML_FORMAT_MAGIC1          'M'
#define KOGXML_FORMAT_MAGIC2          'L'
#define KOGXML_FORMAT_MAGIC3          ' '
#define KOGXML_FORMAT_VERSION         0x0200
//#define KOGXML_FORMAT_16BIT           0x80000000

enum EKXmlNodeType
{
    KXML_ELEMENT,
    KXML_TEXT,
    KXML_NUM_TYPES
};//enum EKXmlNodeType


struct KXmlHeaderCore
{
    union {
        uint32_t           m_dwMagic;
        uint8_t            m_ac[4];
    };
    uint32_t               m_dwVersion;
};//struct KXmlHeader


struct KXmlHeader : public KXmlHeaderCore
{
    uint32_t               m_dwOffset_Version;
    uint32_t               m_dwOffset_Encoding;
    uint32_t               m_dwOffset_Standalone;
    uint32_t               m_dwOffset_RootNode;
};//struct KXmlHeader


struct  KXmlNode
{
    uint32_t               m_dwOffset_Name;
    uint32_t               m_dwOffset_Text;
    uint32_t               m_dwNumAttributes;
    uint32_t               m_dwOffset_Attributes;
    uint32_t               m_dwNumChildren;
    uint32_t               m_dwOffset_Children;
};//struct KXmlNode


struct KXmlAttribute
{
    uint32_t               m_dwOffset_Name;
    uint32_t               m_dwOffset_Value;
};//struct KXmlAttribute


//struct KXmlHeader16bit : public KXmlHeaderCore
//{
//    uint16_t               m_wOffset_Version;
//    uint16_t               m_wOffset_Encoding;
//    uint16_t               m_wOffset_Standalone;
//    uint16_t               m_wOffset_RootNode;
//};//struct KXmlHeader
//
//
//struct  KXmlNode16bit
//{
//    uint16_t               m_wOffset_Name;
//    uint16_t               m_wOffset_Text;
//    uint16_t               m_wNumAttributes;
//    uint16_t               m_wOffset_Attributes;
//    uint16_t               m_wNumChildren;
//    uint16_t               m_wOffset_Children;
//};//struct KXmlNode
//
//
//struct KXmlAttribute16bit
//{
//    uint16_t               m_wOffset_Name;
//    uint16_t               m_wOffset_Value;
//};//struct KXmlAttribute



static bool _LoadKmlNode(PUGIXML_NAMESPACE::xml_node xmlOutParent_, const KMemoryDeserializer& kInMemory_, uint32_t dwInOffset_)
{
    if (dwInOffset_ == 0)
        return false;

    KXmlNode    kXmlNode;

    bool bRet = kInMemory_.RetrieveData(&kXmlNode, dwInOffset_, sizeof(kXmlNode));
    if (bRet == false)
        return false;

    std::string strTemp1;
    std::string strTemp2;

    PUGIXML_NAMESPACE::xml_node xmlNode = xmlOutParent_.append_child(kInMemory_.RetrieveStdString(kXmlNode.m_dwOffset_Name, strTemp1).c_str());
    assert(xmlNode);
    if (kXmlNode.m_dwNumAttributes > 0)
    {
        const KXmlAttribute* pkXmlAttribute = (const KXmlAttribute*)kInMemory_.AccessData(kXmlNode.m_dwOffset_Attributes
            , sizeof(KXmlAttribute) * kXmlNode.m_dwNumAttributes);
        assert(pkXmlAttribute != NULL);
        if (pkXmlAttribute != NULL)
        {
            for (uint32_t dwAttrib = 0; dwAttrib < kXmlNode.m_dwNumAttributes; dwAttrib++)
            {
                PUGIXML_NAMESPACE::xml_attribute attr = xmlNode.append_attribute(kInMemory_.RetrieveStdString(pkXmlAttribute[dwAttrib].m_dwOffset_Name, strTemp1).c_str());
                attr = kInMemory_.RetrieveStdString(pkXmlAttribute[dwAttrib].m_dwOffset_Value, strTemp2).c_str();
            }//for
        }//if
    }//if

    if (kXmlNode.m_dwOffset_Text != 0)
    {
        PUGIXML_NAMESPACE::xml_text xmlText = xmlOutParent_.text();
        xmlText = kInMemory_.RetrieveStdString(kXmlNode.m_dwOffset_Text, strTemp1).c_str();
    }

    if (kXmlNode.m_dwNumChildren != 0 && kXmlNode.m_dwOffset_Children != 0 )
    {
        uint32_t dwOffset = kXmlNode.m_dwOffset_Children;
        for (uint32_t dwChild = 0; dwChild != kXmlNode.m_dwNumChildren; dwChild++, dwOffset += sizeof(KXmlNode) )
        {
            bool bRet = _LoadKmlNode(xmlNode, kInMemory_, dwOffset);
            assert(bRet);
            if (bRet == false)
                return false;
        }
    }//if

    return true;
}//_LoadKmlNode()

//
//static bool _LoadKmlNode16bit(PUGIXML_NAMESPACE::xml_node xmlOutParent_, const KMemoryDeserializer& kInMemory_, uint32_t dwInOffset_)
//{
//    if (dwInOffset_ == 0)
//        return false;
//
//    KXmlNode16bit    kXmlNode;
//
//    bool bRet = kInMemory_.RetrieveData(&kXmlNode, dwInOffset_, sizeof(kXmlNode));
//    if (bRet == false)
//        return false;
//
//    std::string strTemp1;
//    std::string strTemp2;
//
//    PUGIXML_NAMESPACE::xml_node xmlNode = xmlOutParent_.append_child(kInMemory_.RetrieveStdString(kXmlNode.m_wOffset_Name, strTemp1).c_str());
//    assert(xmlNode);
//    if (kXmlNode.m_wNumAttributes > 0)
//    {
//        const KXmlAttribute16bit* pkXmlAttribute = (const KXmlAttribute16bit*)kInMemory_.AccessData(kXmlNode.m_wOffset_Attributes
//            , sizeof(KXmlAttribute16bit) * kXmlNode.m_wNumAttributes);
//        assert(pkXmlAttribute != NULL);
//        if (pkXmlAttribute != NULL)
//        {
//            for (uint16_t wAttrib = 0; wAttrib < kXmlNode.m_wNumAttributes; wAttrib++)
//            {
//                PUGIXML_NAMESPACE::xml_attribute attr = xmlNode.append_attribute(kInMemory_.RetrieveStdString(pkXmlAttribute[wAttrib].m_wOffset_Name, strTemp1).c_str());
//                attr = kInMemory_.RetrieveStdString(pkXmlAttribute[wAttrib].m_wOffset_Value, strTemp2).c_str();
//            }//for
//        }//if
//    }//if
//
//    if (kXmlNode.m_wOffset_Text != 0)
//    {
//        PUGIXML_NAMESPACE::xml_text xmlText = xmlOutParent_.text();
//        xmlText = kInMemory_.RetrieveStdString(kXmlNode.m_wOffset_Text, strTemp1).c_str();
//    }
//
//    if (kXmlNode.m_wNumChildren != 0 && kXmlNode.m_wOffset_Children != 0)
//    {
//        uint32_t dwOffset_Children = kXmlNode.m_wOffset_Children;
//        for (uint16_t wChild = 0; wChild != kXmlNode.m_wNumChildren; wChild++, dwOffset_Children += sizeof(KXmlNode16bit))
//        {
//            bool bRet = _LoadKmlNode16bit(xmlNode, kInMemory_, dwOffset_Children);
//            assert(bRet);
//            if (bRet == false)
//                return false;
//        }
//    }//if
//
//    return true;
//}//_LoadKmlNode()


PUGIXML_NAMESPACE::xml_parse_status read_xml_doc_from_file(PUGIXML_NAMESPACE::xml_document& doc, const char* pszFilePath_)
{
    doc.reset();

    assert(pszFilePath_ != nullptr && pszFilePath_[0] != 0);
    if ( false == (pszFilePath_ != nullptr && pszFilePath_[0] != 0) )
        return PUGIXML_NAMESPACE::status_file_not_found;

    KFileSerializer kFileSerializer;
    KXmlHeaderCore  kXmlHeaderCore;
    bool bRet = kFileSerializer.LoadFile(pszFilePath_, sizeof(kXmlHeaderCore));
    if ( bRet == false )
        return PUGIXML_NAMESPACE::status_file_not_found;

    {
        KMemoryDeserializer kMemory(sizeof(kXmlHeaderCore), kFileSerializer.AccessData(0, sizeof(kXmlHeaderCore)));
        bRet = kMemory.RetrieveData(&kXmlHeaderCore, 0, sizeof(kXmlHeaderCore));
        assert(bRet);
        if (!bRet)
            return PUGIXML_NAMESPACE::status_internal_error;

        if (kXmlHeaderCore.m_ac[0] != KOGXML_FORMAT_MAGIC0
            || kXmlHeaderCore.m_ac[1] != KOGXML_FORMAT_MAGIC1
            || kXmlHeaderCore.m_ac[2] != KOGXML_FORMAT_MAGIC2
            || kXmlHeaderCore.m_ac[3] != KOGXML_FORMAT_MAGIC3
            || kXmlHeaderCore.m_dwVersion != KOGXML_FORMAT_VERSION )
            return PUGIXML_NAMESPACE::status_unrecognized_tag;
    }
    bRet = kFileSerializer.LoadFile(pszFilePath_);
    if (bRet == false)
        return PUGIXML_NAMESPACE::status_file_not_found;
    KMemoryDeserializer kMemory(kFileSerializer.GetSize(), kFileSerializer.AccessData(0, kFileSerializer.GetSize()));

    //if (kXmlHeaderCore.m_dwVersion & KOGXML_FORMAT_16BIT)
    //{
    //    if (kFileSerializer.GetSize() > 65536 )
    //        return PUGIXML_NAMESPACE::status_unrecognized_tag;
    //    kMemory.Set16bitMode(true);

    //    KXmlHeader16bit  kXmlHeader;
    //    bRet = kMemory.RetrieveData(&kXmlHeader, 0, sizeof(kXmlHeader));
    //    assert(bRet);
    //    if (!bRet)
    //        return PUGIXML_NAMESPACE::status_internal_error;

    //    if (kXmlHeader.m_wOffset_RootNode == 0)
    //        return PUGIXML_NAMESPACE::status_unrecognized_tag;

    //    {
    //        std::string strVersion;
    //        std::string strEncoding;
    //        std::string strStandalone;
    //        PUGIXML_NAMESPACE::xml_node xmlDecl = doc.prepend_child(PUGIXML_NAMESPACE::node_declaration);
    //        assert(xmlDecl);
    //        xmlDecl.append_attribute("version") = kMemory.RetrieveStdString(kXmlHeader.m_wOffset_Version, strVersion).c_str();
    //        xmlDecl.append_attribute("encoding") = kMemory.RetrieveStdString(kXmlHeader.m_wOffset_Encoding, strEncoding).c_str();
    //        xmlDecl.append_attribute("standalone") = kMemory.RetrieveStdString(kXmlHeader.m_wOffset_Standalone, strStandalone).c_str();
    //    }

    //    bRet = _LoadKmlNode16bit(doc, kMemory, kXmlHeader.m_wOffset_RootNode);
    //    assert(bRet);
    //    if (bRet == false)
    //        return PUGIXML_NAMESPACE::status_unrecognized_tag;
    //}
    //else
    {
        kMemory.Set16bitMode(false);

        KXmlHeader  kXmlHeader;
        bRet = kMemory.RetrieveData(&kXmlHeader, 0, sizeof(kXmlHeader));
        assert(bRet);
        if (!bRet)
            return PUGIXML_NAMESPACE::status_internal_error;

        if (kXmlHeader.m_dwOffset_RootNode == 0)
            return PUGIXML_NAMESPACE::status_unrecognized_tag;

        {
            std::string strVersion;
            std::string strEncoding;
            std::string strStandalone;
            PUGIXML_NAMESPACE::xml_node xmlDecl = doc.prepend_child(PUGIXML_NAMESPACE::node_declaration);
            assert(xmlDecl);
            xmlDecl.append_attribute("version") = kMemory.RetrieveStdString(kXmlHeader.m_dwOffset_Version, strVersion).c_str();
            xmlDecl.append_attribute("encoding") = kMemory.RetrieveStdString(kXmlHeader.m_dwOffset_Encoding, strEncoding).c_str();
            xmlDecl.append_attribute("standalone") = kMemory.RetrieveStdString(kXmlHeader.m_dwOffset_Standalone, strStandalone).c_str();
        }

        bRet = _LoadKmlNode(doc, kMemory, kXmlHeader.m_dwOffset_RootNode);
        assert(bRet);
        if (bRet == false)
            return PUGIXML_NAMESPACE::status_unrecognized_tag;
    }

    return PUGIXML_NAMESPACE::status_ok;
}


static bool _WriteKmlNode(KFileSerializer& kInOutFile_, PUGIXML_NAMESPACE::xml_node xmlInNode_, uint32_t dwOffset )
{
    if (!xmlInNode_)
        return false;

    KXmlNode kXmlNode;
    kXmlNode.m_dwOffset_Name = 0;
    kXmlNode.m_dwOffset_Text = 0;
    kXmlNode.m_dwNumAttributes = 0;
    kXmlNode.m_dwOffset_Attributes = 0;
    kXmlNode.m_dwNumChildren = 0;
    kXmlNode.m_dwOffset_Children = 0;

    kXmlNode.m_dwOffset_Name = kInOutFile_.AppendString(xmlInNode_.name());

    uint32_t dwNumAttrib = 0;
    for (PUGIXML_NAMESPACE::xml_attribute_iterator ait = xmlInNode_.attributes_begin(); ait != xmlInNode_.attributes_end(); ++ait )
        dwNumAttrib++;
    kXmlNode.m_dwNumAttributes = dwNumAttrib;
    if (dwNumAttrib > 0)
    {
        kXmlNode.m_dwOffset_Attributes = kInOutFile_.AppendSpace(sizeof(KXmlAttribute) * dwNumAttrib);
        assert(kXmlNode.m_dwOffset_Attributes != 0);
        std::vector<KXmlAttribute>  veckAttribute(dwNumAttrib);
        uint32_t dwAttrib = 0;
        for (PUGIXML_NAMESPACE::xml_attribute_iterator ait = xmlInNode_.attributes_begin(); dwAttrib < dwNumAttrib; dwAttrib++, ++ait )
        {
            KXmlAttribute& kXmlAttribute = veckAttribute[dwAttrib];
            kXmlAttribute.m_dwOffset_Name = kInOutFile_.AppendString(ait->name());
            kXmlAttribute.m_dwOffset_Value = kInOutFile_.AppendString(ait->value());
        }//for
        bool bRet = kInOutFile_.CopyData(kXmlNode.m_dwOffset_Attributes,
            sizeof(KXmlAttribute) * dwNumAttrib, &veckAttribute[0]);
        assert(bRet);
        if (bRet == false)
            return false;
    }//if

    PUGIXML_NAMESPACE::xml_text xmlText = xmlInNode_.text();
    if (xmlText && xmlText.empty() == false)
    {
        kXmlNode.m_dwOffset_Text = kInOutFile_.AppendString(xmlText.get());
    }

    uint32_t dwNumChildren = 0;
    for (PUGIXML_NAMESPACE::xml_node_iterator it = xmlInNode_.begin(); it != xmlInNode_.end(); ++it )
    {
        if (it->type() == PUGIXML_NAMESPACE::node_element)
            dwNumChildren++;
    }//for
    kXmlNode.m_dwNumChildren = dwNumChildren;
    if (dwNumChildren > 0)
    {
        kXmlNode.m_dwOffset_Children = kInOutFile_.AppendSpace(sizeof(KXmlNode) * dwNumChildren);
        assert(kXmlNode.m_dwOffset_Children != 0);
        uint32_t dwOffset = kXmlNode.m_dwOffset_Children;
        for (PUGIXML_NAMESPACE::xml_node_iterator it = xmlInNode_.begin(); it != xmlInNode_.end(); ++it)
        {
            if (it->type() == PUGIXML_NAMESPACE::node_element)
            {
                bool bRet = _WriteKmlNode(kInOutFile_, *it, dwOffset);
                assert(bRet);
                if (bRet == false)
                    return false;
                dwOffset += sizeof(KXmlNode);
            }
        }
    }

    bool bRet = kInOutFile_.CopyData(dwOffset, sizeof(KXmlNode), &kXmlNode);
    assert(bRet);
    return bRet;
}//_WriteKmlNode()

//static bool _WriteKmlNode16bit(KFileSerializer& kInOutFile_, PUGIXML_NAMESPACE::xml_node xmlInNode_, uint32_t dwOffset)
//{
//    if (!xmlInNode_)
//        return false;
//
//    KXmlNode16bit kXmlNode;
//    kXmlNode.m_wOffset_Name = 0;
//    kXmlNode.m_wOffset_Text = 0;
//    kXmlNode.m_wNumAttributes = 0;
//    kXmlNode.m_wOffset_Attributes = 0;
//    kXmlNode.m_wNumChildren = 0;
//    kXmlNode.m_wOffset_Children = 0;
//
//    kXmlNode.m_wOffset_Name = (uint16_t) kInOutFile_.AppendString(xmlInNode_.name());
//
//    uint32_t dwNumAttrib = 0;
//    for (PUGIXML_NAMESPACE::xml_attribute_iterator ait = xmlInNode_.attributes_begin(); ait != xmlInNode_.attributes_end(); ++ait)
//        dwNumAttrib++;
//    kXmlNode.m_wNumAttributes = (uint16_t) dwNumAttrib;
//    if (dwNumAttrib > 0)
//    {
//        uint32_t dwOffset_Attributes = kInOutFile_.AppendSpace(sizeof(KXmlAttribute16bit) * dwNumAttrib);
//        kXmlNode.m_wOffset_Attributes = (uint16_t)dwOffset_Attributes;
//        assert(kXmlNode.m_wOffset_Attributes != 0);
//        std::vector<KXmlAttribute16bit>  veckAttribute(dwNumAttrib);
//        uint32_t dwAttrib = 0;
//        for (PUGIXML_NAMESPACE::xml_attribute_iterator ait = xmlInNode_.attributes_begin(); dwAttrib < dwNumAttrib; dwAttrib++, ++ait)
//        {
//            KXmlAttribute16bit& kXmlAttribute = veckAttribute[dwAttrib];
//            kXmlAttribute.m_wOffset_Name = (uint16_t) kInOutFile_.AppendString(ait->name());
//            kXmlAttribute.m_wOffset_Value = (uint16_t)kInOutFile_.AppendString(ait->value());
//        }//for
//        bool bRet = kInOutFile_.CopyData(dwOffset_Attributes, sizeof(KXmlAttribute16bit) * dwNumAttrib, &veckAttribute[0]);
//        assert(bRet);
//        if (bRet == false)
//            return false;
//    }//if
//
//    PUGIXML_NAMESPACE::xml_text xmlText = xmlInNode_.text();
//    if (xmlText && xmlText.empty() == false)
//    {
//        kXmlNode.m_wOffset_Text = (uint16_t) kInOutFile_.AppendString(xmlText.get());
//    }
//
//    uint32_t dwNumChildren = 0;
//    for (PUGIXML_NAMESPACE::xml_node_iterator it = xmlInNode_.begin(); it != xmlInNode_.end(); ++it)
//    {
//        if (it->type() == PUGIXML_NAMESPACE::node_element)
//            dwNumChildren++;
//    }//for
//    kXmlNode.m_wNumChildren = (uint16_t) dwNumChildren;
//    if (dwNumChildren > 0)
//    {
//        uint32_t dwOffset_Children = kInOutFile_.AppendSpace(sizeof(KXmlNode16bit) * dwNumChildren);
//        assert(dwOffset_Children != 0);
//        kXmlNode.m_wOffset_Children = (uint16_t)dwOffset_Children;
//        for (PUGIXML_NAMESPACE::xml_node_iterator it = xmlInNode_.begin(); it != xmlInNode_.end(); ++it)
//        {
//            if (it->type() == PUGIXML_NAMESPACE::node_element)
//            {
//                bool bRet = _WriteKmlNode16bit(kInOutFile_, *it, dwOffset_Children);
//                assert(bRet);
//                if (bRet == false)
//                    return false;
//                dwOffset_Children += sizeof(KXmlNode16bit);
//            }
//        }
//    }
//
//    bool bRet = kInOutFile_.CopyData(dwOffset, sizeof(KXmlNode16bit), &kXmlNode);
//    assert(bRet);
//    return bRet;
//}//_WriteKmlNode()


bool    write_xml_doc_to_file_serializer(KFileSerializer& kInOutFile_, const PUGIXML_NAMESPACE::xml_document& xmlInDocument_)
{
    kInOutFile_.Clear();
    //kInOutFile_.Set16bitMode(true);

    //{
    //    uint32_t   dwHeaderOffset = kInOutFile_.AppendSpace(sizeof(KXmlHeader16bit));
    //    KXmlHeader16bit  kXmlHeader;
    //    kXmlHeader.m_ac[0] = KOGXML_FORMAT_MAGIC0;
    //    kXmlHeader.m_ac[1] = KOGXML_FORMAT_MAGIC1;
    //    kXmlHeader.m_ac[2] = KOGXML_FORMAT_MAGIC2;
    //    kXmlHeader.m_ac[3] = KOGXML_FORMAT_MAGIC3;
    //    kXmlHeader.m_dwVersion = KOGXML_FORMAT_VERSION | KOGXML_FORMAT_16BIT;
    //    kXmlHeader.m_wOffset_Encoding = (uint16_t) kInOutFile_.AppendString("1.0");
    //    assert(kXmlHeader.m_wOffset_Encoding != 0);
    //    kXmlHeader.m_wOffset_RootNode = (uint16_t) kInOutFile_.AppendString("utf-8");
    //    assert(kXmlHeader.m_wOffset_RootNode != 0);
    //    kXmlHeader.m_wOffset_Standalone = (uint16_t) kInOutFile_.AppendString("yes");
    //    assert(kXmlHeader.m_wOffset_Standalone != 0);
    //    kXmlHeader.m_wOffset_RootNode = 0;

    //    PUGIXML_NAMESPACE::xml_node xmlRoot = xmlInDocument_.document_element();
    //    if (xmlRoot)
    //    {
    //        uint32_t dwOffsetRootNode = kInOutFile_.AppendSpace(sizeof(KXmlNode16bit));
    //        kXmlHeader.m_wOffset_RootNode = (uint16_t)dwOffsetRootNode;
    //        bool bRet = _WriteKmlNode16bit(kInOutFile_, xmlRoot, dwOffsetRootNode);
    //        assert(bRet);
    //        if (bRet == false)
    //            return false;
    //    }

    //    if (kInOutFile_.GetSize() <= 65536 )
    //    {
    //        bool bRet = kInOutFile_.CopyData(dwHeaderOffset, sizeof(kXmlHeader), &kXmlHeader);
    //        return bRet;
    //    }
    //}
    //kInOutFile_.Clear();
    kInOutFile_.Set16bitMode(false);
    {
        uint32_t   dwHeaderOffset = kInOutFile_.AppendSpace(sizeof(KXmlHeader));
        KXmlHeader  kXmlHeader;
        kXmlHeader.m_ac[0] = KOGXML_FORMAT_MAGIC0;
        kXmlHeader.m_ac[1] = KOGXML_FORMAT_MAGIC1;
        kXmlHeader.m_ac[2] = KOGXML_FORMAT_MAGIC2;
        kXmlHeader.m_ac[3] = KOGXML_FORMAT_MAGIC3;
        kXmlHeader.m_dwVersion = KOGXML_FORMAT_VERSION;
        kXmlHeader.m_dwOffset_Encoding = kInOutFile_.AppendString("1.0");
        assert(kXmlHeader.m_dwOffset_Encoding != 0);
        kXmlHeader.m_dwOffset_RootNode = kInOutFile_.AppendString("utf-8");
        assert(kXmlHeader.m_dwOffset_RootNode != 0);
        kXmlHeader.m_dwOffset_Standalone = kInOutFile_.AppendString("yes");
        kXmlHeader.m_dwOffset_RootNode = 0;

        PUGIXML_NAMESPACE::xml_node xmlRoot = xmlInDocument_.document_element();
        if (xmlRoot)
        {
            kXmlHeader.m_dwOffset_RootNode = kInOutFile_.AppendSpace(sizeof(KXmlNode));
            bool bRet = _WriteKmlNode(kInOutFile_, xmlRoot, kXmlHeader.m_dwOffset_RootNode);
            assert(bRet);
            if (bRet == false)
                return false;
        }
        //if (kInOutFile_.GetSize() <= 65536)
        //{
        //    kInOutFile_.EnlargeToSize(65536 + sizeof(uint32_t));
        //}

        bool bRet = kInOutFile_.CopyData(dwHeaderOffset, sizeof(kXmlHeader), &kXmlHeader);
        return bRet;
    }
}

CCL_NAMESPACE_END