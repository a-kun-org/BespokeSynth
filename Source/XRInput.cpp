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
}

#endif
