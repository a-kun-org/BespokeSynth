/**
    bespoke synth, a software modular synthesizer
    Copyright (C) 2026 Ryan Challinor (contact: awwbees@gmail.com)

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
**/
//
//  XRPointerTypes.h
//  Bespoke
//
//  The plain data types of the XR pointer input (see XRSeams.h). No dependencies, so the XR shell's host-side tests
//  can include this file on their own.
//

#pragma once

namespace BespokeXR
{
   //what the shell tells the engine about the pointer. canvas coordinates (px), the same ones the modules draw in
   struct PointerEvent
   {
      enum class Type
      {
         Move, //hovering: the cursor is at (mX, mY), nothing pressed
         Down, //left button pressed at (mX, mY)
         Drag, //moved while pressed
         Up, //left button released at (mX, mY)
         ValueBegin, //start dragging the value of the slider mControl (the pointer from HitInfo::mControl). no mouse events
         ValueSet, //set the slider mControl to the normalised value mValue (0..1, the slider's own scale: log, curves)
         ValueEnd,
      };
      Type mType{ Type::Move };
      float mX{ 0 };
      float mY{ 0 };
      const void* mControl{ nullptr };
      float mValue{ 0 };
   };

   //what is under a canvas point, as far as the shell needs to know to decide how a pinch there is handled
   struct HitInfo
   {
      enum class Kind
      {
         None, //empty canvas: the shell must not click here (it would pan or lasso)
         Module, //a module (title bar, body, a control that isn't a slider)
         Port, //a cable source (output jack) or its cable's plug
         CableEnd, //the plug end of a connected cable (grab it to move it)
         Slider, //a FloatSlider or IntSlider (knobs included): mControl is set, mNormalizedValue is its current value
         Modal, //a modal (dropdown list, popup) is open: everything is clickable, a click outside closes it
      };
      Kind mKind{ Kind::None };
      const void* mControl{ nullptr }; //Slider only: an identity, valid for ValueBegin/Set/End only
      float mNormalizedValue{ 0 }; //Slider only
      float mControlX{ 0 }; //Slider only: canvas center of the control
      float mControlY{ 0 };

      //whether a pinch here may become mouse events
      bool IsClickable() const { return mKind != Kind::None; }
   };
}
