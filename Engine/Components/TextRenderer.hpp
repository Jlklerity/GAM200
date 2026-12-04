/**
 * @file  TextRenderer.hpp
 * @author Jeremy Lim
 * @brief TextRenderer component: what a TextObject says and on which layer it is drawn.
 */
#pragma once
#include "Renderer/Renderer2d/SortingLayer.hpp"
#include "Renderer/Text/Font.hpp"
#include <string>

// How a TextObject looks, like Unity's TextMeshPro component. It is plain data: it does not draw
// anything itself. The engine reads it each frame and sends one quad per character to Renderer2D.
//
// Where the text starts comes from the TextObject's Transform2D; how tall it is comes from fontSize.
class TextRenderer
{
public:
    FontPtr      font     = nullptr;          // the font to draw with; null = not drawn
    std::string  text;                        // what to show; empty = nothing drawn
    float        fontSize = 1.0f;             // height of one line in world units
    bool         visible  = true;             // false hides the text without removing it
    SortingLayer layer    = SortingLayer::Objects; // Objects by default 
};
