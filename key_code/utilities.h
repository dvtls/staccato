#pragma once

#include <concepts>
#include <utility>

/*
2D ARRAY TEMPLATE CLASS
*/
template <typename T, size_t Row, size_t Col>
class Array2D {
private:
    std::array<std::array<T, Col>, Row> data {};
public:
    // Overloaded operator chains, allowing typical [row][column] access
    std::array<T, Col>& operator[](size_t index) { 
        // Force call of const overload, then remove the const 
        return const_cast<std::array<T, Col>&>(std::as_const(*this)[index]);
    }
    const std::array<T, Col>& operator[](size_t index) const {
        return data[index];
    }
};

/*
CIRCULAR BUFFER TEMPLATE CLASS
*/
template <typename T, size_t N>
class CircularBuffer {
private:
    std::array<T, N> buffer {};
    size_t index {0};
    bool full {false};
public:
    // Add value and increment index to next valid
    void push(T value) {
        buffer[index] = value;
        // Buffer cannot be "uncleared" after it is full anyway
        if ((index + 1) >= N) { full = true; }
        index = (index + 1) % N; 
        // Value shouldn't be out of bounds
        assert(index < N);
    }
    // Get the value that was pushed n values in advance
    T getNStepsBack(size_t n) const {
        assert(n >= 1 && n <= N && "getPreviousN() call was out of bounds");
        return buffer[(index - n + N) % N];
    }
    
    // Get last value (n=1 means last value)
    T getLast() const { return getNStepsBack(1); }

    const std::array<T, N>& getArray() const { return buffer; }

    // Maximum number of values that can be held
    size_t capacity() const { return buffer.size(); }

    // Current number of values in buffer (can be <N if 5 values weren't pushed)
    size_t size() const { return full ? buffer.size() : index; }

    bool isFull() const { return full; }
};

/*
CLAMP CLASS
*/
inline float clamp(float value, float min, float max) {
    float result = value;
    if (result < min) { result = min; }
    if (result > max) { result = max; }
    return result;
}