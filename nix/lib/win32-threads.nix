{ pkgs, cross }:

# mcfgthread needs Windows 7 or newer
pkgs.overrideCC cross.stdenv (
  cross.stdenv.cc.override (old: {
    cc = old.cc.override {
      threadsCross = null;
    };
  })
)
