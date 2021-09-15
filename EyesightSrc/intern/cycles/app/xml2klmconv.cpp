#include <stdio.h>
#include <stdlib.h>
#include "util/util_types.h"
#include "util/util_file_serializer.h"
#include "util/util_xml.h"

int main(int argc, const char **argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "Usage: xml2klmconv [input.xml] [output.klm]\n");
        return EXIT_FAILURE;
    }
 
    PUGIXML_NAMESPACE::xml_document doc;
    PUGIXML_NAMESPACE::xml_parse_result parse_result;
    parse_result = doc.load_file(argv[1]);
    if (!parse_result)
    {
        fprintf(stderr, "'%s' read error: %s\n", argv[1], parse_result.description());
        return EXIT_FAILURE;
    }
    ccl::KFileSerializer kFileSerializer;
    bool bRet = ccl::write_xml_doc_to_file_serializer(kFileSerializer, doc);
    if (bRet == false)
    {
        fprintf(stderr, "cannot convert '%s' to '%s'\n", argv[1], argv[2]);
        return EXIT_FAILURE;
    }
    bRet = kFileSerializer.SaveFile(argv[2]);
    if (bRet == false)
    {
        fprintf(stderr, "cannot write to '%s'", argv[2]);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}