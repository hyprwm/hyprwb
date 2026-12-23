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

  meta = {
    homepage = "https://github.com/hyprwm/hyprwb";
    description = "A wellbeing app for Wayland compositors";
    license = lib.licenses.bsd3;
    platforms = lib.platforms.linux;
    mainProgram = "hyprwb";
  };
}
