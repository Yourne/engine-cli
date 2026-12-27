{
  lib,
  stdenv,
  libdjinterop,
  taglib,
}:

stdenv.mkDerivation {
  pname = "engine-cli";
  version = "0.1.0";

  src = lib.fileset.toSource {
    root = ./.;
    fileset = lib.fileset.unions [ 
    ./Makefile
    ./engine-cli.cpp
    ./compile_flags.txt
    ];
  };

  # libdj omits performance_data_table.hpp from its installed headers.
  NIX_CFLAGS_COMPILE = lib.optionalString (libdjinterop.version == "0.27.1")
    "-idirafter ${libdjinterop.src}/include";

  buildInputs = [
    libdjinterop
    taglib
  ];

  installPhase = ''
    mkdir -p $out/bin
    cp engine-cli $out/bin/
  '';
}
