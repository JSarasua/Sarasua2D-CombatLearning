#pragma once

class Run;

class RunOverScreen
{
public:
    // Draws the summary over the finished run and returns true when the player asks to go again.
    bool Show(const Run& run) const;
};
