defmodule Blendend.RuntimeTest do
  use ExUnit.Case, async: true

  alias Blendend.Runtime
  alias Blendend.Runtime.BuildInfo

  describe "build_info/0" do
    test "returns Blend2D version, build type, limits, and CPU features" do
      assert {:ok, %BuildInfo{} = info} = Runtime.build_info()
      assert is_integer(info.major_version)
      assert is_integer(info.minor_version)
      assert is_integer(info.patch_version)
      assert info.build_type in [:debug, :release, :unknown]
      assert info.max_image_size > 0
      assert info.max_thread_count >= 1
      assert is_list(info.baseline_cpu_features)
      assert is_list(info.supported_cpu_features)
      assert is_binary(info.compiler_info)
      assert BuildInfo.version(info) =~ ~r/^\d+\.\d+\.\d+$/
    end
  end
end
