/*
  ZynAddSubFX - a software synthesizer

  PAaudiooutput.h - Audio output for PortAudio
  Copyright (C) 2002 Nasca Octavian Paul
  Author: Nasca Octavian Paul

  This program is free software; you can redistribute it and/or
  modify it under the terms of the GNU General Public License
  as published by the Free Software Foundation; either version 2
  of the License, or (at your option) any later version.
*/
#ifndef PA_ENGINE_H
#define PA_ENGINE_H

#include <string>
#include <portaudio.h>

#include "../globals.h"
#include "AudioOut.h"

namespace zyn {

class PaEngine:public AudioOut
{
    public:
        /**@param device_ see setDevice()*/
        PaEngine(const SYNTH_T &synth, const std::string &device_);
        ~PaEngine();

        bool Start();
        void Stop();

        void setAudioEn(bool nval);
        bool getAudioEn() const;

        const std::string &getDevice() const { return device; }
        /**Choose the output device. If audio is running, it moves there.
         * Not realtime safe.
         * @param wanted exact PortAudio name, or "" for the default device
         * @return false if the device could not be opened. The previous device
         *         is used again in this case.*/
        bool setDevice(const std::string &wanted);

    protected:
        static int PAprocess(const void *inputBuffer,
                             void *outputBuffer,
                             unsigned long framesPerBuffer,
                             const PaStreamCallbackTimeInfo *outTime,
                             PaStreamCallbackFlags flags,
                             void *userData);
        int process(float *out, unsigned long framesPerBuffer);
    private:
        /**Index of the chosen device, or paNoDevice*/
        PaDeviceIndex findDevice() const;

        PaStream *stream;
        /**Exact PortAudio name, empty for the default device*/
        std::string device;
};

void PAfinish();

}

#endif
