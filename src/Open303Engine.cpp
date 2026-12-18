// Builds the Open303 synthesis code (Robin Schmidt, MIT licence) as one unit.
//
// tools/build.py compiles only the .cpp files directly inside src/, so this file
// pulls in the .cpp files of src/open303. They are the files of Open303's
// Source/DSPCode folder. The only change is the note list in rosic_Open303.h
// (see README.md). fft4g.c (Takuya Ooura) is included by
// rosic_FourierTransformerRadix2.cpp.

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wsign-compare"
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif

#include "open303/GlobalFunctions.cpp"
#include "open303/rosic_AcidPattern.cpp"
#include "open303/rosic_AcidSequencer.cpp"
#include "open303/rosic_AnalogEnvelope.cpp"
#include "open303/rosic_BiquadFilter.cpp"
#include "open303/rosic_BlendOscillator.cpp"
#include "open303/rosic_Complex.cpp"
#include "open303/rosic_DecayEnvelope.cpp"
#include "open303/rosic_EllipticQuarterBandFilter.cpp"
#include "open303/rosic_FourierTransformerRadix2.cpp"
#include "open303/rosic_FunctionTemplates.cpp"
#include "open303/rosic_LeakyIntegrator.cpp"
#include "open303/rosic_MidiNoteEvent.cpp"
#include "open303/rosic_MipMappedWaveTable.cpp"
#include "open303/rosic_NumberManipulations.cpp"
#include "open303/rosic_OnePoleFilter.cpp"
#include "open303/rosic_Open303.cpp"
#include "open303/rosic_RealFunctions.cpp"
#include "open303/rosic_TeeBeeFilter.cpp"
