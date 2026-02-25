#pragma once

#include <JuceHeader.h>

//==============================================================================
// Software keyboard with computer-keyboard-to-MIDI mapping.
//
//  Layout (two full octaves):
//
//   Number row:  2  3     5  6  7     9  0       <- black keys, upper octave
//   QWERTY row:  Q  W  E  R  T  Y  U  I  O  P   <- white keys, upper octave (C3–E4)
//   Home row  :  A  S     F  G  H     K  L       <- black keys, lower octave
//   Z row     :  Z  X  C  V  B  N  M  ,  .  /   <- white keys, lower octave (C2–E3)
//
//  Q/W/E also share the same notes as ','/'.' /'/' (C3/D3/E3) — holding either works.

class SoftKeyboard : public juce::Component
{
public:
    // -----------------------------------------------------------------------
    // Key map: { juceKeyCode, midiNote }
    // Letters use uppercase codes; symbols use ASCII value directly.
    struct KeyEntry { int keyCode; int midiNote; };

    static const KeyEntry* getKeyMap()
    {
        static const KeyEntry map[] = {
            // Z-row  — white keys, lower octave C2–E3
            { 'Z', 36 }, { 'X', 38 }, { 'C', 40 }, { 'V', 41 }, { 'B', 43 },
            { 'N', 45 }, { 'M', 47 }, { ',', 48 }, { '.', 50 }, { '/', 52 },
            // A-row  — black keys, lower octave (D and J skipped — no semitone above E/B)
            { 'A', 37 }, { 'S', 39 }, { 'F', 42 }, { 'G', 44 },
            { 'H', 46 }, { 'K', 49 }, { 'L', 51 },
            // Q-row  — white keys, upper octave C3–E4
            { 'Q', 48 }, { 'W', 50 }, { 'E', 52 }, { 'R', 53 }, { 'T', 55 },
            { 'Y', 57 }, { 'U', 59 }, { 'I', 60 }, { 'O', 62 }, { 'P', 64 },
            // Number row — black keys, upper octave (1/4/8 skipped)
            { '2', 49 }, { '3', 51 }, { '5', 54 }, { '6', 56 },
            { '7', 58 }, { '9', 61 }, { '0', 63 },
            { 0, 0 }  // sentinel
        };
        return map;
    }

    // For each MIDI note: which labels to show (bottom = Z/A row, top = Q/num row)
    struct NoteLabel { int note; const char* bottom; const char* top; };
    static const NoteLabel* getNoteLabels()
    {
        static const NoteLabel labels[] = {
            { 36, "z", ""  }, { 37, "a",  ""  }, { 38, "x", ""  }, { 39, "s", ""  },
            { 40, "c", ""  }, { 41, "v",  ""  }, { 42, "f", ""  }, { 43, "b", ""  },
            { 44, "g", ""  }, { 45, "n",  ""  }, { 46, "h", ""  }, { 47, "m", ""  },
            { 48, ",", "q" }, { 49, "k",  "2" }, { 50, ".", "w" }, { 51, "l", "3" },
            { 52, "/", "e" }, { 53, "",   "r" }, { 54, "",  "5" }, { 55, "",  "t" },
            { 56, "",  "6" }, { 57, "",   "y" }, { 58, "",  "7" }, { 59, "",  "u" },
            { 60, "",  "i" }, { 61, "",   "9" }, { 62, "",  "o" }, { 63, "",  "0" },
            { 64, "",  "p" }, { -1, nullptr, nullptr }  // sentinel
        };
        return labels;
    }

    // -----------------------------------------------------------------------
    SoftKeyboard(juce::MidiKeyboardState& state) : keyboardState(state)
    {
        setWantsKeyboardFocus(true);
        startNote = 36; // C2
        numKeys   = 37; // 3 octaves visible
    }

    ~SoftKeyboard() override { stopAllNotes(); }

