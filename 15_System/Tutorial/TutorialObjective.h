#pragma once
#include "15_System/Tutorial/TutorialType.h"

struct TutorialObjective
{
    TutorialType type{};

    float progress{};
    float requiredProgress{ 1.0f };

    bool completed{};
};