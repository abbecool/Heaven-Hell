#include <motor/RandomArray.hpp>
#include <motor/Vec2.hpp>

#include <cmath>
#include <iostream>
#include <stdexcept>

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

void testVec2()
{
    const motor::Vec2 direction{3.0f, 4.0f};
    const motor::Vec2 normalized = direction.norm();
    require(std::fabs(normalized.x - 0.6f) < 0.0001f &&
                std::fabs(normalized.y - 0.8f) < 0.0001f,
            "Vec2 normalization did not preserve direction");
}

void testRandomArray()
{
    const auto first = motor::generateRandomArray(16, 12345, -5, 5);
    const auto second = motor::generateRandomArray(16, 12345, -5, 5);
    require(first == second, "seeded random arrays differ");
}
} // namespace

int main()
{
    try
    {
        testVec2();
        testRandomArray();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
