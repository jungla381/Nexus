#pragma once
#include "Dsp.h"
namespace spectra {
struct PresetBand { int type; float freq,gain,q; };
struct Preset { const char* name; PresetBand b[4]; int count; };
constexpr Preset presets[]={
 {"Studio Vocal",{{lowCut,80,0,.7f},{bell,260,-2.5f,1.3f},{bell,3200,2,1.2f},{highShelf,11000,2,0.7f}},4},
 {"Vocal Cleanup",{{lowCut,100,0,.7f},{bell,280,-4,1.5f},{bell,800,-2,2}},3},
 {"Male Vocals",{{lowCut,65,0,.7f},{bell,180,-2,1},{bell,2800,2,1},{highShelf,10000,1.5f,.7f}},4},
 {"Female Vocals",{{lowCut,100,0,.7f},{bell,450,-2,1.5f},{bell,3500,1.8f,1},{highShelf,12000,2,.7f}},4},
 {"Modern Trap",{{lowCut,85,0,.7f},{bell,220,-3,1.2f},{bell,3800,3,1},{highShelf,10000,4,.7f}},4},
 {"UK Drill",{{lowCut,90,0,.7f},{bell,400,-3,1.2f},{bell,2400,2.5f,1},{highShelf,9000,2,.7f}},4},
 {"Reggaeton Lead",{{lowCut,100,0,.7f},{bell,240,-2,1},{bell,1800,2,1.2f},{highShelf,12000,3,.7f}},4},
 {"Pop Vocals",{{lowCut,80,0,.7f},{bell,300,-2,1.2f},{bell,3000,2.5f,1},{highShelf,14000,3,.7f}},4},
 {"Rock Vocals",{{lowCut,90,0,.7f},{bell,400,-2,1.2f},{bell,2000,3,1},{highShelf,10000,1,.7f}},4},
 {"Remove Mud",{{bell,280,-4,1.5f},{bell,500,-1.5f,2}},2},
 {"Remove Harshness",{{bell,3000,-2.5f,1.8f},{bell,4600,-2,2.5f}},2},
 {"Vocal Air",{{highShelf,12000,4,.7f}},1},
 {"Vocal Presence",{{bell,3000,3,1},{highShelf,8000,1,.7f}},2},
 {"Deep Voice",{{lowCut,55,0,.7f},{lowShelf,150,1.5f,.7f},{bell,350,-2,1.4f}},3},
 {"Bright Voice",{{lowCut,90,0,.7f},{bell,270,-2,1.1f},{highShelf,8000,4,.7f}},3},
 {"Smooth R&B",{{lowCut,70,0,.7f},{bell,310,-1.5f,1.5f},{bell,4000,-1.5f,2},{highShelf,13000,2,.7f}},4},
 {"Guitar Clean",{{lowCut,90,0,.7f},{bell,250,-2.5f,1.5f},{bell,3500,2,1.2f}},3},
 {"Acoustic Guitar",{{lowCut,100,0,.7f},{bell,180,-3,1.1f},{bell,2200,2,1.2f},{highShelf,11000,2,.7f}},4},
 {"808 EQ",{{lowCut,20,0,.7f},{bell,52,2,1.2f},{bell,280,-3,1.6f},{highCut,8500,0,.7f}},4},
 {"Kick Punch",{{bell,55,3,1.1f},{bell,350,-3,1.5f},{bell,3200,2,1.3f}},3},
 {"Snare Presence",{{bell,180,2,1.2f},{bell,600,-2.5f,1.6f},{bell,4400,3,1.1f}},3},
 {"Drum Bus",{{lowShelf,95,1.5f,.7f},{bell,450,-1.5f,1.1f},{highShelf,8000,1.5f,.7f}},3},
 {"Bass Control",{{lowCut,30,0,.7f},{bell,160,-3,1.5f},{bell,700,1.5f,1.2f}},3},
 {"Mastering Clean",{{lowCut,20,0,.7f},{bell,250,-0.75f,1},{highShelf,10000,0.75f,.7f}},3},
 {"Transparent Master",{{lowShelf,90,0.5f,.7f},{bell,300,-0.5f,1},{highShelf,12000,0.5f,.7f}},3}
};
}
