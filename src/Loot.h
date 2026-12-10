#pragma once
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* The lab's loot: some parts are locked until they are earned by working with the instrument.
 *
 *   5 different parts fitted      -> DROHNE (DRONE slot)
 *   5 presets saved               -> KONSEQUENT 73's filter
 *   10 presets saved              -> YR-1998's oscillators
 *   10 minutes on one patch       -> TIMEZONE (REVERB slot)
 *   20 minutes in the lab         -> FIKH-ST (DRONE slot)
 *
 * Kept on this computer (one file for every instance and project). Locking only stops a part being chosen from its
 * slot's menu: a preset or project that already holds it plays as it always did. Message thread only. */
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

namespace fk {

class Loot
{
public:
    struct Prize {
        int param, choice;          /* the slot and the part it unlocks */
        const char *part, *how;     /* the part's name, how it is earned */
    };
    static constexpr int N = 5;
    static const Prize &prize(int i);

    Loot() { load(); }
    ~Loot() { save(); }

    /* whether choosing `choice` for `param` is locked; and which prize it is (-1 none) */
    int prizeOf(int param, int choice) const
    {
        for (int i = 0; i < N; i++)
            if (prize(i).param == param && prize(i).choice == choice)
                return i;
        return -1;
    }
    bool locked(int param, int choice) const
    {
        const int i = prizeOf(param, choice);
        return i >= 0 && !(won & (1u << i));
    }
    bool has(int i) const { return (won & (1u << i)) != 0; }
    juce::String progress(int i) const
    {
        switch (i) {
        case 0: return juce::String(juce::jmin(5, used.size())) + " / 5";
        case 1: return juce::String(juce::jmin(5, saved)) + " / 5";
        case 2: return juce::String(juce::jmin(10, saved)) + " / 10";
        case 3: return juce::String(juce::jmin(10, (int)(bestPatch / 60.0))) + " / 10 min";
        default: return juce::String(juce::jmin(20, (int)(total / 60.0))) + " / 20 min";
        }
    }

    /* what happened */
    void fitted(int param, int choice)
    {
        if (choice <= 0 && param != 0 && param != 1)      /* (an empty slot is no part) */
            return;
        used.addIfNotAlreadyThere(juce::String(param) + ":" + juce::String(choice));
        check();
    }
    void savedPreset()
    {
        saved++;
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
    /* prizes won since the last call (the panel shows them) */
    juce::Array<int> takeNew()
    {
        auto a = fresh;
        fresh.clear();
        return a;
    }

private:
    void check()
    {
        const bool now[N] = {used.size() >= 5, saved >= 5, saved >= 10, bestPatch >= 600.0, total >= 1200.0};
        bool any = false;
        for (int i = 0; i < N; i++)
            if (now[i] && !has(i)) {
                won |= 1u << i;
                fresh.add(i);
                any = true;
            }
        if (any)
            save();
    }
    juce::File file() const
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("FR4NKY").getChildFile("lab.xml");
    }
    void load()
    {
        if (auto x = juce::XmlDocument::parse(file())) {
            won = (juce::uint32)x->getIntAttribute("won", 0);
            saved = x->getIntAttribute("saved", 0);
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
        x.setAttribute("total", total);
        x.setAttribute("bestPatch", bestPatch);
        x.setAttribute("used", used.joinIntoString(","));
        file().getParentDirectory().createDirectory();
        x.writeTo(file());
    }
    juce::uint32 won = 0;
    int saved = 0;
    double total = 0.0, bestPatch = 0.0, lastSave = 0.0;
    juce::StringArray used;
    juce::Array<int> fresh;
};

} // namespace fk
