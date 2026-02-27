#pragma once
#include <iostream>

struct Vector2D
{
    float x, y;

    Vector2D(float x, float y) : x(x), y(y) {}
    Vector2D() : x(0), y(0) {}

    Vector2D operator+(const Vector2D& other)
    {
        return Vector2D(x + other.x, y + other.y);
    }

    Vector2D operator-(const Vector2D& other)
    {
        return Vector2D(x - other.x, y - other.y);
    }

    Vector2D operator*(float scalar)    
    {
        return Vector2D(x * scalar, y * scalar);
    }

    Vector2D operator/(float scalar)
    {
        if (scalar == 0)
        {
            std::cout << "Division by zero!" << std::endl;
            return Vector2D(0, 0);
        }
        return Vector2D(x / scalar, y / scalar);
    }
    Vector2D& operator*=(float scalar)
    {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    Vector2D& Zero()
    {
        x = 0;
        y = 0;
        return *this;
    }

    friend std::ostream& operator<<(std::ostream& stream, const Vector2D& vec)
    {
        stream << "(" << vec.x << ", " << vec.y << ")";
        return stream;
    }
};