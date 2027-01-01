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

  defmodule ResourceInfo do
    @enforce_keys [
      :vm_used,
      :vm_reserved,
      :vm_overhead,
      :vm_block_count,
      :zm_used,
      :zm_reserved,
      :zm_overhead,
      :zm_block_count,
      :dynamic_pipeline_count
    ]
    defstruct @enforce_keys

    @type t :: %__MODULE__{
            vm_used: non_neg_integer(),
            vm_reserved: non_neg_integer(),
            vm_overhead: non_neg_integer(),
            vm_block_count: non_neg_integer(),
            zm_used: non_neg_integer(),
            zm_reserved: non_neg_integer(),
            zm_overhead: non_neg_integer(),
            zm_block_count: non_neg_integer(),
            dynamic_pipeline_count: non_neg_integer()
          }

    @doc "Returns a flat map of numeric counters suitable for time-series ingestion."
    @spec to_metrics_map(t()) :: %{atom() => non_neg_integer()}
    def to_metrics_map(%__MODULE__{} = info), do: Map.from_struct(info)
  end


    defmodule SystemInfo do
    @enforce_keys [
      :cpu_arch,
      :cpu_features,
      :core_count,
      :thread_count,
      :thread_stack_size,
      :allocation_granularity,
      :cpu_vendor,
      :cpu_brand
    ]
    defstruct @enforce_keys

    @type t :: %__MODULE__{
            cpu_arch: :x86 | :arm | :mips | :unknown,
            cpu_features: [atom()],
            core_count: non_neg_integer(),
            thread_count: non_neg_integer(),
            thread_stack_size: non_neg_integer(),
            allocation_granularity: non_neg_integer(),
            cpu_vendor: String.t(),
            cpu_brand: String.t()
          }
  end

  @doc """
  Returns host CPU architecture, detected SIMD features, core/thread counts,
  and memory allocation granularity.
  """
  @spec system_info() :: {:ok, SystemInfo.t()} | {:error, term()}
  def system_info do
    with {:ok, map} <- Native.runtime_system_info() do
      {:ok, struct!(SystemInfo, map)}
    end
  end

  @spec system_info!() :: SystemInfo.t()
  def system_info! do
    case system_info() do
      {:ok, info} -> info
      {:error, reason} -> raise Blendend.Error, reason: reason
    end
  end

  @doc """
  Returns Blend2D runtime memory allocation counters and JIT pipeline cache count.
  """
  @spec resource_info() :: {:ok, ResourceInfo.t()} | {:error, term()}
  def resource_info do
    with {:ok, map} <- Native.runtime_resource_info() do
      {:ok, struct!(ResourceInfo, map)}
    end
  end

  @spec resource_info!() :: ResourceInfo.t()
  def resource_info! do
    case resource_info() do
      {:ok, info} -> info
      {:error, reason} -> raise Blendend.Error, reason: reason
    end
  end

  @doc """
  Returns Blend2D compile-time build configuration and supported SIMD features.
  """
  @spec build_info() :: {:ok, BuildInfo.t()} | {:error, term()}
  def build_info do
    with {:ok, map} <- Native.runtime_build_info() do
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
