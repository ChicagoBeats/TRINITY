#include "SampleLibrary.h"
using namespace juce;

SampleLibrary::SampleLibrary()
{
    PropertiesFile::Options o;
    o.applicationName = "Trinity";
    o.filenameSuffix = ".settings";
    o.folderName = "Trinity";
    o.osxLibrarySubFolder = "Application Support";
    o.commonToAllUsers = false;
    props.setStorageParameters(o);
    auto saved = props.getUserSettings()->getValue("sampleRoot");
    if (saved.isNotEmpty()) { root = File(saved); rescan(); }
}

void SampleLibrary::setRoot(const File& f)
{
    root = f;
    if (auto* s = props.getUserSettings()) { s->setValue("sampleRoot", f.getFullPathName()); s->saveIfNeeded(); }
    rescan();
}

bool SampleLibrary::isAudio(const File& f)
{
    auto e = f.getFileExtension().toLowerCase();
    return e == ".wav" || e == ".aif" || e == ".aiff" || e == ".flac" || e == ".ogg" || e == ".mp3";
}

void SampleLibrary::rescan()
{
    cats.clear();
    if (!root.isDirectory()) return;
    Array<File> all;
    root.findChildFiles(all, File::findFiles, true);
    for (auto& f : all)
    {
        if (!isAudio(f) || f.isHidden() || f.getFileName().startsWith("._")) continue;
        auto parent = f.getParentDirectory();
        String cat = (parent == root) ? String("Root")
                   : parent.getRelativePathFrom(root).replace("\\", "/").replace("/", " / ");
        cats[cat].add(f);
    }
    for (auto& kv : cats)
        std::sort(kv.second.begin(), kv.second.end(), [](const File& a, const File& b) { return a.getFileName().compareNatural(b.getFileName()) < 0; });
}
