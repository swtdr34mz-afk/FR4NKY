#pragma once
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* The lab's loot. A fresh lab has ten parts: the oscillators of PROBLEM 6, PIPAPO and SOLARIUM-23A, KONSEQUENT 73's
 * filter, PROBLEM 6's chorus, PIPAPO's hall and SCHALL&RAUM, DRUMFRUIT's drive, HEXENKESSEL on the master and the
 * COLLAPSE drone (EMPTY is always there). Every other part is earned by working with the
 * instrument, a step at a time (the table: prize() in PluginProcessor.cpp): change a part, save a preset, use every
 * part you start with, share a patch, time in the lab, time on one patch.
 *
 * Kept on this computer (one file for every instance and project). Locking only stops a part being chosen from its
 * slot's menu: a preset or project that already holds it plays as it always did. Message thread only. */
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

namespace fk {

class Loot
{
public:
    enum Kind { SWAPS, SAVED, STARTERS, SHARED, LAB_MIN, PATCH_MIN, SECRET };   /* (SECRET: only a code frees it) */
    struct Part {
        int param, choice;
    };
    struct Prize {
        const char *part, *how;     /* what it unlocks (its name), how it is earned */
        int kind, need;
        Part parts[4];              /* (param -1: no more) */
    };
    static constexpr int N = 16;
    static constexpr int BRIDE = 15;   /* (the secret one) */
    static const Prize &prize(int i);
    /* the parts a fresh lab has (the starters: STARTERS counts them used) */
    static constexpr int NSTART = 10;
    static const Part &starter(int i);

    Loot() { load(); }
    ~Loot() { save(); }

    /* the prize that unlocks choosing `choice` for `param` (-1: none, always there) */
    int prizeOf(int param, int choice) const
    {
        for (int i = 0; i < N; i++)
            for (auto &p : prize(i).parts) {
                if (p.param < 0)
                    break;
                if (p.param == param && p.choice == choice)
                    return i;
            }
        return -1;
    }
    bool locked(int param, int choice) const
    {
        const int i = prizeOf(param, choice);
        return i >= 0 && !has(i);
    }
    bool has(int i) const { return (won & (1u << i)) != 0; }
    int wonCount() const
    {
        int n = 0;
        for (int i = 0; i < N; i++)
            n += has(i) ? 1 : 0;
        return n;
    }
    juce::String progress(int i) const
    {
        const auto &p = prize(i);
        if (p.kind == SECRET)
            return "???";
        const int now = juce::jmin(p.need, count(p.kind));
        return juce::String(now) + " / " + juce::String(p.need) + (p.kind == LAB_MIN || p.kind == PATCH_MIN ? " min" : "");
    }

    /* what happened: a part chosen from a slot's menu */
    void fitted(int param, int choice)
    {
        swaps++;
        present(param, choice);
        check();
    }
    /* a part in its slot while the lab is open (the panel tells, once a second) */
    void present(int param, int choice)
    {
        const auto k = juce::String(param) + ":" + juce::String(choice);
        if (!used.contains(k)) {
            used.add(k);
            check();
        }
    }
    void savedPreset()
    {
        saved++;
        check();
        save();
    }
    void sharedPatch()
    {
        shared++;
        check();
        save();
    }
    /* seconds spent in the lab (the panel open), seconds on the patch now loaded */
    void spent(double secs, double onPatch)
    {
        total += secs;
        bestPatch = juce::jmax(bestPatch, onPatch);
        check();
        if (juce::Time::getMillisecondCounterHiRes() - lastSave > 15000.0)
            save();
    }
    /* the codes (as in the old fighting games): every part but the secret one, or the secret one */
    int unlockAll()
    {
        int n = 0;
        for (int i = 0; i < N; i++)
            if (prize(i).kind != SECRET && !has(i))
                won |= 1u << i, n++;
        save();
        return n;
    }
    bool unlockSecret()
    {
        const bool was = has(BRIDE);
        won |= 1u << BRIDE;
        save();
        return !was;
    }
    /* prizes won since the last call (the panel shows them) */
    juce::Array<int> takeNew()
    {
        auto a = fresh;
        fresh.clear();
        return a;
    }

private:
    int count(int kind) const
    {
        switch (kind) {
        case SWAPS: return swaps;
        case SAVED: return saved;
        case SHARED: return shared;
        case LAB_MIN: return (int)(total / 60.0);
        case PATCH_MIN: return (int)(bestPatch / 60.0);
        case SECRET: return 0;
        default: {
            int n = 0;
            for (int i = 0; i < NSTART; i++)
                n += used.contains(juce::String(starter(i).param) + ":" + juce::String(starter(i).choice)) ? 1 : 0;
            return n;
        }
        }
    }
    void check()
    {
        bool any = false;
        for (int i = 0; i < N; i++)
            if (!has(i) && count(prize(i).kind) >= prize(i).need) {
                won |= 1u << i;
                fresh.add(i);
                any = true;
            }
        if (any)
            save();
    }
    juce::File file() const
    {
        /* (a new file: the earlier labs' prizes counted differently) */
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("FR4NKY").getChildFile("lab3.xml");
    }
    void load()
    {
        if (auto x = juce::XmlDocument::parse(file())) {
            won = (juce::uint32)x->getIntAttribute("won", 0);
            saved = x->getIntAttribute("saved", 0);
            swaps = x->getIntAttribute("swaps", 0);
            shared = x->getIntAttribute("shared", 0);
            total = x->getDoubleAttribute("total", 0.0);
            bestPatch = x->getDoubleAttribute("bestPatch", 0.0);
            used.addTokens(x->getStringAttribute("used"), ",", "");
            used.removeEmptyStrings();
        }
    }
    void save()
    {
        lastSave = juce::Time::getMillisecondCounterHiRes();
        juce::XmlElement x("FR4NKYLAB");
        x.setAttribute("won", (int)won);
        x.setAttribute("saved", saved);
        x.setAttribute("swaps", swaps);
        x.setAttribute("shared", shared);
        x.setAttribute("total", total);
        x.setAttribute("bestPatch", bestPatch);
        x.setAttribute("used", used.joinIntoString(","));
        file().getParentDirectory().createDirectory();
        x.writeTo(file());
    }
    juce::uint32 won = 0;
    int saved = 0, swaps = 0, shared = 0;
    double total = 0.0, bestPatch = 0.0, lastSave = 0.0;
    juce::StringArray used;
    juce::Array<int> fresh;
};

} // namespace fk
