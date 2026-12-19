#pragma once
/* COMMUNITY: the players' presets from the Discord forum #presets, inside the plugin.
 *
 * The homepage builds one bank per instrument every night (homepage tools/community_presets.py): the uploaded files are
 * never passed on, only their knob values, written into brand-new presets; every bank is signed. Here a bank is only
 * used when its signature checks out against the key below, and a preset is only ever numbers for the knobs.
 *
 * A plugin gives:
 *   swtd::community::Preview preview;                 in the processor; processBlock: preview.process (buffer, midi)
 *                                                     at the start (its phrase notes go in with the host's) and
 *                                                     preview.mixDemo (buffer) at the end (another synth's clip)
 *   swtd::community::Config cfg;                      slug "FR4NKY", name, ext "fr4nky", accent, its preset folder,
 *                                                     audition (xml, name) -> loads a preset on trial (true when it took),
 *                                                     restore () -> the sound from before, keep () -> the trial stays,
 *                                                     share () -> the plugin's own SHARE (optional)
 *   swtd::community::Browser                          a Component over the whole editor (setBounds to the editor);
 *                                                     closing it calls onClose.
 * Network: Windows and Mac. On Linux builds without curl it says so and offers the homepage.
 * Kept: userAppData/swtdr34mz/Community (the last good banks, the hidden users).
 */
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <atomic>
#include <functional>
#include <vector>

