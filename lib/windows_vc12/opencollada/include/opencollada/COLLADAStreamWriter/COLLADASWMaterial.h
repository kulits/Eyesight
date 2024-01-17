/*
    Copyright (c) 2008-2009 NetAllied Systems GmbH

    This file is part of COLLADAStreamWriter.

    Licensed under the MIT Open Source License,
    for details please see LICENSE file or the website
    http://www.opensource.org/licenses/mit-license.php
*/
//{{ robobeg: 2018-06-15

#ifndef __COLLADASTREAMWRITER_MATERIAL_H__
#define __COLLADASTREAMWRITER_MATERIAL_H__

#include "COLLADASWPrerequisites.h"
#include "COLLADASWStreamWriter.h"
#include "COLLADASWExtraTechnique.h"

namespace COLLADASW
{

    /** A class that hold all information about an @a \<material\> element.*/
    class Material : public ElementWriter, public BaseExtraTechnique
    {

    private:

        // LibraryMaterials should be able to call the add() method.
        friend class LibraryMaterials;

        URI   mEffectURL;

        /** The id of the material.*/
        String mMaterialId;

        /** The name of the material.*/
        String mMaterialName;

    protected:

        /** Adds the material information. */
        void add() const;

    public:

        /**
        * Constructor
        * @param materialId The id of the material.
        * @param materialName The name of the material.
        */
        Material (
            StreamWriter* streamWriter,
            const URI &effectURL,
            const String& materialId = ElementWriter::EMPTY_STRING,
            const String& materialName = ElementWriter::EMPTY_STRING );

        /** Destructor */
        virtual ~Material()
        { }

        /** Returns a reference to the material id */
        const String& getMaterialId() const { return mMaterialId; }

        /** Returns a reference to the material name */
        const String& getMaterialName() const { return mMaterialName; }

        const URI&    getEffectURL() const { return mEffectURL;  }

    };

} //namespace COLLADASW

#endif //__COLLADASTREAMWRITER_MATERIAL_H__

//}} robobeg: 2018-06-15