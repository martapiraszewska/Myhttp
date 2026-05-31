# myhttp

myhttp is a simple HTTP server written in C++23, designed to serve static content and handle basic web communication in a simple and configurable way.

The server provides a minimal but functional implementation of HTTP features, supporting file operations and flexible routing through configuration files.

## Features
- Support for GET, POST and DELETE requasts
- File upload, download, and removal
- Automatic directory listing rendered in the browser
- Support for Authentication header (Basic and JWT)
- Virtual host support
- Flexible configuration system similar to Nginx-style location and root rules

## Instalation

Requirements:
```
C++23 compatible compiler
OpenSSL library
```

All other dependencies are resolved automatically during the build process.

To build the project, run:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Alternatively do `cmake --build build --target myhttp`, to skip building the tests.

After building, the executables will be located in:
`build/app/myhttp` – main server executable
`build/test/test` – test suite

## Usage

By default, the server listens on: `127.0.0.1:8000`

You can start it with a configuration file: `./myhttp config_file.toml`.
If no file is provided, the server will attempt to load: `./config.toml`.

Example configuration files are included in the repository:  
`config.toml` – example setup  
`default.toml` – minimal configuration serving the current directory