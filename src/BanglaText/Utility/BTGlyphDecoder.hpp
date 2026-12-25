/*
 * Author: Mamunul Mazid
 * License: The MIT License (MIT)
 * Copyright (c) 2024 Mamunul Mazid
 */

#ifndef GlyphDecoder2_hpp
#define GlyphDecoder2_hpp

#include <stdio.h>
#include <string>
#include <vector>
#include <initializer_list>

#include "BanglaTextUtility.hpp"

// using namespace std;

// ARVIS: bounds-safe index array. The original code reads indexArray[i - 1] / [i + 1] past the ends for
// some letter sequences (heap over-read). Out-of-range reads now return a value that matches nothing.
struct BTVec : public std::vector<int16_t>
{
    BTVec() {}
    BTVec(const std::vector<int16_t> &v) : std::vector<int16_t>(v) {}
    BTVec(std::initializer_list<int16_t> l) : std::vector<int16_t>(l) {}
    int16_t &operator[](int idx)
    {
        static int16_t dummy;
        if (idx < 0 || idx >= (int)size()) { dummy = -32000; return dummy; }
        return std::vector<int16_t>::operator[](idx);
    }
    const int16_t &operator[](int idx) const
    {
        static int16_t dummy;
        if (idx < 0 || idx >= (int)size()) { dummy = -32000; return dummy; }
        return std::vector<int16_t>::operator[](idx);
    }
};

class BTGlyphDecoder {
private:
    BTAbstractUtility *helper;

    BTVec matchIIVowelGlyph(BTVec indexArray);
    BTVec matchRiVowelGlyph(BTVec indexArray);
    BTVec matchUUVowelGlyph(BTVec indexArray);
    BTVec matchUVowelGlyph(BTVec indexArray);
    BTVec matchFota(BTVec indexArray);
    BTVec rearrangeUKar(BTVec indexArray);
    BTVec rearrangeRef(BTVec indexArray);
    BTVec rearrangeKar(BTVec indexArray);
    BTVec matchRef(BTVec indexArray);
    BTVec rearrangeTwoVowel(BTVec indexArray);
    BTVec matchJaFola(BTVec indexArray);
    BTVec matchTrippleConsonantGlyph(BTVec indexArray);
    BTVec matchTwoConsonantGlyph(BTVec indexArray);
    BTVec matchBaFolaGlyph(BTVec indexArray);
    BTVec matchRaFolaGlyph(BTVec indexArray);
    BTVec mergeConjuctAndBaFola(BTVec indexArray);
    BTVec matchConjuctAKhandGlyph(BTVec indexArray);
    BTVec mergeConjuctAndRaFola(BTVec indexArray);
    BTVec matchTwoConsonantWithRaFolaGlyph(BTVec indexArray);
    BTVec matchTwoConsonantWithBaFolaGlyph(BTVec indexArray);

    BTVec convertUnicodeToIndex(BTVec unicodeArray);
    int16_t getIndexOfJaFola();
    int16_t getIndexOfRaFola();
    int16_t getIndexOfBaFola();
    int16_t getIndexOfRef();
    bool checkMarkIndex(int16_t index);

    int16_t findConjuctGlyphIndexFrom3Components(BTVec indexArray, std::string featureTag);
    int16_t findConjuctGlyphIndexFrom2Components(BTVec indexArray, std::string featureTag);

public:
    BTGlyphDecoder(BTAbstractUtility * helper);
    BTVec getGlyphIndexArrayFromText(std::string text);
};

#endif /* GlyphDecoder2_hpp */
