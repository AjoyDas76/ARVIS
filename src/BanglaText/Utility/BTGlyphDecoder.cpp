/*
 * Author: Mamunul Mazid
 * License: The MIT License (MIT)
 * Copyright (c) 2024 Mamunul Mazid
 */

#include "BTGlyphDecoder.hpp"

BTGlyphDecoder::BTGlyphDecoder(BTAbstractUtility *helper) : helper(helper)
{
}

int16_t BTGlyphDecoder::findConjuctGlyphIndexFrom3Components(BTVec indexArray, std::string featureTag)
{
    int16_t index = -1;

    std::string component1st = std::to_string(indexArray[0]);
    std::string component2nd = std::to_string(indexArray[1]);
    std::string component3rd = std::to_string(indexArray[2]);

    std::string key = component1st + "," + component2nd + "," + component3rd;
    index = helper->findConjunct(key, featureTag);
    return index;
}

int16_t BTGlyphDecoder::findConjuctGlyphIndexFrom2Components(BTVec indexArray, std::string featureTag)
{
    int16_t index = -1;

    std::string component1st = std::to_string(indexArray[0]);
    std::string component2nd = std::to_string(indexArray[1]);

    std::string key = component1st + "," + component2nd;
    index = helper->findConjunct(key, featureTag);

    return index;
}

BTVec BTGlyphDecoder::getGlyphIndexArrayFromText(std::string text)
{
    BTVec unicodeArray = helper->decodeStringToUnicode(text);
    BTVec indexArray = convertUnicodeToIndex(unicodeArray);
    indexArray = matchFota(indexArray);
    indexArray = matchJaFola(indexArray);
    indexArray = matchRef(indexArray);
    indexArray = matchBaFolaGlyph(indexArray);
    indexArray = matchRaFolaGlyph(indexArray);
    indexArray = matchConjuctAKhandGlyph(indexArray);
    indexArray = matchTrippleConsonantGlyph(indexArray);
    indexArray = matchTwoConsonantWithRaFolaGlyph(indexArray);
    indexArray = matchTwoConsonantWithBaFolaGlyph(indexArray);
    indexArray = matchTwoConsonantGlyph(indexArray);
    indexArray = mergeConjuctAndBaFola(indexArray);
    indexArray = mergeConjuctAndRaFola(indexArray);
    indexArray = rearrangeKar(indexArray);
    indexArray = rearrangeTwoVowel(indexArray);
    indexArray = matchUVowelGlyph(indexArray);
    indexArray = matchUUVowelGlyph(indexArray);
    indexArray = matchRiVowelGlyph(indexArray);
    indexArray = matchIIVowelGlyph(indexArray);
    indexArray = rearrangeRef(indexArray);
    indexArray = rearrangeUKar(indexArray);

    return indexArray;
}

int16_t BTGlyphDecoder::getIndexOfJaFola()
{
    BTVec glyphArray = {helper->getGlyphIndexOfUnicode(Virama), helper->getGlyphIndexOfUnicode(Ja)};
    std::string featureTag = "pstf";
    int16_t index = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

    return index; // 150;//u09CD_u09AF
}

int16_t BTGlyphDecoder::getIndexOfRaFola()
{
    BTVec glyphArray = {helper->getGlyphIndexOfUnicode(Virama), helper->getGlyphIndexOfUnicode(RaMiddle)};
    std::string featureTag = "blwf";
    int16_t index = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

    return index; // 436; //u09F0_u09CD
}

int16_t BTGlyphDecoder::getIndexOfBaFola()
{
    BTVec glyphArray = {helper->getGlyphIndexOfUnicode(Virama), helper->getGlyphIndexOfUnicode(Ba)};
    std::string featureTag = "blwf";
    int16_t index = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

    return index; // 467; //u09AC_u09CD
}

int16_t BTGlyphDecoder::getIndexOfRef()
{
    BTVec glyphArray = {helper->getGlyphIndexOfUnicode(Ra), helper->getGlyphIndexOfUnicode(Virama)};
    std::string featureTag = "rphf";
    int16_t index = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

    return index; // 435;//u09B0_u09CD
}

