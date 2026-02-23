#pragma once

#include <JuceHeader.h>

//==============================================================================
// Simple software keyboard component
class SoftKeyboard : public juce::Component
{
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
