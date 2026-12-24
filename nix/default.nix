{
  lib,
  stdenv,
  cmake,
  pkg-config,
  gtest,
  hyprtoolkit,
  hyprutils,
  hyprwire,
  libdrm,
  libxkbcommon,
  pixman,
  makeWrapper,
  libnotify,
  pipewire,
  version ? "git",
}:
stdenv.mkDerivation {
  pname = "hyprwb";
  inherit version;

  src = ../.;

  nativeBuildInputs = [
    cmake
    pkg-config
    hyprwire
    makeWrapper
  ];

  buildInputs = [
    gtest
    hyprtoolkit
    hyprutils
    hyprwire
    libdrm
    libxkbcommon
    pixman
  ];

  strictDeps = true;

  # notify-send and pw-play are looked up in $PATH at runtime. Suffixed, so the user's own still win
  postFixup = ''
    wrapProgram $out/bin/hyprwbd \
      --suffix PATH : ${
        lib.makeBinPath [
          libnotify
          pipewire
        ]
      }
  '';

  meta = {
    homepage = "https://github.com/hyprwm/hyprwb";
    description = "A wellbeing app for Wayland compositors";
    license = lib.licenses.bsd3;
    platforms = lib.platforms.linux;
    mainProgram = "hyprwb";
  };
}
