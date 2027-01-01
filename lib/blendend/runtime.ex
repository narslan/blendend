defmodule Blendend.Runtime do
  @moduledoc """
  Queries Blend2D runtime build, system, and memory resource telemetry.
  """

  alias Blendend.Native

  defmodule BuildInfo do
    @enforce_keys [
      :major_version,
      :minor_version,
      :patch_version,
      :build_type,
      :baseline_cpu_features,
      :supported_cpu_features,
      :max_image_size,
      :max_thread_count,
      :compiler_info
    ]
    defstruct @enforce_keys

    @type t :: %__MODULE__{
            major_version: non_neg_integer(),
            minor_version: non_neg_integer(),
            patch_version: non_neg_integer(),
            build_type: :debug | :release | :unknown,
            baseline_cpu_features: [atom()],
            supported_cpu_features: [atom()],
            max_image_size: non_neg_integer(),
            max_thread_count: non_neg_integer(),
            compiler_info: String.t()
          }

    @doc "Formats the Blend2D version as a semantic version string (e.g. `\"0.11.4\"`)."
    @spec version(t()) :: String.t()
    def version(%__MODULE__{major_version: maj, minor_version: min, patch_version: pat}) do
      "#{maj}.#{min}.#{pat}"
    end
  end

  @doc """
  Returns Blend2D compile-time build configuration and supported SIMD features.
  """
  @spec build_info() :: {:ok, BuildInfo.t()} | {:error, term()}
  def build_info do
    with {:ok, map} <- Native.blendend_runtime_build_info() do
      {:ok, struct!(BuildInfo, map)}
    end
  end

  @spec build_info!() :: BuildInfo.t()
  def build_info! do
    case build_info() do
      {:ok, info} -> info
      {:error, reason} -> raise Blendend.Error, reason: reason
    end
  end
end
