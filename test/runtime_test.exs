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

  describe "resource_info/0" do
    test "returns Blend2D memory and dynamic pipeline counters" do
      # Trigger at least one draw so Blend2D allocates VM and compiles a pipeline
      {:ok, canvas} = Blendend.Canvas.new(64, 64)
      :ok = Blendend.Canvas.clear(canvas, fill: Blendend.Style.Color.rgb!(255, 255, 255))

      assert {:ok, %Blendend.Runtime.ResourceInfo{} = info} = Runtime.resource_info()
      assert is_integer(info.vm_used) and info.vm_used >= 0
      assert is_integer(info.vm_reserved) and info.vm_reserved >= info.vm_used
      assert is_integer(info.vm_overhead) and info.vm_overhead >= 0
      assert is_integer(info.vm_block_count) and info.vm_block_count >= 0
      assert is_integer(info.zm_used) and info.zm_used >= 0
      assert is_integer(info.zm_reserved) and info.zm_reserved >= info.zm_used
      assert is_integer(info.zm_overhead) and info.zm_overhead >= 0
      assert is_integer(info.zm_block_count) and info.zm_block_count >= 0
      assert is_integer(info.dynamic_pipeline_count) and info.dynamic_pipeline_count >= 1
    end
  end

  describe "system_info/0" do
    test "returns host CPU architecture, counts, and vendor/brand strings" do
      assert {:ok, %Blendend.Runtime.SystemInfo{} = info} = Runtime.system_info()
      assert info.cpu_arch in [:x86, :arm, :mips, :unknown]
      assert is_list(info.cpu_features)
      assert info.core_count >= 1
      assert info.thread_count >= 1
      assert info.thread_stack_size > 0
      assert info.allocation_granularity > 0
      assert is_binary(info.cpu_vendor)
      assert is_binary(info.cpu_brand)
    end
  end

  describe "measure/2" do
    test "captures duration, before/after resource snapshots, and deltas" do
      {render_res, %Blendend.Runtime.Measurement{} = m} =
        Runtime.measure(
          fn ->
            {:ok, canvas} = Blendend.Canvas.new(128, 128)
            :ok = Blendend.Canvas.clear(canvas, fill: Blendend.Style.Color.rgb!(20, 30, 40))
            :rendered
          end,
          label: :test_clear
        )

      assert render_res == :rendered
      assert m.label == :test_clear
      assert is_integer(m.timestamp_us) and m.timestamp_us > 0
      assert is_integer(m.duration_us) and m.duration_us >= 0
      assert is_float(Blendend.Runtime.Measurement.duration_ms(m))

      assert %Blendend.Runtime.ResourceInfo{} = m.before
      assert %Blendend.Runtime.ResourceInfo{} = m.after
      assert m.deltas.vm_used == m.after.vm_used - m.before.vm_used

      assert m.deltas.dynamic_pipeline_count ==
               m.after.dynamic_pipeline_count - m.before.dynamic_pipeline_count

      point = Blendend.Runtime.Measurement.to_tsdb_point(m, %{glyph: "永"})
      assert point.tags == %{label: :test_clear, glyph: "永"}
      assert point.fields.duration_us == m.duration_us
      assert Map.has_key?(point.fields, :vm_used_delta)
    end
  end
end
