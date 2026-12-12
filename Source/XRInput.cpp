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
//  XRInput.cpp
//  Bespoke
//
//  The pointer input of the XR shell (see XRSeams.h): a lock-free queue from the shell's render thread to the JUCE
//  message thread, where the window build gets its mouse events.
//

#include "ModularSynth.h"

#if BESPOKE_XR

#include <algorithm>
#include <atomic>
#include "XRSeams.h"
#include "juce_events/juce_events.h"

namespace
{
   const int kQueueSize = 512;
   BespokeXR::PointerEvent sQueue[kQueueSize];
   juce::AbstractFifo sFifo{ kQueueSize }; //one writer (the shell's thread), one reader (the message thread)
   std::atomic<bool> sDrainScheduled{ false };

   void Drain()
   {
      sDrainScheduled = false; //events that come in from here on schedule another drain
      for (;;)
      {
         int start1, size1, start2, size2;
         sFifo.prepareToRead(1, start1, size1, start2, size2);
         if (size1 + size2 == 0)
            return;
         BespokeXR::PointerEvent event = sQueue[size1 > 0 ? start1 : start2];
         sFifo.finishedRead(1);
         if (TheSynth != nullptr)
            TheSynth->XRHandlePointerEvent(event);
      }
   }
}

namespace BespokeXR
{
   void InjectPointer(const PointerEvent& event)
   {
      int start1, size1, start2, size2;
      sFifo.prepareToWrite(1, start1, size1, start2, size2);
      if (size1 + size2 == 0)
         return; //the message thread is stuck: moves are better dropped than the shell blocked
      sQueue[size1 > 0 ? start1 : start2] = event;
      sFifo.finishedWrite(1);

      if (!sDrainScheduled.exchange(true))
         juce::MessageManager::callAsync([]
                                         { Drain(); });
   }

   bool HitTest(float x, float y, HitInfo& out)
   {
      return TheSynth != nullptr && TheSynth->XRHitTest(x, y, out);
   }

   namespace
   {
      //the categories of bespoke's menus (TitleBar.cpp), in their order, with the names it shows
      struct CategoryName
      {
         ModuleCategory mCategory;
         const char* mName;
      };
      const CategoryName kCategories[] = {
         { kModuleCategory_Synth, "Synths" },
         { kModuleCategory_Instrument, "Instruments" },
         { kModuleCategory_Note, "Note effects" },
         { kModuleCategory_Audio, "Audio effects" },
         { kModuleCategory_Modulator, "Modulators" },
         { kModuleCategory_Pulse, "Pulse" },
         { kModuleCategory_Other, "Other" },
         { kModuleCategory_Processor, "Processors" },
      };
   }

   void GetModuleCategories(std::vector<CategoryInfo>& out)
   {
      out.clear();
      if (TheSynth == nullptr)
         return;
      for (const CategoryName& category : kCategories)
      {
         //the factory's list doesn't change after the engine is set up
         int count = (int)TheSynth->GetModuleFactory()->GetSpawnableModules(category.mCategory).size();
         if (count > 0)
            out.push_back({ (int)category.mCategory, category.mName, count });
      }
   }

   void GetCategoryModules(int categoryId, std::vector<SpawnableInfo>& out)
   {
      out.clear();
      if (TheSynth == nullptr)
         return;
      for (const ModuleFactory::Spawnable& spawnable : TheSynth->GetModuleFactory()->GetSpawnableModules((ModuleCategory)categoryId))
         out.push_back({ spawnable.mLabel, spawnable.mDecorator });
   }

   void SpawnModule(int categoryId, const SpawnableInfo& module, float canvasX, float canvasY)
   {
      juce::MessageManager::callAsync([categoryId, module, canvasX, canvasY]
                                      {
                                         if (TheSynth == nullptr)
                                            return;
                                         //the same list the shell chose from: find the entry again by its name
                                         for (const ModuleFactory::Spawnable& spawnable : TheSynth->GetModuleFactory()->GetSpawnableModules((ModuleCategory)categoryId))
                                         {
                                            if (spawnable.mLabel == module.mLabel && spawnable.mDecorator == module.mDecorator)
                                            {
                                               TheSynth->XRSpawnModule(spawnable, canvasX, canvasY);
                                               return;
                                            }
                                         }
                                      });
   }

   bool IsAudioPaused()
   {
      return TheSynth != nullptr && TheSynth->IsAudioPaused();
   }

   void SetAudioPaused(bool paused)
   {
      juce::MessageManager::callAsync([paused]
                                      {
                                         if (TheSynth != nullptr)
                                            TheSynth->XRSetAudioPaused(paused);
                                      });
   }

   void SaveCurrent()
   {
      juce::MessageManager::callAsync([]
                                      {
                                         if (TheSynth != nullptr)
                                            TheSynth->XRSaveCurrent();
                                      });
   }

   void ListSaveStates(std::vector<SaveFileInfo>& out)
   {
      out.clear();
      juce::Array<juce::File> files = juce::File(ofToDataPath("savestate")).findChildFiles(juce::File::findFiles, false, "*.bsk");
      for (const juce::File& file : files)
      {
         SaveFileInfo info;
         info.mName = file.getFileNameWithoutExtension().toStdString();
         info.mPath = file.getFullPathName().toStdString();
         info.mModifiedMs = file.getLastModificationTime().toMilliseconds();
         out.push_back(info);
      }
      std::sort(out.begin(), out.end(), [](const SaveFileInfo& a, const SaveFileInfo& b)
                { return a.mModifiedMs > b.mModifiedMs; });
   }

   void LoadSaveState(const std::string& path)
   {
      juce::MessageManager::callAsync([path]
                                      {
                                         if (TheSynth != nullptr)
                                            TheSynth->XRLoadFile(path);
                                      });
   }

   void NewPatch()
   {
      juce::MessageManager::callAsync([]
                                      {
                                         if (TheSynth != nullptr)
                                            TheSynth->XRNewPatch();
                                      });
   }

   OperationResult GetLastResult()
   {
      return TheSynth != nullptr ? TheSynth->XRGetResult() : OperationResult();
   }

   int GetLayoutSerial()
   {
      return TheSynth != nullptr ? TheSynth->XRGetLayoutSerial() : 0;
   }
}

#endif