    // -----------------------------------------------------------------------
    void paint(juce::Graphics& g) override
    {
        auto area = getLocalBounds().toFloat();
        float whiteKeyWidth  = area.getWidth()  / 21.0f;
        float whiteKeyHeight = area.getHeight();
        float blackKeyWidth  = whiteKeyWidth  * 0.6f;
        float blackKeyHeight = whiteKeyHeight * 0.6f;

        // Build note->label lookup
        std::map<int, std::pair<juce::String, juce::String>> labelMap;
        for (auto* nl = getNoteLabels(); nl->note != -1; ++nl)
            labelMap[nl->note] = { nl->bottom, nl->top };

        // --- White keys ---
        for (int i = 0; i < numKeys; ++i)
        {
            int note = startNote + i;
            if (!isWhiteKey(note)) continue;

            float x        = getWhiteKeyX(note) * whiteKeyWidth;
            auto  keyRect  = juce::Rectangle<float>(x, 0, whiteKeyWidth - 1.0f, whiteKeyHeight);
            bool  pressed  = keyboardState.isNoteOn(1, note) || pressedKeys.count(note) > 0
                             || isComputerKeyNoteActive(note);

            g.setColour(pressed ? juce::Colour(0xff68b0a0) : juce::Colours::white);
            g.fillRect(keyRect.reduced(1.0f));
            g.setColour(juce::Colours::black);
            g.drawRect(keyRect, 1.0f);

            // Note name (C notes)
            if ((note % 12) == 0)
            {
                g.setColour(juce::Colours::grey);
                g.setFont(juce::FontOptions(10.0f));
                g.drawText("C" + juce::String((note / 12) - 1),
                           keyRect.reduced(2.0f), juce::Justification::bottomLeft, true);
            }

            // Keyboard shortcut labels
            if (labelMap.count(note))
            {
                auto& [bot, top] = labelMap[note];
                g.setColour(pressed ? juce::Colours::white.darker(0.3f) : juce::Colour(0xff8899aa));
                g.setFont(juce::FontOptions(9.0f));
                float labelH = 12.0f;
                float labelY = keyRect.getBottom() - labelH - 2.0f;
                if (bot.isNotEmpty())
                {
                    g.drawText(bot, keyRect.getX() + 1, labelY, (int)whiteKeyWidth - 2, (int)labelH,
                               juce::Justification::centred, false);
                    labelY -= labelH;
                }
                if (top.isNotEmpty())
                    g.drawText(top, keyRect.getX() + 1, labelY, (int)whiteKeyWidth - 2, (int)labelH,
                               juce::Justification::centred, false);
            }
        }

        // --- Black keys ---
        for (int i = 0; i < numKeys; ++i)
        {
            int note = startNote + i;
            if (isWhiteKey(note)) continue;

            float baseX = getWhiteKeyX(note - 1) * whiteKeyWidth;
            float x     = baseX + whiteKeyWidth - (blackKeyWidth * 0.5f);
            auto  keyRect = juce::Rectangle<float>(x, 0, blackKeyWidth, blackKeyHeight);
            bool  pressed = keyboardState.isNoteOn(1, note) || pressedKeys.count(note) > 0
                            || isComputerKeyNoteActive(note);

            g.setColour(pressed ? juce::Colour(0xff8fb8a8) : juce::Colours::black);
            g.fillRect(keyRect.reduced(1.0f));
            g.setColour(juce::Colours::darkgrey);
            g.drawRect(keyRect, 1.0f);

            // Keyboard shortcut labels on black keys
            if (labelMap.count(note))
            {
                auto& [bot, top] = labelMap[note];
                g.setColour(pressed ? juce::Colours::black.brighter(0.4f) : juce::Colour(0xff6a8a9a));
                g.setFont(juce::FontOptions(8.0f));
                float labelH = 11.0f;
                float labelY = keyRect.getBottom() - labelH - 2.0f;
                if (bot.isNotEmpty())
                {
                    g.drawText(bot, keyRect.getX(), labelY, (int)blackKeyWidth, (int)labelH,
                               juce::Justification::centred, false);
                    labelY -= labelH;
                }
                if (top.isNotEmpty())
                    g.drawText(top, keyRect.getX(), labelY, (int)blackKeyWidth, (int)labelH,
                               juce::Justification::centred, false);
            }
        }
    }

