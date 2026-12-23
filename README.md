## hyprwb

A digital wellbeing app for Wayland compositors written in hyprtoolkit

## Build

```sh
cmake -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE:STRING=Release -S . -B build
cmake --build build -j$(nproc)
```

Dependencies:
- hyprtoolkit
- hyprutils
- hyprwire
