#pragma once

#include <stdint.h>

template <typename T>
class Debouncer {
public:
    explicit Debouncer(uint8_t confirmSamples, const T& initialState);
    
    bool update(const T& rawSample);
    
    const T& state() const;

private:
    const uint8_t _confirmSamples;
    uint8_t _confirmCount;

    T _state;
    T _pending;
};

// Implementation of the Debouncer class template

template <typename T>
Debouncer<T>::Debouncer(uint8_t confirmSamples, const T& initialState)
    : _confirmSamples(confirmSamples > 0 ? confirmSamples : 1),
      _confirmCount(0),
      _state(initialState),
      _pending(initialState) {
}

template <typename T>
bool Debouncer<T>::update(const T& rawSample) {
    if (rawSample == _state) {
        _confirmCount = 0;
        _pending = _state;
        return false;
    }

    _confirmCount++;

    if (rawSample != _pending) {
        _pending = rawSample;
        _confirmCount = 1; // Reset count for new pending state
    }
    
    if (_confirmCount >= _confirmSamples) {
        _state = _pending;
        _confirmCount = 0;
        return true;
    }

    return false;
}

template <typename T>
const T& Debouncer<T>::state() const {
    return _state;
}