    // -----------------------------------------------------------------------
    void mouseDown(const juce::MouseEvent& e) override
    {
        int note = getNoteAtPosition(e.getPosition());
        if (note >= 0)
        {
            keyboardState.noteOn(1, note, 1.0f);
            pressedKeys.insert(note);
            repaint();
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        int note = getNoteAtPosition(e.getPosition());
        if (note >= 0 && pressedKeys.count(note) == 0)
        {
            stopAllNotes();
            keyboardState.noteOn(1, note, 1.0f);
            pressedKeys.insert(note);
            repaint();
        }
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        stopAllNotes();
        repaint();
    }

    // -----------------------------------------------------------------------
    // keyPressed: fires once per key-down event.
    bool keyPressed(const juce::KeyPress& key) override
    {
        int kc = key.getKeyCode();
        // Already tracking this physical key — ignore auto-repeat
        if (activeComputerKeys.count(kc)) return true;

        for (auto* e = getKeyMap(); e->keyCode != 0; ++e)
        {
            if (e->keyCode == kc)
            {
                int note = e->midiNote;
                // Only send noteOn if this note is not already live from another key
                if (!isComputerKeyNoteActive(note))
                    keyboardState.noteOn(1, note, 0.8f);
                activeComputerKeys[kc] = note;
                repaint();
                return true;
            }
        }
        return false;
    }

    // keyStateChanged: called whenever any key state changes.
    // We scan our active set and release any key no longer held by the OS.
    bool keyStateChanged(bool /*isKeyDown*/) override
    {
        bool changed = false;
        std::vector<int> toRelease;

        for (auto& [kc, note] : activeComputerKeys)
        {
            if (!juce::KeyPress::isKeyCurrentlyDown(kc))
                toRelease.push_back(kc);
        }

        for (int kc : toRelease)
        {
            int note = activeComputerKeys[kc];
            activeComputerKeys.erase(kc);
            // Only send noteOff if no other held key is still sounding this note
            if (!isComputerKeyNoteActive(note))
                keyboardState.noteOff(1, note, 0.8f);
            changed = true;
        }

        if (changed) repaint();
        return !toRelease.empty();
    }

private:
    // -----------------------------------------------------------------------
    bool isComputerKeyNoteActive(int note) const
    {
        for (auto& [kc, n] : activeComputerKeys)
            if (n == note) return true;
        return false;
    }

    bool isWhiteKey(int midiNote) const
    {
        int n = midiNote % 12;
        return n==0||n==2||n==4||n==5||n==7||n==9||n==11;
    }

    int getWhiteKeyIndex(int midiNote) const
    {
        const int wk[] = {0,0,1,1,2,3,3,4,4,5,5,6};
        int octave = (midiNote - startNote) / 12;
        return octave * 7 + wk[midiNote % 12];
    }

    float getWhiteKeyX(int midiNote) const
    {
        return static_cast<float>(getWhiteKeyIndex(midiNote));
    }

    int getNoteAtPosition(juce::Point<int> pos) const
    {
        auto  area          = getLocalBounds().toFloat();
        float whiteKeyWidth = area.getWidth() / 21.0f;
        float blackKeyWidth = whiteKeyWidth * 0.6f;
        float blackKeyHeight = area.getHeight() * 0.6f;

        if (pos.y < blackKeyHeight)
        {
            for (int i = 0; i < numKeys; ++i)
            {
                int note = startNote + i;
                if (!isWhiteKey(note))
                {
                    float bx = getWhiteKeyX(note - 1) * whiteKeyWidth;
                    float x  = bx + whiteKeyWidth - (blackKeyWidth * 0.5f);
                    if (pos.x >= x && pos.x < x + blackKeyWidth)
                        return note;
                }
            }
        }
        for (int i = 0; i < numKeys; ++i)
        {
            int note = startNote + i;
            if (isWhiteKey(note))
            {
                float x = getWhiteKeyX(note) * whiteKeyWidth;
                if (pos.x >= x && pos.x < x + whiteKeyWidth)
                    return note;
            }
        }
        return -1;
    }

    void stopAllNotes()
    {
        for (int note : pressedKeys)
            keyboardState.noteOff(1, note, 1.0f);
        pressedKeys.clear();
    }

    // -----------------------------------------------------------------------
    juce::MidiKeyboardState& keyboardState;
    int startNote;
    int numKeys;
    std::set<int>         pressedKeys;         // mouse-pressed notes
    std::map<int, int>    activeComputerKeys;   // keyCode -> midiNote

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoftKeyboard)
};