BTVec BTGlyphDecoder::matchRaFolaGlyph(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i - 1] == helper->getGlyphIndexOfUnicode(Virama) &&
            indexArray[i] == helper->getGlyphIndexOfUnicode(Ra))
        {
            int index = getIndexOfRaFola(); 
            indexArray[i - 1] = index;
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

BTVec BTGlyphDecoder::matchBaFolaGlyph(BTVec indexArray)
{
    int8_t i = 0;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(Ba) &&
            indexArray[i - 1] == helper->getGlyphIndexOfUnicode(Virama))
        {
            int16_t index = getIndexOfBaFola();
            indexArray[i - 1] = index;
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

BTVec BTGlyphDecoder::mergeConjuctAndBaFola(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == getIndexOfBaFola())
        {
            BTVec glyphArray = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "blws";
            int16_t index1 = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

            if (index1 == -1)
                return indexArray;

            indexArray[i - 1] = index1;
            indexArray.erase(indexArray.begin() + i);
        }

        i++;
    }

    return indexArray;
}

BTVec BTGlyphDecoder::mergeConjuctAndRaFola(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == getIndexOfRaFola())
        {
            BTVec glyphArray = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "blws";
            int16_t index1 = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);
            if (index1 == -1)
                return indexArray;
            indexArray[i - 1] = index1;
            indexArray.erase(indexArray.begin() + i);
        }

        i++;
    }

    return indexArray;
}

BTVec BTGlyphDecoder::matchConjuctAKhandGlyph(BTVec indexArray)
{
    std::string featureTag = "akhn";
    int8_t i = 0;
    while (i < (int8_t)(indexArray.size() - 2))
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(Ka) &&
            indexArray[i + 1] == helper->getGlyphIndexOfUnicode(Virama) &&
            indexArray[i + 2] == helper->getGlyphIndexOfUnicode(MurdhannoSha))
        {
            BTVec glyphArray3 = {indexArray[i], indexArray[i + 1], indexArray[i + 2]};
            int16_t index2 = findConjuctGlyphIndexFrom3Components(glyphArray3, featureTag);
            indexArray[i] = index2;
            indexArray.erase(indexArray.begin() + i + 1);
            indexArray.erase(indexArray.begin() + i + 1);
        }

        if (indexArray[i] == helper->getGlyphIndexOfUnicode(BorgioJa) &&
            indexArray[i + 1] == helper->getGlyphIndexOfUnicode(Virama) &&
            indexArray[i + 2] == helper->getGlyphIndexOfUnicode(Nya))
        {
            BTVec glyphArray3 = {indexArray[i], indexArray[i + 1], indexArray[i + 2]};
            int16_t index2 = findConjuctGlyphIndexFrom3Components(glyphArray3, featureTag);
            indexArray[i] = index2;
            indexArray.erase(indexArray.begin() + i + 1);
            indexArray.erase(indexArray.begin() + i + 1);
        }

        i++;
    }
    return indexArray;
}

BTVec BTGlyphDecoder::matchTwoConsonantWithBaFolaGlyph(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(Virama) && indexArray[i + 2] == getIndexOfBaFola())
        {
            BTVec glyphArray = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "half";
            int16_t index1 = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);
            BTVec glyphArray2 = {indexArray[i + 1], indexArray[i + 2]};
            std::string featureTag2 = "vatu";
            int16_t index2 = findConjuctGlyphIndexFrom2Components(glyphArray2, featureTag2);

            BTVec glyphArray3 = {index1, index2};
            std::string featureTag3 = "pres";
            int16_t index3 = findConjuctGlyphIndexFrom2Components(glyphArray3, featureTag3);

            if (index3 <= 0)
            {
                i++;
                continue;
            }

            indexArray[i - 1] = index3;
            indexArray.erase(indexArray.begin() + i);
            indexArray.erase(indexArray.begin() + i);
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }

    return indexArray;
}

BTVec BTGlyphDecoder::matchTwoConsonantWithRaFolaGlyph(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(Virama) && indexArray[i + 2] == getIndexOfRaFola())
        {
            BTVec glyphArray = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "half";
            int16_t index1 = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);
            BTVec glyphArray2 = {indexArray[i + 1], indexArray[i + 2]};
            std::string featureTag2 = "vatu";
            int16_t index2 = findConjuctGlyphIndexFrom2Components(glyphArray2, featureTag2);

            BTVec glyphArray3 = {index1, index2};
            std::string featureTag3 = "pres";
            int16_t index3 = findConjuctGlyphIndexFrom2Components(glyphArray3, featureTag3);

            if (index3 <= 0)
            {
                i++;
                continue;
            }

            indexArray[i - 1] = index3;
            indexArray.erase(indexArray.begin() + i);
            indexArray.erase(indexArray.begin() + i);
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }

    return indexArray;
}

