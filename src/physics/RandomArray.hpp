#pragma once

#include <iostream>
#include <vector>
#include <random>

namespace motor
{
// Function to generate an array of random integers
std::vector<int> generateRandomArray(int size, int seed, int minValue,
                                     int maxValue);
}

using motor::generateRandomArray;
