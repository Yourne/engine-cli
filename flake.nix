{
	description = "engine-cli";

	inputs = {
		nixpkgs.url = "github:NixOs/nixpkgs/nixpkgs-unstable";
	};

	outputs = { self, nixpkgs }:
		let
			system = "x86_64-linux";
			pkgs = nixpkgs.legacyPackages.${system};
			engine-cli = pkgs.callPackage ./package.nix {};
		in
		{
			packages.${system}.default = engine-cli;
			devShells.${system}.default = pkgs.mkShell {
				inputsFrom = [ engine-cli ];
				packages = [ pkgs.clang-tools ];
				inherit (engine-cli) NIX_CFLAGS_COMPILE;
			};
		};
}
