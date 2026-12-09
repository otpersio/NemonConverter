#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include "Analyzer.h"

struct JobResult
{
    bool ok = false;
    juce::File file;
    double bpm = 0.0;
    juce::String key;      // "A minor"
    juce::String camelot;  // "8A"
};

struct Snapshot
{
    bool busy = false;
    float progress = 0.f;
    juce::String status { "Pega un link de YouTube" };
    JobResult last;
};

class Downloader : private juce::Thread
{
public:
    Downloader() : juce::Thread ("NemonConverter worker") {}
    ~Downloader() override { stopThread (8000); }

    static juce::File toolsDir()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("NemonConverter").getChildFile ("tools");
    }

    static juce::File outputDir()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NemonConverter");
    }

    void start (const juce::String& newUrl)
    {
        if (isThreadRunning()) return;
        if (! newUrl.startsWithIgnoreCase ("http")) { setStatus (0.f, "El link no es valido", false); return; }
        { const juce::ScopedLock sl (lock); url = newUrl; snap.busy = true; snap.progress = 0.f; snap.status = "Iniciando..."; }
        startThread();
    }

    Snapshot getSnapshot() const { const juce::ScopedLock sl (lock); return snap; }

private:
    mutable juce::CriticalSection lock;
    Snapshot snap;
    juce::String url;

    void setStatus (float p, const juce::String& s, bool busy = true)
    {
        const juce::ScopedLock sl (lock);
        snap.progress = p; snap.status = s; snap.busy = busy;
    }

    void fail (const juce::String& msg) { setStatus (0.f, "Error: " + msg, false); }

    void run() override
    {
        const auto tools  = toolsDir();
        const auto ytdlp  = tools.getChildFile ("yt-dlp.exe");
        const auto ffmpeg = tools.getChildFile ("ffmpeg.exe");

        if (! ytdlp.existsAsFile() || ! ffmpeg.existsAsFile())
        {
            fail ("faltan yt-dlp.exe / ffmpeg.exe en " + tools.getFullPathName());
            return;
        }

        auto outDir = outputDir();
        outDir.createDirectory();

        juce::String link;
        { const juce::ScopedLock sl (lock); link = url; }

        juce::StringArray args {
            ytdlp.getFullPathName(),
            "--no-playlist", "-x", "--audio-format", "mp3", "--audio-quality", "0",
            "--ffmpeg-location", tools.getFullPathName(),
            "--restrict-filenames", "--newline", "--progress", "--no-warnings",
            "--print", "after_move:FILE::%(filepath)s",
            "-o", outDir.getChildFile ("%(title).100s.%(ext)s").getFullPathName(),
            link };

        juce::ChildProcess proc;
        if (! proc.start (args, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
        {
            fail ("no pude lanzar yt-dlp");
            return;
        }

        juce::String buffer, filePath, lastError;
        char chunk[2048];

        while (! threadShouldExit())
        {
            const int n = proc.readProcessOutput (chunk, (int) sizeof (chunk));
            if (n <= 0) break;
            buffer += juce::String::fromUTF8 (chunk, n);

            int nl;
            while ((nl = buffer.indexOfAnyOf ("\r\n")) >= 0)
            {
                auto line = buffer.substring (0, nl).trim();
                buffer = buffer.substring (nl + 1);

                if (line.startsWith ("FILE::"))
                    filePath = line.fromFirstOccurrenceOf ("FILE::", false, false).trim();
                else if (line.startsWith ("ERROR"))
                    lastError = line;
                else if (line.contains ("[download]") && line.contains ("%"))
                {
                    const float pct = line.fromFirstOccurrenceOf ("]", false, false)
                                          .trim().upToFirstOccurrenceOf ("%", false, false).getFloatValue();
                    setStatus (pct / 100.f * 0.7f, "Descargando... " + juce::String ((int) pct) + "%");
                }
                else if (line.contains ("[ExtractAudio]"))
                    setStatus (0.72f, "Convirtiendo a MP3...");
            }
        }

        if (threadShouldExit()) { proc.kill(); return; }

        proc.waitForProcessToFinish (5000);
        juce::File mp3 (filePath);
        if (filePath.isEmpty() || ! mp3.existsAsFile())
        {
            fail (lastError.isNotEmpty() ? lastError : "no se genero el archivo");
            return;
        }

        setStatus (0.8f, "Analizando BPM y key...");
        analyseAndFinish (mp3, ffmpeg);
    }

    void analyseAndFinish (const juce::File& mp3, const juce::File& ffmpeg)
    {
        auto wav = juce::File::getSpecialLocation (juce::File::tempDirectory)
                       .getNonexistentChildFile ("yt2drag_tmp", ".wav", false);

        juce::ChildProcess ff;
        if (! ff.start ({ ffmpeg.getFullPathName(), "-y", "-loglevel", "quiet", "-i", mp3.getFullPathName(),
                          "-t", "180", "-ac", "1", "-ar", "22050", wav.getFullPathName() }, 0)
            || ! ff.waitForProcessToFinish (90000) || ! wav.existsAsFile())
        {
            fail ("no pude decodificar el audio para analizarlo");
            return;
        }

        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (wav));
        if (reader == nullptr) { wav.deleteFile(); fail ("no pude leer el WAV temporal"); return; }

        juce::AudioBuffer<float> audio (1, (int) reader->lengthInSamples);
        reader->read (&audio, 0, (int) reader->lengthInSamples, 0, true, false);
        const double sr = reader->sampleRate;
        reader.reset();
        wav.deleteFile();

        const double bpm = Analyzer::estimateBpm (audio.getReadPointer (0), audio.getNumSamples(), sr);
        const auto key   = Analyzer::estimateKey (audio.getReadPointer (0), audio.getNumSamples(), sr);

        const auto nice = mp3.getFileNameWithoutExtension().replaceCharacter ('_', ' ').trim();
        auto target = mp3.getParentDirectory().getNonexistentChildFile (
            nice + " [" + Analyzer::keyName (key, true) + " " + juce::String (juce::roundToInt (bpm)) + "BPM]",
            ".mp3", false);
        mp3.moveFileTo (target);

        JobResult r;
        r.ok = true; r.file = target; r.bpm = bpm;
        r.key = Analyzer::keyName (key, false);
        r.camelot = Analyzer::camelot (key);

        const juce::ScopedLock sl (lock);
        snap.last = r; snap.busy = false; snap.progress = 1.f; snap.status = "Listo - arrastralo a la Playlist";
    }
};