namespace swtd::community {

inline const char *const BASE = "https://swtdr34mz-afk.github.io/presets/community/";
inline const char *const FORUM = "https://discord.com/channels/1575084208001523804/1581083936598138941";
/* RSA-2048 public key of the banks (e = 65537); the private half is only in the homepage's secrets */
inline const char *const KEY =
    "9d0eabefa3a02495677310bc1f3e9f52f086f2f7332337085090b31798f846e9ecd76abd018c3ee1f098a7376dd8423727264067eda204f2"
    "951484a42f759315b57e78acd384064c47c4f68eb570beb8ae99c293d29eca94c02c08426107bc0957a19a34aa0184a7665a54e3fee774b5"
    "04866bc0e2762b700364e4729f147ff95ed392f25a4f7d07dd22e53e9f81b8c28797f4bdb2b2526924e6e6618a45664cdbfd04cea922f035"
    "d4cfa6caeb5a5d3ad5b3d54d783936415ac85ed94836fe5f52395fcae27ebaabbf36c07cfdf5d231584eb329cc4a7c78d3c6a44e965fe3b7"
    "0dde18262e6d1b2f6fa11d8eb0cfba5eb4d0b158c661b9c3a05ff73e992e4267";
inline const juce::StringArray &cats()
{
    static const juce::StringArray c{"Pad", "Pluck", "Bass", "Lead", "Arp", "Keys", "FX", "Drone", "Drums"};
    return c;
}

/* ------------------------------------------------------------------------------------- SHA-256 and the key --- */
inline std::array<uint8_t, 32> sha256(const void *data, size_t len)
{
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
        0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
        0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
        0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
        0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
        0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::vector<uint8_t> m((const uint8_t *)data, (const uint8_t *)data + len);
    m.push_back(0x80);
    while (m.size() % 64 != 56)
        m.push_back(0);
    const uint64_t bits = (uint64_t)len * 8;
    for (int i = 7; i >= 0; i--)
        m.push_back((uint8_t)(bits >> (i * 8)));
    auto rr = [](uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    for (size_t o = 0; o < m.size(); o += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; i++)
            w[i] = (uint32_t)m[o + i * 4] << 24 | (uint32_t)m[o + i * 4 + 1] << 16 | (uint32_t)m[o + i * 4 + 2] << 8 | m[o + i * 4 + 3];
        for (int i = 16; i < 64; i++)
            w[i] = w[i - 16] + (rr(w[i - 15], 7) ^ rr(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 7] + (rr(w[i - 2], 17) ^ rr(w[i - 2], 19) ^ (w[i - 2] >> 10));
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], k = h[7];
        for (int i = 0; i < 64; i++) {
            const uint32_t t1 = k + (rr(e, 6) ^ rr(e, 11) ^ rr(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
            const uint32_t t2 = (rr(a, 2) ^ rr(a, 13) ^ rr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            k = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += k;
    }
    std::array<uint8_t, 32> out{};
    for (int i = 0; i < 32; i++)
        out[(size_t)i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
    return out;
}

/* true when sigHex is the bank's signature of data (RSA, PKCS#1 v1.5, SHA-256) */
inline bool verify(const juce::MemoryBlock &data, const juce::String &sigHex)
{
    juce::BigInteger n, s;
    n.parseString(KEY, 16);
    s.parseString(sigHex.trim(), 16);
    if (s.isZero() || s.compareAbsolute(n) >= 0)
        return false;
    s.exponentModulo(juce::BigInteger(65537), n);
    const int k = (n.getHighestBit() + 8) / 8;
    static const uint8_t info[] = {0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20};
    std::vector<uint8_t> em((size_t)k, 0xff);
    em[0] = 0;
    em[1] = 1;
    const auto h = sha256(data.getData(), data.getSize());
    const size_t t = sizeof(info) + 32;
    em[(size_t)k - t - 1] = 0;
    memcpy(em.data() + k - t, info, sizeof(info));
    memcpy(em.data() + k - 32, h.data(), 32);
    std::vector<uint8_t> le(em.rbegin(), em.rend());   /* (BigInteger reads little-endian) */
    juce::BigInteger want;
    want.loadFromMemoryBlock(juce::MemoryBlock(le.data(), le.size()));
    return s == want;
}

/* --------------------------------------------------------------------------------------------- the banks --- */
struct Preset {
    juce::String id, name, by, byId, desc, cat, xml, demo, link, time, slug;
    bool guessed = false;
    int likes = 0;
};
struct Synth {
    juce::String slug, name, ext, folder, page, thread;
    int count = 0;
};

inline juce::File home()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("swtdr34mz").getChildFile("Community");
}
/* "appdata:FR4NKY/Presets" -> the folder; installed() when its instrument's own folder is there */
inline juce::File folderOf(const juce::String &spec)
{
    auto where = spec.upToFirstOccurrenceOf(":", false, false), rel = spec.fromFirstOccurrenceOf(":", false, false);
    auto base = juce::File::getSpecialLocation(where == "docs" ? juce::File::userDocumentsDirectory : juce::File::userApplicationDataDirectory);
    return rel.isEmpty() || rel.contains("..") ? juce::File() : base.getChildFile(rel);
}
inline bool installed(const juce::String &spec)
{
    auto f = folderOf(spec);
    if (f == juce::File())
        return false;
    auto rel = spec.fromFirstOccurrenceOf(":", false, false);
    auto top = f;
    for (int i = rel.retainCharacters("/").length(); --i >= 0;)
        top = top.getParentDirectory();
    return top.isDirectory();
}
inline juce::File importedFile(const Synth &s, const Preset &p)
{
    auto n = juce::File::createLegalFileName(p.name + " - " + p.by);
    return folderOf(s.folder).getChildFile("Community").getChildFile(n + "." + s.ext);
}

/* the banks, fetched on a thread; the last good ones kept */
class Store : public juce::Thread, public juce::ChangeBroadcaster
{
public:
    Store() : juce::Thread("swtd community") {}
    ~Store() override { stopThread(4000); }
    void load(juce::StringArray slugs)
    {
        {
            const juce::ScopedLock l(lock);
            want = std::move(slugs);
        }
        if (!isThreadRunning())
            startThread();
        else
            notify();
    }
    std::vector<Synth> synths() const { const juce::ScopedLock l(lock); return list; }
    std::vector<Preset> presets() const { const juce::ScopedLock l(lock); return got; }
    juce::String status() const { const juce::ScopedLock l(lock); return message; }
    juce::String updated() const { const juce::ScopedLock l(lock); return when; }
    bool busy() const { return working.load(); }

    /* a signed file from the homepage (or the copy kept from last time); empty when neither checks out */
    static juce::MemoryBlock fetchSigned(const juce::String &name, bool &fromNet)
    {
        fromNet = false;
        auto keep = home().getChildFile(name);
        auto get = [](const juce::String &u, juce::MemoryBlock &mb) {
            auto s = juce::URL(u).createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                                        .withConnectionTimeoutMs(8000).withNumRedirectsToFollow(3));
            if (s == nullptr)
                return false;
            s->readIntoMemoryBlock(mb, 8 * 1024 * 1024);
            return mb.getSize() > 0;
        };
        juce::MemoryBlock data, sig;
        if (get(BASE + name + "?t=" + juce::String(juce::Time::currentTimeMillis() / 600000), data)
            && get(BASE + name + ".sig?t=" + juce::String(juce::Time::currentTimeMillis() / 600000), sig)
            && verify(data, sig.toString())) {
            home().createDirectory();
            keep.replaceWithData(data.getData(), data.getSize());
            keep.withFileExtension(keep.getFileExtension() + ".sig").replaceWithData(sig.getData(), sig.getSize());
            fromNet = true;
            return data;
        }
        juce::MemoryBlock old;
        auto oldSig = juce::File(keep.getFullPathName() + ".sig").loadFileAsString();
        if (keep.loadFileAsData(old) && verify(old, oldSig))
            return old;
        return {};
    }

private:
    void run() override
    {
        while (!threadShouldExit()) {
            juce::StringArray slugs;
            {
                const juce::ScopedLock l(lock);
                slugs.swapWith(want);
            }
            if (slugs.isEmpty()) {
                wait(-1);
                continue;
            }
            working = true;
            bool net = false, anyNet = false;
            std::vector<Synth> s;
            juce::String upd;
            auto idx = juce::JSON::parse(fetchSigned("index.json", net).toString());
            anyNet = net;
            if (auto *arr = idx["synths"].getArray())
                for (auto &v : *arr)
                    s.push_back({v["slug"].toString(), v["name"].toString(), v["ext"].toString(), v["folder"].toString(),
                                 v["page"].toString(), v["thread"].toString(), (int)v["count"]});
            upd = idx["updated"].toString();
            std::vector<Preset> ps;
            if (slugs.contains("*")) {
                slugs.clear();
                for (auto &x : s)
                    slugs.add(x.slug);
            }
            for (auto &slug : slugs) {
                if (threadShouldExit())
                    return;
                auto bank = juce::JSON::parse(fetchSigned(juce::File::createLegalFileName(slug) + ".json", net).toString());
                if (auto *arr = bank["presets"].getArray())
                    for (auto &v : *arr) {
                        Preset p;
                        p.id = v["id"]; p.name = v["name"]; p.by = v["by"]; p.byId = v["byId"]; p.desc = v["desc"];
                        p.cat = v["cat"]; p.xml = v["xml"]; p.demo = v["demo"]; p.link = v["link"]; p.time = v["time"];
                        p.guessed = (bool)v["guessed"]; p.likes = (int)v["likes"]; p.slug = slug;
                        if (p.name.isNotEmpty() && p.xml.isNotEmpty())
                            ps.push_back(p);
                    }
            }
            {
                const juce::ScopedLock l(lock);
                if (!s.empty())
                    list = s;
                got = ps;
                when = upd;
                message = s.empty() ? juce::String("Can't reach the preset list right now.")
#if JUCE_LINUX && !JUCE_USE_CURL
                                          + " (This Linux build has no web access: the presets are on the homepage too.)"
#endif
                                    : anyNet ? juce::String() : juce::String("Offline: the presets from last time.");
            }
            working = false;
            sendChangeMessage();
        }
    }
    juce::CriticalSection lock;
    juce::StringArray want;
    std::vector<Synth> list;
    std::vector<Preset> got;
    juce::String message, when;
    std::atomic<bool> working{false};
};

/* ------------------------------------------------------------------------------------- listening in the plugin --- */
/* The phrase a preset plays on trial (by its category), and another synth's demo clip. Lives in the processor. */
class Preview
{
public:
    void prepare(double sr) { rate = sr > 0 ? sr : 48000.0; }
    /* message thread */
    void playPhrase(const juce::String &cat)
    {
        phrase = phraseFor(cat);
        pos = 0.0;
        allOff = true;
        mode = PHRASE;
    }
    void playDemo(juce::AudioBuffer<float> &&clip, double clipRate)
    {
        {
            const juce::SpinLock::ScopedLockType l(demoLock);
            demo = std::move(clip);
            demoRate = clipRate;
        }
        pos = 0.0;
        mode = DEMO;
    }
    void stop()
    {
        if (mode.exchange(OFF) == PHRASE)
            allOff = true;
    }
    void seek(float f)
    {
        pos = juce::jlimit(0.0, 0.999, (double)f) * lengthSamples();
        allOff = mode.load() == PHRASE;
    }
    void setLoop(bool b) { loop = b; }
    bool looping() const { return loop; }
    bool playing() const { return mode.load() != OFF; }
    float position() const { const double L = lengthSamples(); return L > 0 ? (float)(pos.load() / L) : 0.0f; }
    /* the beats of the phrase (for the bar under the row): note starts 0..1 */
    std::vector<float> marks() const
    {
        std::vector<float> m;
        if (mode.load() == PHRASE)
            for (auto &n : phrase.notes)
                m.push_back((float)(n.beat / phrase.beats));
        return m;
    }

    /* audio thread: at the start of processBlock */
    void process(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
    {
        const int n = buffer.getNumSamples();
        if (allOff.exchange(false)) {
            midi.addEvent(juce::MidiMessage::allNotesOff(1), 0);
            for (int k = 0; k < 128; k++)
                if (held[(size_t)k]) {
                    midi.addEvent(juce::MidiMessage::noteOff(1, k), 0);
                    held[(size_t)k] = false;
                }
        }
        if (mode.load() != PHRASE)
            return;
        const double spb = rate * 60.0 / 100.0;   /* 100 BPM */
        double p = pos.load();
        const double L = phrase.beats * spb;
        for (int i = 0; i < n; i++, p += 1.0) {
            if (p >= L) {
                for (int k = 0; k < 128; k++)
                    if (held[(size_t)k]) {
                        midi.addEvent(juce::MidiMessage::noteOff(1, k), i);
                        held[(size_t)k] = false;
                    }
                if (!loop) {
                    mode = OFF;
                    pos = 0.0;
                    return;
                }
                p = 0.0;
            }
            for (auto &note : phrase.notes) {
                const double on = note.beat * spb, off = (note.beat + note.len) * spb;
                if (p >= on && p < on + 1.0) {
                    midi.addEvent(juce::MidiMessage::noteOn(1, note.key, (juce::uint8)note.vel), i);
                    held[(size_t)note.key] = true;
                } else if (p >= off && p < off + 1.0 && held[(size_t)note.key]) {
                    midi.addEvent(juce::MidiMessage::noteOff(1, note.key), i);
                    held[(size_t)note.key] = false;
                }
            }
        }
        pos = p;
    }
    /* audio thread: at the end of processBlock (a clip of another synth over the output) */
    void mixDemo(juce::AudioBuffer<float> &out)
    {
        if (mode.load() != DEMO)
            return;
        const juce::SpinLock::ScopedTryLockType l(demoLock);
        if (!l.isLocked() || demo.getNumSamples() == 0)
            return;
        const double step = demoRate / rate;
        double p = pos.load() * step;
        const int len = demo.getNumSamples();
        const float *src = demo.getReadPointer(0);
        for (int i = 0; i < out.getNumSamples(); i++) {
            if (p >= len - 1) {
                if (!loop) {
                    mode = OFF;
                    break;
                }
                p = 0.0;
            }
            const int a = (int)p;
            const float v = 0.8f * (src[a] + (float)(p - a) * (src[a + 1] - src[a]));
            for (int c = 0; c < out.getNumChannels(); c++)
                out.addSample(c, i, v);
            p += step;
        }
        pos = p / step;
    }

private:
    struct Note { double beat, len; int key, vel; };
    struct Phrase { double beats = 16; std::vector<Note> notes; };
    static Phrase phraseFor(const juce::String &cat)
    {
        Phrase ph;
        auto chord = [&](double b, double len, std::initializer_list<int> keys, int vel = 90) {
            for (int k : keys) ph.notes.push_back({b, len, k, vel});
        };
        if (cat == "Pad" || cat == "Arp" || cat == "Drone") {
            if (cat == "Drone")
                chord(0, 15.5, {45, 57}, 95);
            else {   /* Am9 - Fmaj7 - C - G (the synth's own arp runs over held chords) */
                chord(0, 3.8, {57, 60, 64, 67, 71});
                chord(4, 3.8, {53, 57, 60, 64});
                chord(8, 3.8, {55, 60, 64, 67});
                chord(12, 3.8, {55, 59, 62, 67});
            }
        } else if (cat == "Bass") {
            const int line[] = {33, 33, 45, 33, 36, 33, 43, 31, 29, 29, 41, 29, 31, 31, 43, 38};
            for (int i = 0; i < 16; i++)
                for (int h = 0; h < 2; h++)
                    ph.notes.push_back({i + h * 0.5, 0.35, line[i] + (h && i % 4 == 3 ? 12 : 0), h ? 80 : 110});
        } else if (cat == "Drums") {
            for (int i = 0; i < 32; i++) {
                const double b = i * 0.5;
                if (i % 4 == 0 || i == 27) ph.notes.push_back({b, 0.2, 36, 120});
                if (i % 8 == 4) ph.notes.push_back({b, 0.2, 38, 110});
                ph.notes.push_back({b, 0.1, i % 2 ? 42 : 42, i % 2 ? 70 : 95});
                if (i % 8 == 7) ph.notes.push_back({b, 0.2, 46, 80});
            }
        } else if (cat == "FX") {
            ph.beats = 8;
            ph.notes.push_back({0, 3.0, 60, 100});
            ph.notes.push_back({4, 2.0, 67, 90});
        } else {   /* Pluck, Lead, Keys, Other: a melody in A minor */
            const int mel[] = {69, 72, 76, 74, 72, 69, 67, 64, 65, 69, 72, 69, 67, 71, 74, 79};
            for (int i = 0; i < 16; i++)
                ph.notes.push_back({i * 1.0, cat == "Pluck" ? 0.3 : 0.85, mel[i], 100 - (i % 2) * 15});
            if (cat == "Keys") {
                chord(0, 7.5, {57, 60, 64});
                chord(8, 7.5, {53, 57, 60});
            }
        }
        return ph;
    }
    double lengthSamples() const
    {
        if (mode.load() == DEMO) {
            const double r = demoRate > 0 ? demoRate : 1.0;
            return demo.getNumSamples() * rate / r;
        }
        return phrase.beats * rate * 60.0 / 100.0;
    }
    enum { OFF, PHRASE, DEMO };
    std::atomic<int> mode{OFF};
    std::atomic<double> pos{0.0};
    std::atomic<bool> allOff{false}, loop{false};
    std::array<bool, 128> held{};
    Phrase phrase;
    juce::AudioBuffer<float> demo;
    double demoRate = 32000.0, rate = 48000.0;
    juce::SpinLock demoLock;
};

/* --------------------------------------------------------------------------------------------- the window --- */
struct Config {
    juce::String slug, name, ext;          /* "FR4NKY", "FR4NKY", "fr4nky" */
    juce::Colour accent{0xff35d0e0};
    std::function<bool(const juce::String &xml, const juce::String &name)> audition;
    std::function<void()> restore, keep, share;
};

class Browser : public juce::Component, private juce::ChangeListener, private juce::Timer
{
public:
    std::function<void()> onClose;

    Browser(Config c, Preview &p) : cfg(std::move(c)), preview(p)
    {
        loadHidden();
        addAndMakeVisible(card);
        card.owner = this;
        card.addAndMakeVisible(synthBox);
        card.addAndMakeVisible(search);
        card.addAndMakeVisible(view);
        view.setViewedComponent(&rows, false);
        view.setScrollBarsShown(true, false);
        rows.owner = this;
        search.setTextToShowWhenEmpty("search", juce::Colours::grey);
        search.onTextChange = [this] { refilter(); };
        synthBox.onChange = [this] { pickSynth(); };
        for (auto *ed : std::initializer_list<juce::Component *>{&search, &synthBox}) {
            ed->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0d1013));
            ed->setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff2f353d));
            ed->setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0d1013));
            ed->setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff2f353d));
        }
        store.addChangeListener(this);
        store.load({cfg.slug});
        startTimerHz(20);
    }
    ~Browser() override
    {
        stopListening();
        store.removeChangeListener(this);
    }
    void resized() override
    {
        const float k = juce::jmin(getWidth() / (float)CW, getHeight() / (float)CH, 1.6f) * 0.94f;
        card.setBounds(0, 0, CW, CH);
        card.setTransform(juce::AffineTransform::scale(k).translated((getWidth() - CW * k) * 0.5f, (getHeight() - CH * k) * 0.5f));
        synthBox.setBounds(20, 58, 200, 30);
        search.setBounds(CW - 220, 58, 200, 30);
        view.setBounds(14, 136, CW - 28, CH - 136 - 60);
        layoutRows();
    }
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colours::black.withAlpha(0.55f)); }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (!card.getBoundsInParent().contains(e.getPosition()))
            close();
    }
    bool keyPressed(const juce::KeyPress &k) override
    {
        if (k == juce::KeyPress::escapeKey) { close(); return true; }
        return false;
    }