public:
    SoftKeyboard(juce::MidiKeyboardState& state) : keyboardState(state)
    {
        setWantsKeyboardFocus(true);
        startNote = 36; // C2
        numKeys = 37;   // 3 octaves
    }
    
    ~SoftKeyboard() override
    {
        stopAllNotes();
    }
    
    void paint(juce::Graphics& g) override
    {
        auto area = getLocalBounds().toFloat();
        
        // Calculate key dimensions
        float whiteKeyWidth = area.getWidth() / 21.0f; // 21 white keys in 3 octaves
        float whiteKeyHeight = area.getHeight();
        float blackKeyWidth = whiteKeyWidth * 0.6f;
        float blackKeyHeight = whiteKeyHeight * 0.6f;
        
        // Draw white keys first
        for (int i = 0; i < numKeys; ++i)
        {
            int midiNote = startNote + i;
            if (isWhiteKey(midiNote))
            {
                float x = getWhiteKeyX(midiNote) * whiteKeyWidth;
                juce::Rectangle<float> keyRect(x, 0, whiteKeyWidth - 1.0f, whiteKeyHeight);
                
                bool isPressed = keyboardState.isNoteOn(1, midiNote) || pressedKeys.count(midiNote) > 0;
                
                // Fill
                g.setColour(isPressed ? juce::Colour(0xff68b0a0) : juce::Colours::white);
                g.fillRect(keyRect.reduced(1.0f));
                
                // Border
                g.setColour(juce::Colours::black);
                g.drawRect(keyRect, 1.0f);
                
                // Note name for C notes
                if ((midiNote % 12) == 0)
                {
                    g.setColour(juce::Colours::grey);
                    g.setFont(juce::FontOptions(10.0f));
                    g.drawText("C" + juce::String((midiNote / 12) - 1), 
                             keyRect.reduced(2.0f), 
                             juce::Justification::bottomLeft, 
                             true);
                }
            }
        }
        
        // Draw black keys on top
        for (int i = 0; i < numKeys; ++i)
        {
            int midiNote = startNote + i;
            if (!isWhiteKey(midiNote))
            {
                float baseX = getWhiteKeyX(midiNote - 1) * whiteKeyWidth;
                float x = baseX + whiteKeyWidth - (blackKeyWidth * 0.5f);
                juce::Rectangle<float> keyRect(x, 0, blackKeyWidth, blackKeyHeight);
                
                bool isPressed = keyboardState.isNoteOn(1, midiNote) || pressedKeys.count(midiNote) > 0;
                
                // Fill
                g.setColour(isPressed ? juce::Colour(0xff8fb8a8) : juce::Colours::black);
                g.fillRect(keyRect.reduced(1.0f));
                
                // Border
                g.setColour(juce::Colours::darkgrey);
                g.drawRect(keyRect, 1.0f);
            }
        }
    }
    
    void mouseDown(const juce::MouseEvent& e) override
    {
        int note = getNoteAtPosition(e.getPosition());
        if (note >= 0)
        {
            keyboardState.noteOn(1, note, 1.0f);
            pressedKeys.insert(note);
            repaint();
        }
    }
    
    void mouseDrag(const juce::MouseEvent& e) override
    {
        int note = getNoteAtPosition(e.getPosition());
        if (note >= 0 && pressedKeys.count(note) == 0)
        {
            stopAllNotes();
            keyboardState.noteOn(1, note, 1.0f);
            pressedKeys.insert(note);
            repaint();
        }
    }
    
    void mouseUp(const juce::MouseEvent&) override
    {
        stopAllNotes();
        repaint();
    }
    
    bool keyPressed(const juce::KeyPress& key) override
    {
        // Computer keyboard mapping
        const char* keyMap = "awsedftgyhujkolp;'";
        auto keyChar = key.getTextCharacter();
        
        for (int i = 0; keyMap[i] != '\0'; ++i)
        {
            if (keyChar == keyMap[i])
            {
                int note = startNote + 12 + i; // Start from middle octave
                if (note < startNote + numKeys && computerKeys.count(note) == 0)
                {
                    keyboardState.noteOn(1, note, 1.0f);
                    computerKeys.insert(note);
                    repaint();
                    return true;
                }
            }
        }
        return false;
    }
    
    bool keyStateChanged(bool isKeyDown) override
    {
        if (!isKeyDown)
        {
            // Release all computer keyboard notes
            for (int note : computerKeys)
                keyboardState.noteOff(1, note, 1.0f);
            computerKeys.clear();
            repaint();
        }
        return true;
    }
    
