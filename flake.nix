{
  description = "Lynx — C++23 HTTP server with an interactive terminal UI, built on raw POSIX sockets";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs =
    { self, nixpkgs }:
    let
      systems = [
        "x86_64-linux"
        "aarch64-linux"
      ];
      forAllSystems = nixpkgs.lib.genAttrs systems;
    in
    {
      packages = forAllSystems (
        system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
        in
        {
          default = self.packages.${system}.lynx;
          lynx = pkgs.stdenv.mkDerivation (finalAttrs: {
            pname = "lynx";
            # Mirrors project(lynx VERSION 1.0 ...) in CMakeLists.txt.
            version = "1.0";

            # cleanSource drops VCS metadata; flake inputs already only
            # carry tracked files, so this also keeps local build
            # artefacts (build/, result/) out of the store path.
            src = pkgs.lib.cleanSource ./.;

            nativeBuildInputs = with pkgs; [
              cmake
              ninja
            ];

            cmakeFlags = [
              "-DBUILD_TUI=ON"
              "-DBUILD_GUI=OFF"
              # tests/CMakeLists.txt pulls Catch2 via FetchContent (git
              # clone), which cannot work in the Nix sandbox. Point
              # FetchContent at the nixpkgs Catch2 source instead so
              # configure stays offline/reproducible. The GUI option is
              # off because the Qt sources (src/gui/, src/main_gui.cpp)
              # are not in the tree yet.
              # nixpkgs' catch2_3: the bare catch2 package there is v2.
              "-DFETCHCONTENT_SOURCE_DIR_CATCH2=${pkgs.catch2_3.src}"
              "-GNinja"
            ];

            meta = {
              description = "C++23 HTTP server with a terminal UI for configuring the listening socket";
              homepage = "https://github.com/prabinpanta0/lynx";
              mainProgram = "lynx_server";
              platforms = systems;
            };
          });
        }
      );

      apps = forAllSystems (system: {
        default = {
          type = "app";
          program = "${self.packages.${system}.lynx}/bin/lynx_server";
        };
      });

      devShells = forAllSystems (system: {
        default =
          let
            pkgs = nixpkgs.legacyPackages.${system};
          in
          pkgs.mkShell {
            # The shell provides everything a plain CMake build needs;
            # inputsFrom reuses the package's own build inputs.
            inputsFrom = [ self.packages.${system}.lynx ];

            packages = with pkgs; [
              cmake
              ninja
              pkg-config
              catch2_3
              clang-tools # clangd, using compile_commands.json from CMake
            ];

            shellHook = ''
              echo "lynx dev shell — cmake, ninja, compiler, Catch2 available"
              echo "  build: cmake -S . -B build -G Ninja && cmake --build build"
              echo "  run:   ./build/lynx_server   (or: nix run .)"
            '';
          };
      });
    };
}