BTVec BTGlyphDecoder::matchTwoConsonantGlyph(BTVec indexArray)
{
    // u0995_u09CD_u09B7

    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(Virama))
        {
            BTVec glyphArray = {indexArray[i - 1], helper->getGlyphIndexOfUnicode(Virama)};
            std::string featureTag = "half";
            int16_t index1 = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

            BTVec glyphArray2 = {index1, indexArray[i + 1]};
            featureTag = "pres";
            int16_t index2 = findConjuctGlyphIndexFrom2Components(glyphArray2, featureTag);

            if (index2 <= 0)
            {
                BTVec glyphArray3 = {indexArray[i - 1], indexArray[i], indexArray[i + 1]};
                index2 = findConjuctGlyphIndexFrom3Components(glyphArray3, featureTag);

                if (index2 <= 0)
                {
                    i++;
                    continue;
                }
            }

            indexArray[i - 1] = index2;
            indexArray.erase(indexArray.begin() + i);
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

// akhn

BTVec BTGlyphDecoder::matchTrippleConsonantGlyph(BTVec indexArray)
{
    int8_t i = 1;
    while (i < (int8_t)(indexArray.size() - 2))
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(Virama) &&
            indexArray[i + 2] == helper->getGlyphIndexOfUnicode(Virama))
        {
            BTVec glyphArray = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "half";
            int16_t index1 = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);
            BTVec glyphArray2 = {indexArray[i + 1], indexArray[i + 2]};
            int16_t index2 = findConjuctGlyphIndexFrom2Components(glyphArray2, featureTag);
            BTVec glyphArray3 = {index1, index2, indexArray[i + 3]};
            int16_t index = findConjuctGlyphIndexFrom3Components(glyphArray3, featureTag);

            if (index <= 0)
            {
                i++;
                continue;
            }

            indexArray[i - 1] = index;
            indexArray.erase(indexArray.begin() + i);
            indexArray.erase(indexArray.begin() + i);
            indexArray.erase(indexArray.begin() + i);
            indexArray.erase(indexArray.begin() + i);
        }

        i++;
    }
    return indexArray;
}