private:
    juce::MidiKeyboardState& keyboardState;
    int startNote;
    int numKeys;
    std::set<int> pressedKeys;
    std::set<int> computerKeys;
    
    bool isWhiteKey(int midiNote) const
    {
        int note = midiNote % 12;
        return note == 0 || note == 2 || note == 4 || note == 5 || 
               note == 7 || note == 9 || note == 11;
    }
    
    int getWhiteKeyIndex(int midiNote) const
    {
        const int whiteKeysPerOctave[] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
        int octave = (midiNote - startNote) / 12;
        int noteInOctave = midiNote % 12;
        return octave * 7 + whiteKeysPerOctave[noteInOctave];
    }
    
    float getWhiteKeyX(int midiNote) const
    {
        return static_cast<float>(getWhiteKeyIndex(midiNote));
    }
    
    int getNoteAtPosition(juce::Point<int> pos) const
    {
        auto area = getLocalBounds().toFloat();
        float whiteKeyWidth = area.getWidth() / 21.0f;
        float whiteKeyHeight = area.getHeight();
        float blackKeyWidth = whiteKeyWidth * 0.6f;
        float blackKeyHeight = whiteKeyHeight * 0.6f;
        
        // Check black keys first (they're on top)
        if (pos.y < blackKeyHeight)
        {
            for (int i = 0; i < numKeys; ++i)
            {
                int midiNote = startNote + i;
                if (!isWhiteKey(midiNote))
                {
                    float baseX = getWhiteKeyX(midiNote - 1) * whiteKeyWidth;
                    float x = baseX + whiteKeyWidth - (blackKeyWidth * 0.5f);
                    
                    if (pos.x >= x && pos.x < x + blackKeyWidth)
                        return midiNote;
                }
            }
        }
        
        // Check white keys
        for (int i = 0; i < numKeys; ++i)
        {
            int midiNote = startNote + i;
            if (isWhiteKey(midiNote))
            {
                float x = getWhiteKeyX(midiNote) * whiteKeyWidth;
                if (pos.x >= x && pos.x < x + whiteKeyWidth)
                    return midiNote;
            }
        }
        
        return -1;
    }
    
    void stopAllNotes()
    {
        for (int note : pressedKeys)
            keyboardState.noteOff(1, note, 1.0f);
        pressedKeys.clear();
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoftKeyboard)
};
