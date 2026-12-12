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
#include "XRPointerTypes.h"

class IDrawableModule;

namespace BespokeXR
{
   //--- implemented by the shell (the sources in BESPOKE_EXTRA_SOURCE_DIR) ---
   //called once on the message thread when the app starts. the shell starts its render thread here (and can ask for
   //permissions). nothing is initialised yet: the shell creates its GL context, then calls InitGraphics()
   void ShellStart();
   //called on the message thread when bespoke is shutting down. blocks until the shell's threads have stopped (they
   //call ShutdownGraphics() before they end)
   void ShellStop();

   //--- implemented by bespoke ---
   //render thread, with the shell's GLES context current: creates the nanovg contexts, loads fonts, etc (the GL part
   //of what the JUCE GL window does in initialise()), and marks the calling thread as the render thread. then it
   //queues the engine's setup (ModularSynth::Setup, the audio device) on the message thread, in the order the window
   //version has it: modules size themselves with the fonts. the layout loads after that. false if nanovg couldn't be created
   bool InitGraphics();
   //render thread, with the context still current: frees the nanovg contexts
   void ShutdownGraphics();
   //the engine's setup (audio device included) is done. the layout loads a little later, see IsLayoutReady()
   bool IsEngineReady();
   //the layout is loaded (patch modules exist), and no state load is in progress
   bool IsLayoutReady();

   struct ModuleInfo
   {
      IDrawableModule* mModule{ nullptr }; //an identity for the frame cache. only dereference while holding the render lock
      std::string mName;
      ofRectangle mRect; //canvas rect of what DrawModuleIsolated draws, including the title bar and a margin around it
      bool mIsModal{ false }; //a modal or popup (dropdown list, ...): the shell shows it in front of the other panels. they come first in the list
   };

   struct CableInfo
   {
      ofVec2f mStart; //canvas coordinates
      ofVec2f mEnd;
      ofColor mColor;
      int mType{ 0 }; //ConnectionType
      const void* mId{ nullptr }; //identity of the cable
      bool mDragging{ false }; //held by the pointer: mEnd is the pointer (canvas coordinates), the cable has no target yet
   };

   //--- pointer input. implemented by bespoke (XRInput.cpp) ---
   //any thread, never blocks: queues the event, which is handled on the JUCE message thread, the thread that gets
   //mouse events in the window build. Move/Down/Drag/Up end up in ModularSynth::MouseMoved/Pressed/Dragged/Released
   //(button 1, the main mouse source), the Value* ones set a slider without any mouse event
   void InjectPointer(const PointerEvent& event);
   //what is at a canvas point. takes the render lock without waiting: false if it isn't free (a state load or a draw
   //is in progress, ask again next frame)
   bool HitTest(float x, float y, HitInfo& out);

   //--- the shell's fixed panels and menus (docs/DESIGN.md, phase 5). implemented by bespoke (XRInput.cpp) ---
   //none of these block: what changes the engine is queued to the JUCE message thread (holding the render lock where
   //bespoke's own mouse handling would), so any thread may call them

   //module categories (bespoke's own: instruments, note effects, ...) that have something to spawn, in the order of its menus
   struct CategoryInfo
   {
      int mId{ 0 }; //ModuleCategory
      std::string mName;
      int mCount{ 0 };
   };
   void GetModuleCategories(std::vector<CategoryInfo>& out);
   struct SpawnableInfo
   {
      std::string mLabel; //the module type, or the effect's name
      std::string mDecorator; //"[effectchain]" for the effects at the end of the audio category
   };
   //what the category offers, sorted like bespoke's menus
   void GetCategoryModules(int categoryId, std::vector<SpawnableInfo>& out);
   //creates the module (bespoke's SpawnModuleOnTheFly) centred on a canvas point. asynchronous: the module appears a moment later
   void SpawnModule(int categoryId, const SpawnableInfo& module, float canvasX, float canvasY);

   //the engine's audio pause (what shift+P does): the audio callback outputs silence and the transport stands still
   bool IsAudioPaused();
   void SetAudioPaused(bool paused);

   //save: overwrites the current patch's file, or writes savestate/xr_<date>.bsk in the data folder if there is none
   void SaveCurrent();
   struct SaveFileInfo
   {
      std::string mName; //file name without the extension
      std::string mPath;
      long long mModifiedMs{ 0 };
   };
   //the .bsk files in the data folder's savestate folder, newest first
   void ListSaveStates(std::vector<SaveFileInfo>& out);
   //loads a state file (on the next message thread poll)
   void LoadSaveState(const std::string& path);
   //back to the initial layout, as the title bar's "new" does after its confirmation
   void NewPatch();

   //how the last save / load / new patch ended. mSerial counts them (0: nothing yet)
   struct OperationResult
   {
      int mSerial{ 0 };
      bool mOk{ true };
      std::string mText;
   };
   OperationResult GetLastResult();
   //counts layouts that were loaded (a state file, a new patch): when it changes, the shell centres the wall on the new patch
   int GetLayoutSerial();
}

#endif