private:
    static constexpr int CW = 900, CH = 640, RH = 52, SH = 30;
    struct Card : juce::Component {
        Browser *owner = nullptr;
        void paint(juce::Graphics &g) override { owner->paintCard(g); }
        void mouseDown(const juce::MouseEvent &e) override { owner->cardClick(e.position); }
    };
    struct Rows : juce::Component {
        Browser *owner = nullptr;
        void paint(juce::Graphics &g) override { owner->paintRows(g); }
        void mouseDown(const juce::MouseEvent &e) override { owner->rowClick(e); }
        void mouseDrag(const juce::MouseEvent &e) override { owner->rowDrag(e); }
    };

    /* ---- data ---- */
    void changeListenerCallback(juce::ChangeBroadcaster *) override
    {
        synths = store.synths();
        all = store.presets();
        if (synthBox.getNumItems() == 0 && !synths.empty()) {
            int id = 1, sel = 0;
            for (auto &s : synths) {
                synthBox.addItem(s.name + "  (" + juce::String(s.count) + ")", id);
                if (s.slug == cfg.slug) sel = id;
                id++;
            }
            synthBox.addSeparator();
            synthBox.addItem("ALL SYNTHS", 999);
            synthBox.setSelectedId(sel > 0 ? sel : 1, juce::dontSendNotification);
        }
        refilter();
    }
    void pickSynth()
    {
        stopListening();
        const int id = synthBox.getSelectedId();
        if (id == 999)
            store.load({"*"});
        else if (id > 0 && id <= (int)synths.size())
            store.load({synths[(size_t)id - 1].slug});
    }
    const Synth *synthOf(const juce::String &slug) const
    {
        for (auto &s : synths)
            if (s.slug == slug) return &s;
        return nullptr;
    }
    void refilter()
    {
        shown.clear();
        const auto q = search.getText().trim();
        for (auto &p : all) {
            if (hidden.containsKey(p.byId)) continue;
            if (cat.isNotEmpty() && p.cat != cat) continue;
            if (top && p.likes < 5) continue;
            if (q.isNotEmpty() && !(p.name.containsIgnoreCase(q) || p.by.containsIgnoreCase(q) || p.desc.containsIgnoreCase(q)))
                continue;
            shown.push_back(p);
        }
        std::stable_sort(shown.begin(), shown.end(), [](const Preset &a, const Preset &b) {
            return a.likes != b.likes ? a.likes > b.likes : a.time > b.time;
        });
        layoutRows();
        card.repaint();
    }
    void layoutRows()
    {
        const int extra = playing >= 0 ? SH : 0;
        rows.setBounds(0, 0, view.getWidth() - view.getScrollBarThickness(), juce::jmax(view.getHeight(), (int)shown.size() * RH + extra));
        rows.repaint();
    }

    /* ---- painting ---- */
    juce::Font font(float h, bool bold = false) const { return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain)); }
    juce::Rectangle<float> chip(int i) const { return {20.0f + i * 78.0f, 98.0f, 74.0f, 26.0f}; }   /* 0 = ALL, 1..9 cats, 10 TOP */
    juce::Rectangle<float> closeBox() const { return {CW - 46.0f, 12.0f, 30.0f, 30.0f}; }
    juce::Rectangle<float> footBtn(int i) const { return {CW - 20.0f - (i + 1) * 170.0f + 10.0f, CH - 46.0f, 160.0f, 32.0f}; }   /* 0 import all, 1 share, 2 hidden */
    juce::Rectangle<float> loopBox() const { return {230.0f, 58.0f, 80.0f, 30.0f}; }

    void paintCard(juce::Graphics &g)
    {
        auto r = card.getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff121417));
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(juce::Colour(0xff2a2f36));
        g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f);
        g.setColour(juce::Colour(0xff1a1e23));
        g.fillRoundedRectangle(r.withHeight(46.0f), 10.0f);
        g.setColour(cfg.accent);
        g.setFont(font(18.0f, true));
        g.drawText("COMMUNITY PRESETS", 20, 0, 300, 46, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff7b8590));
        g.setFont(font(13.0f));
        auto st = store.busy() ? juce::String("loading ...") : store.status();
        if (st.isEmpty()) st = "from #presets on Discord" + (store.updated().isNotEmpty() ? " - updated " + store.updated() : juce::String());
        g.drawText(st, 250, 0, CW - 320, 46, juce::Justification::centredLeft);
        g.drawText("X", closeBox(), juce::Justification::centred);

        auto pill = [&](juce::Rectangle<float> b, const juce::String &t, bool on) {
            g.setColour(on ? cfg.accent : juce::Colour(0xff2f353d));
            if (on) g.fillRoundedRectangle(b, 4.0f); else g.drawRoundedRectangle(b, 4.0f, 1.0f);
            g.setColour(on ? juce::Colour(0xff0b1416) : juce::Colour(0xffaab3bd));
            g.setFont(font(13.0f, on));
            g.drawText(t, b, juce::Justification::centred);
        };
        pill(loopBox(), "LOOP", preview.looping());
        pill(chip(0), "ALL", cat.isEmpty());
        for (int i = 0; i < cats().size(); i++)
            pill(chip(i + 1), cats()[i].toUpperCase(), cat == cats()[i]);
        pill(chip(10), "TOP RATED", top);

        g.setColour(juce::Colour(0xff1a1e23));
        g.fillRect(0.0f, CH - 60.0f, (float)CW, 60.0f);
        g.setColour(juce::Colour(0xff7b8590));
        g.setFont(font(13.0f));
        g.drawText(juce::String((int)shown.size()) + " presets  -  play loads it on trial, your sound comes back", 20, CH - 60, 420, 60,
                   juce::Justification::centredLeft);
        pill(footBtn(0), "IMPORT ALL", true);
        pill(footBtn(1), "SHARE YOURS", false);
        pill(footBtn(2), "HIDDEN USERS (" + juce::String(hidden.size()) + ")", false);
    }
    void paintRows(juce::Graphics &g)
    {
        const auto w = (float)rows.getWidth();
        if (shown.empty()) {
            g.setColour(juce::Colour(0xff7b8590));
            g.setFont(font(15.0f));
            g.drawText(store.busy() ? "loading ..." : all.empty() ? "No presets here yet - be the first: SHARE YOURS"
                                                                   : "Nothing matches.",
                       rows.getLocalBounds(), juce::Justification::centred);
            return;
        }
        for (int i = 0; i < (int)shown.size(); i++) {
            const auto &p = shown[(size_t)i];
            const float y = rowY(i);
            const bool on = i == playing;
            if (on) {
                g.setColour(cfg.accent.withAlpha(0.12f));
                g.fillRect(0.0f, y, w, (float)(RH + SH));
            }
            g.setColour(juce::Colour(0xff22272d));
            g.drawHorizontalLine((int)(y + RH + (on ? SH : 0)) - 1, 0.0f, w);
            /* play */
            auto pb = playBox(i);
            g.setColour(on ? cfg.accent : juce::Colour(0xff3a414a));
            if (on) g.fillEllipse(pb); else g.drawEllipse(pb, 1.2f);
            g.setColour(on ? juce::Colour(0xff0b1416) : juce::Colour(0xffaab3bd));
            juce::Path tri;
            const auto c = pb.getCentre();
            if (on) { g.fillRect(c.x - 5, c.y - 5, 4.0f, 10.0f); g.fillRect(c.x + 1, c.y - 5, 4.0f, 10.0f); }
            else { tri.addTriangle(c.x - 3, c.y - 6, c.x - 3, c.y + 6, c.x + 6, c.y); g.fillPath(tri); }
            /* name, line, category */
            g.setColour(juce::Colours::white.withAlpha(0.92f));
            g.setFont(font(15.0f, true));
            g.drawText(p.name, 56, (int)y + 7, 330, 20, juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xff8a949e));
            g.setFont(font(13.0f));
            auto sub = p.desc.isNotEmpty() ? p.desc : juce::String();
            if (cfg.slug != p.slug)
                if (auto *s = synthOf(p.slug)) sub = s->name + (sub.isNotEmpty() ? "  -  " + sub : juce::String());
            g.drawText(sub, 56, (int)y + 27, 330, 18, juce::Justification::centredLeft);
            auto cb = juce::Rectangle<float>(400.0f, y + 15.0f, 70.0f, 22.0f);
            g.setColour(juce::Colour(0xff2f353d));
            g.drawRoundedRectangle(cb, 4.0f, 1.0f);
            g.setColour(juce::Colour(0xffaab3bd));
            g.drawText(p.cat.toUpperCase() + (p.guessed ? " ?" : ""), cb, juce::Justification::centred);
            g.drawText(p.by, 485, (int)y, 140, RH, juce::Justification::centredLeft);
            g.drawText("+" + juce::String(p.likes), 630, (int)y, 40, RH, juce::Justification::centredLeft);
            /* import */
            auto ib = importBox(i);
            const auto *s = synthOf(p.slug);
            const bool have = s != nullptr && importedFile(*s, p).existsAsFile();
            const bool canHere = s != nullptr && installed(s->folder);
            g.setColour(have ? juce::Colour(0xff6fd08c) : canHere ? cfg.accent : juce::Colour(0xff3a414a));
            if (!have) g.drawRoundedRectangle(ib, 4.0f, 1.0f);
            g.setFont(font(13.0f, true));
            g.drawText(have ? "IMPORTED" : canHere ? "IMPORT" : "GET " + (s ? s->name : juce::String()), ib, juce::Justification::centred);
            /* the bar */
            if (on) {
                auto bar = scrubBox(i);
                g.setColour(juce::Colour(0xff1d2329));
                g.fillRoundedRectangle(bar, 3.0f);
                g.setColour(cfg.accent.withAlpha(0.5f));
                for (float m : preview.marks())
                    g.fillRect(bar.getX() + m * bar.getWidth(), bar.getY() + 4.0f, 1.5f, bar.getHeight() - 8.0f);
                g.setColour(cfg.accent);
                g.fillRect(bar.getX() + preview.position() * bar.getWidth() - 1.0f, bar.getY() - 2.0f, 3.0f, bar.getHeight() + 4.0f);
            }
        }
    }
    float rowY(int i) const { return (float)(i * RH + (playing >= 0 && i > playing ? SH : 0)); }
    juce::Rectangle<float> playBox(int i) const { return {14.0f, rowY(i) + 12.0f, 28.0f, 28.0f}; }
    juce::Rectangle<float> importBox(int i) const { return {(float)rows.getWidth() - 160.0f, rowY(i) + 12.0f, 146.0f, 28.0f}; }
    juce::Rectangle<float> scrubBox(int i) const { return {56.0f, rowY(i) + RH - 4.0f, (float)rows.getWidth() - 80.0f, 22.0f}; }
    int rowAt(float y) const
    {
        for (int i = 0; i < (int)shown.size(); i++)
            if (y >= rowY(i) && y < rowY(i) + RH + (i == playing ? SH : 0)) return i;
        return -1;
    }

    /* ---- clicks ---- */
    void cardClick(juce::Point<float> p)
    {
        if (closeBox().contains(p)) { close(); return; }
        if (loopBox().contains(p)) { preview.setLoop(!preview.looping()); card.repaint(); return; }
        if (chip(0).contains(p)) { cat = {}; refilter(); return; }
        for (int i = 0; i < cats().size(); i++)
            if (chip(i + 1).contains(p)) { cat = cat == cats()[i] ? juce::String() : cats()[i]; refilter(); return; }
        if (chip(10).contains(p)) { top = !top; refilter(); return; }
        if (footBtn(0).contains(p)) importAll();
        else if (footBtn(1).contains(p)) shareYours();
        else if (footBtn(2).contains(p)) hiddenMenu();
    }
    void rowClick(const juce::MouseEvent &e)
    {
        const int i = rowAt(e.position.y);
        if (i < 0) return;
        if (e.mods.isPopupMenu() || (e.position.x > 480 && e.position.x < 630 && !importBox(i).contains(e.position))) {
            userMenu(shown[(size_t)i]);
            return;
        }
        if (i == playing && scrubBox(i).contains(e.position)) { rowDrag(e); return; }
        if (importBox(i).contains(e.position)) { importOne(shown[(size_t)i]); return; }
        if (playBox(i).contains(e.position) || e.position.x < 400) toggle(i);
    }
    void rowDrag(const juce::MouseEvent &e)
    {
        if (playing < 0) return;
        auto bar = scrubBox(playing);
        if (e.mouseDownPosition.y < bar.getY() - 4) return;
        preview.seek((e.position.x - bar.getX()) / bar.getWidth());
    }
    void toggle(int i)
    {
        if (i == playing) { stopListening(); layoutRows(); return; }
        stopListening();
        const auto &p = shown[(size_t)i];
        if (p.slug == cfg.slug) {
            if (cfg.audition == nullptr || !cfg.audition(p.xml, p.name + " - " + p.by)) { say("This preset didn't load."); return; }
            trial = true;
            preview.playPhrase(p.cat);
        } else if (p.demo.startsWith(BASE) || p.demo.startsWith("https://swtdr34mz-afk.github.io/")) {
            juce::Component::SafePointer<Browser> self(this);
            auto url = p.demo;
            juce::Thread::launch([self, url] {
                auto s = juce::URL(url).createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs(8000));
                if (s == nullptr) return;
                juce::AudioFormatManager fm;
                fm.registerBasicFormats();
                std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(std::move(s)));
                if (r == nullptr || r->lengthInSamples > (juce::int64)r->sampleRate * 30) return;
                auto *buf = new juce::AudioBuffer<float>(1, (int)r->lengthInSamples);
                r->read(buf, 0, (int)r->lengthInSamples, 0, true, false);
                const double sr = r->sampleRate;
                juce::MessageManager::callAsync([self, buf, sr] {
                    std::unique_ptr<juce::AudioBuffer<float>> b(buf);
                    if (self != nullptr) self->preview.playDemo(std::move(*b), sr);
                });
            });
        } else {
            say("No demo clip for this one - open " + (synthOf(p.slug) ? synthOf(p.slug)->name : juce::String("its synth")) + " to hear it.");
            return;
        }
        playing = i;
        layoutRows();
    }
    void stopListening()
    {
        preview.stop();
        if (trial && cfg.restore) cfg.restore();
        trial = false;
        playing = -1;
    }
    bool writeImport(const Preset &p)
    {
        auto *s = synthOf(p.slug);
        if (s == nullptr || !installed(s->folder)) return false;
        auto xml = juce::XmlDocument::parse(p.xml);   /* (numbers only: the bank was made from knob values) */
        if (xml == nullptr) return false;
        auto f = importedFile(*s, p);
        f.getParentDirectory().createDirectory();
        return f.existsAsFile() || xml->writeTo(f);
    }
    void importOne(const Preset &p)
    {
        auto *s = synthOf(p.slug);
        if (s != nullptr && !installed(s->folder)) {
            juce::URL(s->page).launchInDefaultBrowser();
            return;
        }
        if (!writeImport(p)) { say("Couldn't save it."); return; }
        if (playing >= 0 && shown[(size_t)playing].id == p.id && trial) {   /* (the one on trial stays loaded) */
            preview.stop();
            trial = false;
            playing = -1;
            if (cfg.keep) cfg.keep();
        }
        layoutRows();
    }
    void importAll()
    {
        int n = 0;
        for (auto &p : shown)
            n += writeImport(p) ? 1 : 0;
        say(juce::String(n) + " presets in your Community folder" + (n < (int)shown.size() ? " (the rest: synths you don't have)" : ""));
        rows.repaint();
    }
    void shareYours()
    {
        if (cfg.share) { close(); cfg.share(); return; }
        auto *s = synthOf(cfg.slug);
        juce::URL(s && s->thread.isNotEmpty() ? s->thread : juce::String(FORUM)).launchInDefaultBrowser();
    }
    void userMenu(const Preset &p)
    {
        juce::PopupMenu m;
        m.addSectionHeader(p.by);
        m.addItem(1, "Hide presets from this user");
        m.addItem(2, "Open the post on Discord");
        juce::Component::SafePointer<Browser> self(this);
        auto id = p.byId, name = p.by, link = p.link;
        m.showMenuAsync(juce::PopupMenu::Options(), [self, id, name, link](int r) {
            if (self == nullptr) return;
            if (r == 1) { self->stopListening(); self->hidden.set(id, name); self->saveHidden(); self->refilter(); }
            if (r == 2) juce::URL(link).launchInDefaultBrowser();
        });
    }
    void hiddenMenu()
    {
        juce::PopupMenu m;
        m.addSectionHeader(hidden.size() ? "Show again" : "Nobody hidden - right-click a name to hide");
        for (int i = 0; i < hidden.size(); i++)
            m.addItem(i + 1, hidden.getAllValues()[i]);
        juce::Component::SafePointer<Browser> self(this);
        auto keys = hidden.getAllKeys();
        m.showMenuAsync(juce::PopupMenu::Options(), [self, keys](int r) {
            if (self == nullptr || r <= 0) return;
            self->hidden.remove(juce::StringRef(keys[r - 1]));
            self->saveHidden();
            self->refilter();
        });
    }
    void close()
    {
        stopListening();
        if (onClose) onClose();
    }
    void say(const juce::String &t)
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::NoIcon, "COMMUNITY", t, "OK", this);
    }
    void timerCallback() override
    {
        if (playing >= 0 && !preview.playing()) { stopListening(); layoutRows(); }
        if (playing >= 0) rows.repaint(scrubBox(playing).expanded(4).toNearestInt());
        if (store.busy() != wasBusy) { wasBusy = store.busy(); card.repaint(); }
    }
    void loadHidden()
    {
        auto v = juce::JSON::parse(home().getChildFile("hidden.json").loadFileAsString());
        if (auto *o = v.getDynamicObject())
            for (auto &kv : o->getProperties()) hidden.set(kv.name.toString(), kv.value.toString());
    }
    void saveHidden()
    {
        auto *o = new juce::DynamicObject();
        for (int i = 0; i < hidden.size(); i++) o->setProperty(hidden.getAllKeys()[i], hidden.getAllValues()[i]);
        home().createDirectory();
        home().getChildFile("hidden.json").replaceWithText(juce::JSON::toString(juce::var(o)));
    }

    Config cfg;
    Preview &preview;
    Store store;
    Card card;
    Rows rows;
    juce::Viewport view;
    juce::ComboBox synthBox;
    juce::TextEditor search;
    std::vector<Synth> synths;
    std::vector<Preset> all, shown;
    juce::StringPairArray hidden;   /* user id -> name */
    juce::String cat;
    bool top = false, trial = false, wasBusy = false;
    int playing = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Browser)
};

/* SHARE: the category for a preset, picked before it is shared; the file gets it (swtdCategory) */
inline void pickCategory(juce::Component *near, std::function<void(juce::String)> then)
{
    juce::PopupMenu m;
    m.addSectionHeader("What is it?");
    for (int i = 0; i < cats().size(); i++) m.addItem(i + 1, cats()[i]);
    m.addItem(100, "Skip");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(near), [then](int r) {
        if (r > 0) then(r == 100 ? juce::String() : cats()[r - 1]);
    });
}

} // namespace swtd::community
