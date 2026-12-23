## hyprwb

A digital wellbeing app for Wayland compositors written in hyprtoolkit

## Usage

`hyprwbd` counts your screen time, and has to run all the time:

```sh
systemctl --user enable --now hyprwbd.service
```

or, in Hyprland, `exec-once = hyprwbd`.

`hyprwb` shows what it counted, by day or by week. `--view week` starts in the week view.

- Screen time is the time you spend using your computer, split into active and idle
- After 5 minutes without any input, you're away. Those 5 minutes are idle, nothing is counted after them until you're back. `hyprwbd --idle-timeout <seconds>` changes it
- Something that keeps the screen on, e.g. a video, keeps you active
- Time spent suspended isn't counted
- It's kept in `$XDG_STATE_HOME/hyprwb`, for 400 days

See `--help` for more.

## Build

```sh
cmake -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE:STRING=Release -S . -B build
cmake --build build -j$(nproc)
```

Dependencies:
- hyprtoolkit
- hyprutils
- hyprwire
