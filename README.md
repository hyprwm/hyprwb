## hyprwb

A digital wellbeing app for Wayland compositors written in hyprtoolkit

## Usage

`hyprwbd` counts your screen time, and has to run all the time. Its systemd user service starts with every graphical session
on its own, there's nothing to enable. If your session doesn't start `graphical-session.target`, start it some other way,
e.g. in Hyprland with an autoexec.

To turn it off:

```sh
systemctl --user mask --now hyprwbd.service
```

Packagers can leave the service out with `-DSYSTEMD_SERVICES=OFF`.

`hyprwb` shows what it counted, by day or by week, and which apps it went to. `--view week` or `--view reminders`
starts in another view.

- Screen time is the time you spend using your computer, split into active and idle
- After 5 minutes without any input, you're away. Those 5 minutes are idle, nothing is counted after them until you're back. `hyprwbd --idle-timeout <seconds>` changes it
- Something that keeps the screen on, e.g. a video, keeps you active
- Time spent suspended isn't counted
- It's kept in `$XDG_STATE_HOME/hyprwb`, for 400 days

### Reminders

hyprwbd can remind you to take a break, and to rest your eyes, both off until turned on in hyprwb's Reminders view.
Each reminds after a while of using your computer, and starts over once you've been idle for the length of its break.
Snoozing one reminds again a bit later.

Reminders are shown with `notify-send`, sounds are played with `pw-play` or `paplay` from the freedesktop sound theme,
at the volume set in the Reminders view.
The settings are kept in `$XDG_STATE_HOME/hyprwb/settings`.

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
