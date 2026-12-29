{
	description = "engine-cli";

	inputs = {
		nixpkgs.url = "github:NixOs/nixpkgs/nixpkgs-unstable";
	};

	outputs = { self, nixpkgs }:
		let
			systems = [
				"x86_64-linux"
				"aarch64-linux"
				"aarch64-darwin"
			];
		packages = nixpkgs.lib.genAttrs systems (sys:
			let
				pkgs = nixpkgs.legacyPackages.${sys};
			in
			{
				default = pkgs.callPackage ./package.nix {};
			});
		in
		{
			inherit packages;
			devShells = nixpkgs.lib.genAttrs systems (sys:
			let
				pkgs = nixpkgs.legacyPackages.${sys};
				engine-cli = packages.${sys}.default;
			in
			{
				default = pkgs.mkShell {
					inputsFrom = [ engine-cli ];
					packages = [ pkgs.clang-tools ]
						++ pkgs.lib.optional pkgs.stdenv.isDarwin pkgs.git;
					inherit (engine-cli) NIX_CFLAGS_COMPILE;
				};
			});
		};
}
