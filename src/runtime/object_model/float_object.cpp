#include "runtime/object_model/float_object.hpp"

#include "common/errors.hpp"
#include "runtime/object_model/object.hpp"

#include <cmath>
#include <memory>

namespace philios {

std::shared_ptr<Float> Float::create(double value) {
    if (!std::isfinite(value)) {
        throw InternalError("Float::create: value must be finite");
    }

    const double storedValue = (value == 0.0) ? 0.0 : value;
    return std::make_shared<Float>(ConstructionKey{}, storedValue);
}

Float::Float(ConstructionKey /*key*/, double value) noexcept : value_(value) {}

ObjectType Float::objectType() const noexcept {
    return ObjectType::Float;
}

double Float::value() const noexcept {
    return value_;
}

} // namespace philios
