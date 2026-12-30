defmodule Blendend.MixProject do
  use Mix.Project

  @github_url "https://github.com/narslan/blendend/releases/download"
  @version "0.5.0-dev"
  def project do
    [
      app: :blendend,
      version: @version,
      elixir: "~> 1.19",
      description: "Blend2D bindings for Elixir",
      source_url: "https://github.com/narslan/blendend",
      package: package(),
      elixirc_paths: elixirc_paths(Mix.env()),
      compilers: [:elixir_make] ++ Mix.compilers(),
      make_precompiler: {:nif, CCPrecompiler},
      make_precompiler_url: "#{@github_url}/v#{@version}/@{artefact_filename}",
      make_precompiler_filename: "blendend",
      make_force_build: System.get_env("BLENDEND_BUILD") in ["1", "true"],
      cc_precompiler: [
        only_listed_targets: true,
        compilers: %{
          {:unix, :linux} => %{
            "x86_64-linux-gnu" => "x86_64-linux-gnu-",
            "aarch64-linux-gnu" => "aarch64-linux-gnu-"
          },
          {:unix, :darwin} => %{
            "x86_64-apple-darwin" => {
              "gcc",
              "g++",
              "<%= cc %> -arch x86_64",
              "<%= cxx %> -arch x86_64"
            },
            "aarch64-apple-darwin" => {
              "gcc",
              "g++",
              "<%= cc %> -arch arm64",
              "<%= cxx %> -arch arm64"
            }
          }
        }
      ],
      deps: deps(),
      docs: [
        main: "readme",
        logo: "docs/images/logo.png",
        assets: %{"docs/images" => "docs/images"},
        extras: [
          "README.md",
          "CHANGELOG.md",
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
      {:cc_precompiler, "~> 0.1", runtime: false}
    ]
  end

  defp package do
    [
      files:
        ~w(lib c_src priv/fonts notebooks Makefile mix.exs checksum.exs README.md CHANGELOG.md LICENSE),
      licenses: ["MIT"],
      links: %{"GitHub" => "https://github.com/narslan/blendend"}
    ]
  end
end
