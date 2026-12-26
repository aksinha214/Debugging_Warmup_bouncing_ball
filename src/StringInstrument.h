#pragma once

#include <vector>

// A compact version of the same Karplus-Strong string used by Tone Matrix
// Studio. One instance is assigned to each ball; a wall impact plucks it.
class StringInstrument
{
public:
    StringInstrument(double frequencyHz, int sampleRate);

    void pluck();
    void silence();
    double nextSample();

    int length() const { return static_cast<int>(m_waveform.size()); }
    int cursor() const { return m_cursor; }
    double sampleAt(int index) const;

private:
    std::vector<double> m_waveform;
    int m_cursor = 0;
};

double collisionVoiceFrequency(double baseFrequencyHz, int ballId);
