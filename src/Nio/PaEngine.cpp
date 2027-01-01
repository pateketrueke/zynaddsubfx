/*
  ZynAddSubFX - a software synthesizer

  PaEngine.cpp - Audio output for PortAudio
  Copyright (C) 2002 Nasca Octavian Paul
  Author: Nasca Octavian Paul

  This program is free software; you can redistribute it and/or
  modify it under the terms of the GNU General Public License
  as published by the Free Software Foundation; either version 2
  of the License, or (at your option) any later version.
*/

#include "PaEngine.h"
#include <iostream>
using namespace std;

namespace zyn {

PaEngine::PaEngine(const SYNTH_T &synth, const string &device_)
    :AudioOut(synth), stream(NULL), device(device_)
{
    name = "PA";
}


PaEngine::~PaEngine()
{
    Stop();
}

PaDeviceIndex PaEngine::findDevice() const
{
    if(device.empty()) {
        const PaDeviceIndex index = Pa_GetDefaultOutputDevice();
        if(index == paNoDevice)
            cerr << "Error: No default output device." << endl;
        return index;
    }

    const PaDeviceIndex count = Pa_GetDeviceCount();
    for(PaDeviceIndex i = 0; i < count; ++i) {
        const PaDeviceInfo *info = Pa_GetDeviceInfo(i);
        if(info->maxOutputChannels >= 2 && device == info->name)
            return i;
    }

    cerr << "Error: No output device \"" << device << "\". Available:" << endl;
    for(PaDeviceIndex i = 0; i < count; ++i) {
        const PaDeviceInfo *info = Pa_GetDeviceInfo(i);
        if(info->maxOutputChannels >= 2)
            cerr << "  " << info->name << endl;
    }
    return paNoDevice;
}

bool PaEngine::Start()
{
    if(getAudioEn())
        return true;
    PaError error = Pa_Initialize();
    if(error != paNoError) {
        cerr << "Error: PortAudio: " << Pa_GetErrorText(error) << endl;
        return false;
    }

    PaStreamParameters outputParameters;
    outputParameters.device = findDevice();
    if(outputParameters.device == paNoDevice) {
        Pa_Terminate();
        return false;
    }
    outputParameters.channelCount     = 2; /* stereo output */
    outputParameters.sampleFormat     = paFloat32; /* 32 bit floating point output */
    outputParameters.suggestedLatency =
        Pa_GetDeviceInfo(outputParameters.device)->defaultLowOutputLatency;
    outputParameters.hostApiSpecificStreamInfo = NULL;


    error = Pa_OpenStream(&stream,
                          NULL,
                          &outputParameters,
                          synth.samplerate,
                          synth.buffersize,
                          0,
                          PAprocess,
                          (void *) this);
    if(error == paNoError) {
        error = Pa_StartStream(stream);
        if(error != paNoError)
            Pa_CloseStream(stream);
    }
    if(error != paNoError) {
        cerr << "Error: PortAudio: " << Pa_GetErrorText(error) << endl;
        stream = NULL;
        Pa_Terminate();
        return false;
    }
    return true;
}

bool PaEngine::setDevice(const string &wanted)
{
    if(wanted == device)
        return true;

    const string previous = device;
    device = wanted;
    if(!getAudioEn())
        return true;

    Stop();
    if(Start())
        return true;

    device = previous;
    Start();
    return false;
}

void PaEngine::setAudioEn(bool nval)
{
    if(nval)
        Start();
    else
        Stop();
}

bool PaEngine::getAudioEn() const
{
    return stream;
}

int PaEngine::PAprocess(const void *inputBuffer,
                        void *outputBuffer,
                        unsigned long framesPerBuffer,
                        const PaStreamCallbackTimeInfo *outTime,
                        PaStreamCallbackFlags flags,
                        void *userData)
{
    (void) inputBuffer;
    (void) outTime;
    (void) flags;
    return static_cast<PaEngine *>(userData)->process((float *) outputBuffer,
                                                      framesPerBuffer);
}

int PaEngine::process(float *out, unsigned long framesPerBuffer)
{
    const Stereo<float *> smp = getNext();
    for(unsigned i = 0; i < framesPerBuffer; ++i) {
        *out++ = smp.l[i];
        *out++ = smp.r[i];
    }

    return 0;
}

void PaEngine::Stop()
{
    if(!getAudioEn())
        return;
    Pa_StopStream(stream);
    Pa_CloseStream(stream);
    stream = NULL;
    Pa_Terminate();
}

}
