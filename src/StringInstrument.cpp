#include "StringInstrument.h"

#include <cmath>
#include <stdexcept>

StringInstrument::StringInstrument(double frequencyHz, int sampleRate)
{
    if (frequencyHz <= 0.0 || sampleRate <= 0)
        throw std::invalid_argument("String frequency and sample rate must be positive.");

    const int sampleCount = static_cast<int>(sampleRate / frequencyHz);
    if (sampleCount <= 1)
        throw std::invalid_argument("The plucked-string buffer must contain at least two samples.");

    m_waveform.assign(static_cast<size_t>(sampleCount), 0.0);
}

void StringInstrument::pluck()
{
    const int midpoint = length() / 2;
    for (int i = 0; i < length(); ++i)
        m_waveform[static_cast<size_t>(i)] = (i < midpoint) ? +0.05 : -0.05;
    m_cursor = 0;
}

void StringInstrument::silence()
{
    for (double &sample : m_waveform) sample = 0.0;
    m_cursor = 0;
}

double StringInstrument::nextSample()
{
    const double result = m_waveform[static_cast<size_t>(m_cursor)];
    const int nextIndex = (m_cursor + 1) % length();
    const double currentValue = m_waveform[static_cast<size_t>(m_cursor)];
    const double nextValue = m_waveform[static_cast<size_t>(nextIndex)];

    // Same Karplus-Strong update: average adjacent samples and apply 0.995 decay.
    m_waveform[static_cast<size_t>(m_cursor)] = 0.995 * (currentValue + nextValue) / 2.0;
    m_cursor = nextIndex;
    return result;
}

double StringInstrument::sampleAt(int index) const
{
    if (index < 0 || index >= length()) throw std::out_of_range("Sample index out of range.");
    return m_waveform[static_cast<size_t>(index)];
}

double collisionVoiceFrequency(double baseFrequencyHz, int ballId)
{
    return baseFrequencyHz * std::pow(2.0, static_cast<double>(ballId) / 12.0);
}