BTVec BTGlyphDecoder::matchUVowelGlyph(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(UVowel) &&
            indexArray[i - 1] != helper->getGlyphIndexOfUnicode(Virama))
        {
            BTVec glyphArray = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "blws";
            int16_t index = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

            if (index <= 0)
            {
                i++;
                continue;
            }

            indexArray[i - 1] = index;
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

BTVec BTGlyphDecoder::matchUUVowelGlyph(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(UuVowel) &&
            indexArray[i - 1] != helper->getGlyphIndexOfUnicode(Virama))
        {
            BTVec glyphArray = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "blws";
            int16_t index = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

            if (index <= 0)
            {
                i++;
                continue;
            }

            indexArray[i - 1] = index;
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

BTVec BTGlyphDecoder::matchRiVowelGlyph(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(RVowel) &&
            indexArray[i - 1] != helper->getGlyphIndexOfUnicode(Virama))
        {
            BTVec glyphArray = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "blws";
            int16_t index = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

            if (index <= 0)
            {
                i++;
                continue;
            }

            indexArray[i - 1] = index;
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

BTVec BTGlyphDecoder::matchIIVowelGlyph(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(IiVowel) &&
            indexArray[i - 1] != helper->getGlyphIndexOfUnicode(Virama))
        {
            BTVec glyphArray = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "psts";
            int16_t index = findConjuctGlyphIndexFrom2Components(glyphArray, featureTag);

            if (index <= 0)
            {
                i++;
                continue;
            }

            indexArray[i - 1] = index;
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

BTVec BTGlyphDecoder::matchJaFola(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i - 1] == helper->getGlyphIndexOfUnicode(Virama) &&
            indexArray[i] == helper->getGlyphIndexOfUnicode(Ja))
        {
            indexArray[i - 1] = getIndexOfJaFola();
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

BTVec BTGlyphDecoder::rearrangeTwoVowel(BTVec indexArray)
{
    int8_t i = 0;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(OKar))
        {
            indexArray[i] = helper->getGlyphIndexOfUnicode(AKar);

            if (indexArray[i - 1] == getIndexOfJaFola())
            {
                indexArray.insert(indexArray.begin() + i - 2, helper->getGlyphIndexOfUnicode(EKar));
            }
            else if (i - 1 >= 0)
            {
                indexArray.insert(indexArray.begin() + i - 1, helper->getGlyphIndexOfUnicode(EKar));
            }
            else
            {
                indexArray.insert(indexArray.begin(), helper->getGlyphIndexOfUnicode(EKar));
            }

            i++;
        }
        else if (indexArray[i] == helper->getGlyphIndexOfUnicode(OuKar))
        {
            indexArray[i] = helper->getGlyphIndexOfUnicode(AuKar);

            if (indexArray[i - 1] == getIndexOfJaFola())
            {
                indexArray.insert(indexArray.begin() + i - 2, helper->getGlyphIndexOfUnicode(EKar));
            }
            else if (i - 1 >= 0)
            {
                indexArray.insert(indexArray.begin() + i - 1, helper->getGlyphIndexOfUnicode(EKar));
            }
            else
            {
                indexArray.insert(indexArray.begin(), helper->getGlyphIndexOfUnicode(EKar));
            }

            i++;
        }

        i++;
    }
    return indexArray;
}

BTVec BTGlyphDecoder::matchRef(BTVec indexArray)
{
    // 9b0 9cd
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i - 1] == helper->getGlyphIndexOfUnicode(Ra) &&
            indexArray[i] == helper->getGlyphIndexOfUnicode(Virama))
        {
            int index = getIndexOfRef();
            indexArray[i - 1] = index;
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

BTVec BTGlyphDecoder::rearrangeKar(BTVec indexArray)
{
    // 9c7, 9c8, 9bf

    for (int8_t i = 0; i < (int8_t)indexArray.size(); i++)
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(EKar) ||
            indexArray[i] == helper->getGlyphIndexOfUnicode(OiKar) ||
            indexArray[i] == helper->getGlyphIndexOfUnicode(IKar))
        {
            if (i > 0 && indexArray[i - 1] == getIndexOfJaFola())
            {
                std::swap(indexArray[i], indexArray[i - 2]);
                std::swap(indexArray[i], indexArray[i - 1]);
            }
            else
            {
                std::swap(indexArray[i], indexArray[i - 1]);
            }
        }
    }

    return indexArray;
}

BTVec BTGlyphDecoder::rearrangeRef(BTVec indexArray)
{
    for (int8_t i = 0; i < (int8_t)indexArray.size(); i++)
    {
        if (indexArray[i] == getIndexOfRef())
        {
            std::swap(indexArray[i], indexArray[i + 1]);
            i++;

            if (indexArray[i - 1] == helper->getGlyphIndexOfUnicode(EKar) ||
                indexArray[i - 1] == helper->getGlyphIndexOfUnicode(IKar))
            {
                std::swap(indexArray[i], indexArray[i + 1]);
                i++;
            }
        }
    }

    return indexArray;
}

BTVec BTGlyphDecoder::rearrangeUKar(BTVec indexArray)
{
    for (int8_t i = 0; i < (int8_t)indexArray.size(); i++)
    {
        if ((indexArray[i] == helper->getGlyphIndexOfUnicode(UVowel) ||
             indexArray[i] == helper->getGlyphIndexOfUnicode(UuVowel) ||
             indexArray[i] == helper->getGlyphIndexOfUnicode(RVowel)) &&
            indexArray[i - 1] == getIndexOfJaFola())
        {
            std::swap(indexArray[i], indexArray[i - 1]);
        }
    }

    return indexArray;
}

BTVec BTGlyphDecoder::matchFota(BTVec indexArray)
{
    int8_t i = 1;

    while (i < (int8_t)indexArray.size())
    {
        if (indexArray[i] == helper->getGlyphIndexOfUnicode(Nukta))
        {
            //
            BTVec components = {indexArray[i - 1], indexArray[i]};
            std::string featureTag = "nukt";
            int16_t glyphindex = findConjuctGlyphIndexFrom2Components(components, featureTag);

            indexArray[i - 1] = glyphindex;
            indexArray.erase(indexArray.begin() + i);
        }
        else
        {
            i++;
        }
    }
    return indexArray;
}

BTVec BTGlyphDecoder::convertUnicodeToIndex(BTVec unicodeArray)
{
    BTVec indexArray;

    for (auto code : unicodeArray)
    {
        int index = helper->getGlyphIndexOfUnicode(code);
        indexArray.push_back(index);
    }

    return indexArray;
}
