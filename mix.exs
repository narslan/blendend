defmodule Blendend.MixProject do
  use Mix.Project

  def project do
    [
      app: :blendend,
      version: "0.3.5",
      elixir: "~> 1.19",
      description: "Blend2D bindings for Elixir",
      source_url: "https://github.com/narslan/blendend",
      package: package(),
      elixirc_paths: elixirc_paths(Mix.env()),
      compilers: [:elixir_make] ++ Mix.compilers(),
      make_precompiler: if(Code.ensure_loaded?(CCPrecompiler), do: {:nif, CCPrecompiler}),
      make_precompiler_url: "https://github.com{@version}/@{artefact_filename}",
      make_precompiler_filename: "blendend",
      make_force_build: System.get_env("BLENDEND_BUILD") in ["1", "true"],
      deps: deps(),
      docs: [
        main: "readme",
        logo: "docs/images/logo.png",
        assets: %{"docs/images" => "docs/images"},
        extras: [
          "README.md",
          "notebooks/blendend_intro.livemd"
        ]
      ]
    ]
  end

  def application do
    [
      extra_applications: [:logger]
    ]
  end

  defp elixirc_paths(:test), do: ["lib", "test/support"]
  defp elixirc_paths(_), do: ["lib"]

  defp deps do
    [
      {:ex_doc, "~> 0.39", only: :dev, runtime: false, warn_if_outdated: true},
      {:credo, "~> 1.7", only: [:dev, :test], runtime: false},
      {:elixir_make, "~> 0.9", runtime: false},
      {:cc_precompiler, "~> 0.1", optional: true, runtime: false}
    ]
  end

  defp package do
    [
      files:
        ~w(lib c_src priv/fonts docs/images notebooks Makefile mix.exs checksum.exs README.md LICENSE),
      licenses: ["MIT"],
      links: %{"GitHub" => "https://github.com/narslan/blendend"}
    ]
  end
end
