# Documentation

- [Configuration](./config.md)
- [Architecture](./architecture.md)
- [Libraries and dependencies](./libraries.md)

## Release notes
- [26.12.1](./releases/26-12-1.md)

## Build Modes

The project defaults to a `Release` build. Configure `Debug` for symbols,
debug logging, and test support:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

See the [main build instructions](../README.md#build) for build prerequisites
and additional options.
