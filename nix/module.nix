self:
{
  config,
  lib,
  pkgs,
  ...
}:
let
  cfg = config.programs.hyprwb;
in
{
  options.programs.hyprwb = {
    enable = lib.mkEnableOption "hyprwb, a wellbeing app for Wayland compositors";

    package = lib.mkOption {
      type = lib.types.package;
      default = self.packages.${pkgs.stdenv.hostPlatform.system}.default;
      defaultText = lib.literalExpression "hyprwb.packages.\${pkgs.stdenv.hostPlatform.system}.default";
      description = "The hyprwb package to use.";
    };
  };

  config = lib.mkIf cfg.enable {
    environment.systemPackages = [ cfg.package ];

    systemd.packages = [ cfg.package ];
    systemd.user.services.hyprwbd.wantedBy = [ "graphical-session.target" ];
  };
}
