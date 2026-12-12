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
//  XRSeams.h
//  Bespoke
//
//  Hooks for an external XR shell (BESPOKE_XR=1, see CMakeLists.txt). There's no JUCE window or GL context in this
//  build: the shell owns an EGL/GLES context on its own render thread, and drives bespoke through the functions below.
//  Canvas coordinates (px, y down) are the same ones bespoke draws and clicks in, with gDrawScale = 1 and no offset.
//

#pragma once

#if BESPOKE_XR

#include <string>
#include <vector>
#include "OpenFrameworksPort.h"

class IDrawableModule;

namespace BespokeXR
{
   //--- implemented by the shell (the sources in BESPOKE_EXTRA_SOURCE_DIR) ---
   //called on the message thread once the engine is set up and the audio device is running. the shell starts its own
   //threads here. the layout is loaded later, once the shell has called InitGraphics()
   void ShellStart();
   //called on the message thread when bespoke is shutting down. blocks until the shell's threads have stopped
   void ShellStop();

   //--- implemented by bespoke ---
   //render thread, with the shell's GLES context current: creates the nanovg contexts, loads fonts, etc (the GL part of
   //what the JUCE GL window does in initialise()). also marks the calling thread as the render thread. returns false
   //if nanovg couldn't be created
   bool InitGraphics();
   //render thread, with the context still current: frees the nanovg contexts
   void ShutdownGraphics();
   //the layout is loaded (patch modules exist), and no state load is in progress
   bool IsLayoutReady();

   struct ModuleInfo
   {
      IDrawableModule* mModule{ nullptr }; //an identity for the frame cache. only dereference while holding the render lock
      std::string mName;
      ofRectangle mRect; //canvas rect of what DrawModuleIsolated draws, including the title bar and a margin around it
   };

   struct CableInfo
   {
      ofVec2f mStart; //canvas coordinates
      ofVec2f mEnd;
      ofColor mColor;
      int mType{ 0 }; //ConnectionType
      const void* mId{ nullptr }; //identity of the cable
   };
}

#endif
