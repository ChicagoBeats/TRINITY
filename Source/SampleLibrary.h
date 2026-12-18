#pragma once
#include <JuceHeader.h>
#include <map>

struct SampleData : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<SampleData>;
    juce::AudioBuffer<float> buf;
    double sr = 44100.0;
    int rootNote = 60;
    juce::String name;
};

struct SampleSlot
{
    juce::SpinLock lock;
    SampleData::Ptr data;
    SampleData::Ptr get()               { juce::SpinLock::ScopedLockType l(lock); return data; }
    void set(SampleData::Ptr p)         { juce::SpinLock::ScopedLockType l(lock); data = p; }
};

// Remembers the one-shot root folder between sessions (like Vital) and groups audio files by folder.
class SampleLibrary
{
public:
    SampleLibrary();
    void setRoot(const juce::File& f);
    juce::File getRoot() const { return root; }
    bool hasRoot() const { return root.isDirectory(); }
    void rescan();
    const std::map<juce::String, juce::Array<juce::File>>& getCategories() const { return cats; }
    static bool isAudio(const juce::File& f);
private:
    juce::File root;
    std::map<juce::String, juce::Array<juce::File>> cats;
    juce::ApplicationProperties props;
};
