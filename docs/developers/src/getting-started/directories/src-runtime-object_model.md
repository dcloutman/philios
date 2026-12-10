# `src/runtime/object_model/`

The `src/runtime/object_model/` directory defines the C++ classes that represent Philios values. In Philios, every value is an object whose class descends from `Object`. The built-in types `Integer`, `Float`, `String`, `Boolean`, and `Symbol`, the `null` value, and functions each have their own class here. Values are shared through `std::shared_ptr`. Immutable types such as `Integer` and `Float` never change after they are created.

## Related Pages
- Parent directory: [`src/runtime/`](src-runtime.md)
- [Directory Structure](../directory-structure.md)
